#include "graph.h"
#include "dijkstra.h"
#include "bfs.h"
#include "priority_queue.h"
#include "emergency.h"
#include "traffic_signal.h"
#include "file_handler.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET net_socket_t;
#define NET_INVALID_SOCKET INVALID_SOCKET
#define NET_CLOSE(s) closesocket(s)
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int net_socket_t;
#define NET_INVALID_SOCKET (-1)
#define NET_CLOSE(s) close(s)
#endif

/*
 * server.c
 * --------
 * Lightweight local HTTP/1.1 server written in pure C (WinSock2 on Windows).
 *
 * Responsibilities:
 * - Serves static frontend assets from `frontend/` (index.html, style.css, script.js).
 * - Exposes JSON REST endpoints backed directly by Graph, Dijkstra, BFS,
 *   PriorityQueue, SignalManager, and FileHandler modules.
 */

/* Dynamic string builder for arbitrarily sized JSON responses */
typedef struct StrBuf {
    char *data;
    size_t len;
    size_t cap;
} StrBuf;

static int sb_init(StrBuf *sb, size_t initial_cap) {
    sb->cap = (initial_cap > 256) ? initial_cap : 256;
    sb->len = 0;
    sb->data = (char *)malloc(sb->cap);
    if (sb->data == NULL) {
        return 0;
    }
    sb->data[0] = '\0';
    return 1;
}

static void sb_free(StrBuf *sb) {
    free(sb->data);
    sb->data = NULL;
    sb->len = 0;
    sb->cap = 0;
}

static int sb_ensure(StrBuf *sb, size_t extra) {
    if (sb->len + extra + 1 <= sb->cap) {
        return 1;
    }
    size_t new_cap = sb->cap * 2;
    while (new_cap < sb->len + extra + 1) {
        new_cap *= 2;
    }
    char *resized = (char *)realloc(sb->data, new_cap);
    if (resized == NULL) {
        return 0;
    }
    sb->data = resized;
    sb->cap = new_cap;
    return 1;
}

static void sb_append_str(StrBuf *sb, const char *s) {
    if (s == NULL) {
        return;
    }
    size_t n = strlen(s);
    if (!sb_ensure(sb, n)) {
        return;
    }
    memcpy(sb->data + sb->len, s, n);
    sb->len += n;
    sb->data[sb->len] = '\0';
}

static void sb_appendf(StrBuf *sb, const char *fmt, ...) {
    char tmp[1024];
    va_list args;
    va_start(args, fmt);
    int written = vsnprintf(tmp, sizeof(tmp), fmt, args);
    va_end(args);
    if (written <= 0) {
        return;
    }
    if ((size_t)written < sizeof(tmp)) {
        sb_append_str(sb, tmp);
    } else {
        char *big = (char *)malloc((size_t)written + 1);
        if (big != NULL) {
            va_start(args, fmt);
            vsnprintf(big, (size_t)written + 1, fmt, args);
            va_end(args);
            sb_append_str(sb, big);
            free(big);
        }
    }
}

/* Append JSON-escaped string (including surrounding quotes) */
static void sb_append_json_str(StrBuf *sb, const char *s) {
    sb_append_str(sb, "\"");
    if (s != NULL) {
        for (const unsigned char *p = (const unsigned char *)s; *p != '\0'; p++) {
            unsigned char c = *p;
            if (c == '\"') {
                sb_append_str(sb, "\\\"");
            } else if (c == '\\') {
                sb_append_str(sb, "\\\\");
            } else if (c == '\n') {
                sb_append_str(sb, "\\n");
            } else if (c == '\r') {
                sb_append_str(sb, "\\r");
            } else if (c == '\t') {
                sb_append_str(sb, "\\t");
            } else if (c >= 0x20) {
                char ch[2] = { (char)c, '\0' };
                sb_append_str(sb, ch);
            }
        }
    }
    sb_append_str(sb, "\"");
}

/* Decode application/x-www-form-urlencoded text */
static void url_decode(const char *src, char *dst, size_t max_len) {
    size_t i = 0;
    while (*src != '\0' && i + 1 < max_len) {
        if (*src == '+') {
            dst[i++] = ' ';
            src++;
        } else if (*src == '%' && isxdigit((unsigned char)src[1]) &&
                   isxdigit((unsigned char)src[2])) {
            char hex[3] = { src[1], src[2], '\0' };
            dst[i++] = (char)strtol(hex, NULL, 16);
            src += 3;
        } else {
            dst[i++] = *src++;
        }
    }
    dst[i] = '\0';
}

/* Extract a parameter from "key=val&key2=val2" */
static int get_form_param(const char *params, const char *key, char *out, size_t max_len) {
    if (params == NULL || key == NULL || out == NULL || max_len == 0) {
        return 0;
    }
    size_t key_len = strlen(key);
    const char *p = params;
    while (*p != '\0') {
        const char *amp = strchr(p, '&');
        size_t seg_len = amp ? (size_t)(amp - p) : strlen(p);
        const char *eq = memchr(p, '=', seg_len);
        if (eq != NULL) {
            size_t klen = (size_t)(eq - p);
            if (klen == key_len && strncmp(p, key, key_len) == 0) {
                size_t vlen = seg_len - klen - 1;
                char raw[512];
                if (vlen >= sizeof(raw)) {
                    vlen = sizeof(raw) - 1;
                }
                memcpy(raw, eq + 1, vlen);
                raw[vlen] = '\0';
                url_decode(raw, out, max_len);
                return 1;
            }
        }
        if (amp == NULL) {
            break;
        }
        p = amp + 1;
    }
    out[0] = '\0';
    return 0;
}

/* Send complete buffer over TCP socket */
static void send_all(net_socket_t sock, const char *buf, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        int chunk = send(sock, buf + sent, (int)(len - sent), 0);
        if (chunk <= 0) {
            break;
        }
        sent += (size_t)chunk;
    }
}

static void send_http_response(net_socket_t sock, int status_code, const char *status_text,
                               const char *content_type, const char *body, size_t body_len) {
    char header[512];
    int hlen = snprintf(header, sizeof(header),
                        "HTTP/1.1 %d %s\r\n"
                        "Content-Type: %s\r\n"
                        "Content-Length: %lu\r\n"
                        "Access-Control-Allow-Origin: *\r\n"
                        "Cache-Control: no-store\r\n"
                        "Connection: close\r\n\r\n",
                        status_code, status_text, content_type,
                        (unsigned long)body_len);
    send_all(sock, header, (size_t)hlen);
    if (body != NULL && body_len > 0) {
        send_all(sock, body, body_len);
    }
}

static void send_json(net_socket_t sock, int status_code, const char *status_text,
                      const char *json_body) {
    send_http_response(sock, status_code, status_text,
                       "application/json; charset=utf-8",
                       json_body, strlen(json_body));
}

static void send_static_file(net_socket_t sock, const char *filepath, const char *mime) {
    FILE *fp = fopen(filepath, "rb");
    if (fp == NULL) {
        const char *msg = "{\"ok\":false,\"message\":\"File not found\"}";
        send_json(sock, 404, "Not Found", msg);
        return;
    }
    fseek(fp, 0, SEEK_END);
    long fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (fsize < 0) {
        fclose(fp);
        send_json(sock, 500, "Internal Server Error", "{\"ok\":false}");
        return;
    }

    char *buf = (char *)malloc((size_t)fsize + 1);
    if (buf == NULL) {
        fclose(fp);
        send_json(sock, 500, "Internal Server Error", "{\"ok\":false}");
        return;
    }
    size_t read_bytes = fread(buf, 1, (size_t)fsize, fp);
    fclose(fp);
    send_http_response(sock, 200, "OK", mime, buf, read_bytes);
    free(buf);
}

/* ---------- JSON Serialization Helpers ---------- */

static void serialize_route_json(StrBuf *sb, const Graph *g, const RouteResult *r) {
    sb_append_str(sb, "{");
    sb_appendf(sb, "\"found\":%s,", r->found ? "true" : "false");
    sb_appendf(sb, "\"src\":%d,\"dest\":%d,", r->src, r->dest);
    sb_appendf(sb, "\"path_length\":%d,", r->path_length);
    sb_appendf(sb, "\"total_time_sec\":%d,", r->total_time_sec);
    sb_appendf(sb, "\"total_distance_km\":%.2f,", r->total_distance_km);
    sb_appendf(sb, "\"signal_count\":%d,", r->signal_count);
    sb_append_str(sb, "\"status_msg\":");
    sb_append_json_str(sb, r->status_msg);

    sb_append_str(sb, ",\"path\":[");
    for (int i = 0; i < r->path_length; i++) {
        if (i > 0) sb_append_str(sb, ",");
        sb_appendf(sb, "%d", r->path[i]);
    }
    sb_append_str(sb, "],\"path_names\":[");
    for (int i = 0; i < r->path_length; i++) {
        const Intersection *inter = graph_get_intersection(g, r->path[i]);
        if (i > 0) sb_append_str(sb, ",");
        sb_append_json_str(sb, inter ? inter->name : "Unknown");
    }
    sb_append_str(sb, "],\"road_ids\":[");
    for (int i = 0; i < r->path_length - 1; i++) {
        if (i > 0) sb_append_str(sb, ",");
        sb_appendf(sb, "%d", r->road_ids[i]);
    }
    sb_append_str(sb, "],\"segments\":[");
    for (int i = 0; i < r->path_length - 1; i++) {
        const Road *rd = graph_get_road(g, r->road_ids[i]);
        const Intersection *from_i = graph_get_intersection(g, r->path[i]);
        const Intersection *to_i = graph_get_intersection(g, r->path[i + 1]);
        if (i > 0) sb_append_str(sb, ",");
        sb_append_str(sb, "{");
        sb_appendf(sb, "\"road_id\":%d,", rd ? rd->id : 0);
        sb_append_str(sb, "\"road_name\":");
        sb_append_json_str(sb, rd ? rd->name : "Road");
        sb_append_str(sb, ",\"from_name\":");
        sb_append_json_str(sb, from_i ? from_i->name : "?");
        sb_append_str(sb, ",\"to_name\":");
        sb_append_json_str(sb, to_i ? to_i->name : "?");
        sb_appendf(sb, ",\"distance_km\":%.2f,\"travel_time_sec\":%d",
                   rd ? rd->distance_km : 0.0, rd ? rd->travel_time_sec : 0);
        sb_append_str(sb, "}");
    }
    sb_append_str(sb, "]}");
}

static void serialize_corridor_sim_json(StrBuf *sb, const CorridorSimulation *sim) {
    sb_appendf(sb,
               "{\"signal_count\":%d,\"signals_changed\":%d,"
               "\"normal_wait_sec\":%d,\"corridor_wait_sec\":%d,"
               "\"time_saved_sec\":%d,\"normal_total_sec\":%d,"
               "\"corridor_total_sec\":%d}",
               sim->signal_count, sim->signals_changed,
               sim->normal_wait_sec, sim->corridor_wait_sec,
               sim->time_saved_sec, sim->normal_total_sec,
               sim->corridor_total_sec);
}

static void build_full_state_json(StrBuf *sb, const Graph *g,
                                  const EmergencyManager *mgr, const SignalManager *sm) {
    int pending = 0, active = 0, completed = 0, unreachable = 0;
    int avail_roads = 0, blocked_roads = 0;
    emergency_count_by_status(mgr, &pending, &active, &completed, &unreachable);
    graph_count_road_status(g, &avail_roads, &blocked_roads);

    sb_append_str(sb, "{");
    /* Stats */
    sb_append_str(sb, "\"stats\":{");
    sb_appendf(sb,
               "\"total_requests\":%d,\"pending_requests\":%d,"
               "\"active_vehicles\":%d,\"completed_requests\":%d,"
               "\"unreachable_requests\":%d,\"total_roads\":%d,"
               "\"available_roads\":%d,\"blocked_roads\":%d,"
               "\"active_corridors\":%d,\"total_signals\":%d,"
               "\"total_intersections\":%d,\"total_hospitals\":%d",
               mgr->num_requests, pending, active, completed, unreachable,
               g->num_roads, avail_roads, blocked_roads,
               sm->active_corridors, sm->total_signals,
               g->num_intersections, mgr->num_hospitals);
    sb_append_str(sb, "},");

    /* Intersections */
    sb_append_str(sb, "\"intersections\":[");
    int first = 1;
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        if (!g->intersections[i].active) continue;
        const Intersection *inter = &g->intersections[i];
        if (!first) sb_append_str(sb, ",");
        first = 0;
        sb_append_str(sb, "{");
        sb_appendf(sb, "\"id\":%d,\"name\":", inter->id);
        sb_append_json_str(sb, inter->name);
        sb_appendf(sb, ",\"has_signal\":%s,\"is_hospital\":%s,\"x\":%.0f,\"y\":%.0f}",
                   inter->has_signal ? "true" : "false",
                   inter->is_hospital ? "true" : "false",
                   inter->x_coord, inter->y_coord);
    }
    sb_append_str(sb, "],");

    /* Roads */
    sb_append_str(sb, "\"roads\":[");
    for (int i = 0; i < g->num_roads; i++) {
        const Road *r = &g->roads[i];
        const Intersection *si = graph_get_intersection(g, r->src);
        const Intersection *di = graph_get_intersection(g, r->dest);
        if (i > 0) sb_append_str(sb, ",");
        sb_append_str(sb, "{");
        sb_appendf(sb, "\"id\":%d,\"src\":%d,\"dest\":%d,", r->id, r->src, r->dest);
        sb_append_str(sb, "\"src_name\":");
        sb_append_json_str(sb, si ? si->name : "?");
        sb_append_str(sb, ",\"dest_name\":");
        sb_append_json_str(sb, di ? di->name : "?");
        sb_append_str(sb, ",\"name\":");
        sb_append_json_str(sb, r->name);
        sb_appendf(sb, ",\"distance_km\":%.2f,\"travel_time_sec\":%d,"
                       "\"is_bidirectional\":%s,\"is_blocked\":%s,\"block_reason\":",
                   r->distance_km, r->travel_time_sec,
                   r->is_bidirectional ? "true" : "false",
                   r->is_blocked ? "true" : "false");
        sb_append_json_str(sb, r->block_reason);
        sb_append_str(sb, "}");
    }
    sb_append_str(sb, "],");

    /* Hospitals */
    sb_append_str(sb, "\"hospitals\":[");
    for (int i = 0; i < mgr->num_hospitals; i++) {
        const Hospital *h = &mgr->hospitals[i];
        const Intersection *hi = graph_get_intersection(g, h->intersection_id);
        if (i > 0) sb_append_str(sb, ",");
        sb_append_str(sb, "{");
        sb_appendf(sb, "\"id\":%d,\"name\":", h->id);
        sb_append_json_str(sb, h->name);
        sb_appendf(sb, ",\"intersection_id\":%d,\"intersection_name\":", h->intersection_id);
        sb_append_json_str(sb, hi ? hi->name : "?");
        sb_appendf(sb, ",\"total_beds\":%d}", h->total_beds);
    }
    sb_append_str(sb, "],");

    /* Signals */
    sb_append_str(sb, "\"signals\":[");
    first = 1;
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        const TrafficSignal *sig = &sm->signals[i];
        if (!sig->has_signal) continue;
        const Intersection *inter = graph_get_intersection(g, i);
        if (!first) sb_append_str(sb, ",");
        first = 0;
        sb_append_str(sb, "{");
        sb_appendf(sb, "\"intersection_id\":%d,\"name\":", i);
        sb_append_json_str(sb, inter ? inter->name : "?");
        sb_append_str(sb, ",\"base_state\":");
        sb_append_json_str(sb, signal_state_str(sig->base_state));
        sb_append_str(sb, ",\"current_state\":");
        sb_append_json_str(sb, signal_state_str(sig->current_state));
        sb_appendf(sb, ",\"normal_wait_sec\":%d,\"corridor_active\":%s,"
                       "\"active_request_id\":%d,\"preemption_count\":%d}",
                   sig->corridor_active ? 0 : sig->normal_wait_sec,
                   sig->corridor_active ? "true" : "false",
                   sig->active_request_id, sig->preemption_count);
    }
    sb_append_str(sb, "],");

    /* Pending Priority Queue in dispatch order */
    PQNode pq_order[MAX_PQ_CAPACITY];
    int pq_count = pq_get_sorted_snapshot(&mgr->pending_pq, pq_order, MAX_PQ_CAPACITY);
    sb_append_str(sb, "\"pending_queue\":[");
    for (int i = 0; i < pq_count; i++) {
        const EmergencyRequest *req = NULL;
        for (int r = 0; r < mgr->num_requests; r++) {
            if (mgr->requests[r].request_id == pq_order[i].request_id) {
                req = &mgr->requests[r];
                break;
            }
        }
        if (i > 0) sb_append_str(sb, ",");
        if (req != NULL) {
            const Intersection *si = graph_get_intersection(g, req->start_intersection);
            const Intersection *di = graph_get_intersection(g, req->dest_intersection);
            const Hospital *hp = emergency_find_hospital(mgr, req->hospital_id);
            sb_append_str(sb, "{");
            sb_appendf(sb, "\"queue_rank\":%d,\"request_id\":%d,\"vehicle_id\":",
                       i + 1, req->request_id);
            sb_append_json_str(sb, req->vehicle_id);
            sb_append_str(sb, ",\"vehicle_type\":");
            sb_append_json_str(sb, req->vehicle_type);
            sb_appendf(sb, ",\"priority\":%d,\"priority_label\":", (int)req->priority);
            sb_append_json_str(sb, emergency_priority_str(req->priority));
            sb_appendf(sb, ",\"start_intersection\":%d,\"start_name\":", req->start_intersection);
            sb_append_json_str(sb, si ? si->name : "?");
            sb_appendf(sb, ",\"dest_intersection\":%d,\"dest_name\":", req->dest_intersection);
            sb_append_json_str(sb, di ? di->name : "?");
            sb_append_str(sb, ",\"hospital_name\":");
            sb_append_json_str(sb, hp ? hp->name : "");
            sb_append_str(sb, "}");
        }
    }
    sb_append_str(sb, "],");

    /* All requests */
    sb_append_str(sb, "\"requests\":[");
    for (int i = 0; i < mgr->num_requests; i++) {
        const EmergencyRequest *req = &mgr->requests[i];
        const Intersection *si = graph_get_intersection(g, req->start_intersection);
        const Intersection *di = graph_get_intersection(g, req->dest_intersection);
        const Hospital *hp = emergency_find_hospital(mgr, req->hospital_id);
        if (i > 0) sb_append_str(sb, ",");
        sb_append_str(sb, "{");
        sb_appendf(sb, "\"request_id\":%d,\"vehicle_id\":", req->request_id);
        sb_append_json_str(sb, req->vehicle_id);
        sb_append_str(sb, ",\"vehicle_type\":");
        sb_append_json_str(sb, req->vehicle_type);
        sb_appendf(sb, ",\"priority\":%d,\"priority_label\":", (int)req->priority);
        sb_append_json_str(sb, emergency_priority_str(req->priority));
        sb_appendf(sb, ",\"status\":%d,\"status_label\":", (int)req->status);
        sb_append_json_str(sb, emergency_status_str(req->status));
        sb_appendf(sb, ",\"start_intersection\":%d,\"start_name\":", req->start_intersection);
        sb_append_json_str(sb, si ? si->name : "?");
        sb_appendf(sb, ",\"dest_intersection\":%d,\"dest_name\":", req->dest_intersection);
        sb_append_json_str(sb, di ? di->name : "?");
        sb_appendf(sb, ",\"hospital_id\":%d,\"hospital_name\":", req->hospital_id);
        sb_append_json_str(sb, hp ? hp->name : "");
        sb_appendf(sb, ",\"green_corridor_active\":%s,"
                       "\"signals_changed\":%d,\"normal_wait_sec\":%d,"
                       "\"corridor_wait_sec\":%d,\"time_saved_sec\":%d,"
                       "\"reroute_count\":%d,\"route\":",
                   req->green_corridor_active ? "true" : "false",
                   req->signals_changed, req->normal_wait_sec,
                   req->corridor_wait_sec, req->time_saved_sec,
                   req->reroute_count);
        serialize_route_json(sb, g, &req->route);
        sb_append_str(sb, "}");
    }
    sb_append_str(sb, "]}");
}

/* ---------- HTTP Request Dispatcher ---------- */

static void handle_client(net_socket_t client, Graph *g, EmergencyManager *mgr,
                          SignalManager *sm, const char *base_prefix) {
    char req_buf[16384];
    int total = 0;
    char *header_end = NULL;

    while (total < (int)sizeof(req_buf) - 1) {
        int n = recv(client, req_buf + total, (int)sizeof(req_buf) - 1 - total, 0);
        if (n <= 0) {
            break;
        }
        total += n;
        req_buf[total] = '\0';
        header_end = strstr(req_buf, "\r\n\r\n");
        if (header_end != NULL) {
            break;
        }
    }

    if (total <= 0 || header_end == NULL) {
        return;
    }

    /* Check Content-Length and read remaining POST body if needed */
    int content_length = 0;
    const char *cl = strstr(req_buf, "Content-Length:");
    if (cl == NULL) {
        cl = strstr(req_buf, "content-length:");
    }
    if (cl != NULL && cl < header_end) {
        content_length = atoi(cl + 15);
    }

    char *body = header_end + 4;
    int header_bytes = (int)(body - req_buf);
    while (total - header_bytes < content_length && total < (int)sizeof(req_buf) - 1) {
        int n = recv(client, req_buf + total, (int)sizeof(req_buf) - 1 - total, 0);
        if (n <= 0) {
            break;
        }
        total += n;
        req_buf[total] = '\0';
    }

    /* Parse request line: METHOD /path?query HTTP/1.1 */
    char method[16] = {0};
    char full_path[512] = {0};
    if (sscanf(req_buf, "%15s %511s", method, full_path) != 2) {
        send_json(client, 400, "Bad Request", "{\"ok\":false,\"message\":\"Malformed HTTP request\"}");
        return;
    }

    char path[256] = {0};
    const char *query = "";
    char *qmark = strchr(full_path, '?');
    if (qmark != NULL) {
        size_t plen = (size_t)(qmark - full_path);
        if (plen >= sizeof(path)) plen = sizeof(path) - 1;
        memcpy(path, full_path, plen);
        path[plen] = '\0';
        query = qmark + 1;
    } else {
        strncpy(path, full_path, sizeof(path) - 1);
    }

    const char *params = (strcmp(method, "POST") == 0 && body[0] != '\0') ? body : query;

    /* Static frontend routes */
    if (strcmp(method, "GET") == 0 &&
        (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0)) {
        char fp[FILE_PATH_MAX];
        snprintf(fp, sizeof(fp), "%sfrontend/index.html", base_prefix);
        send_static_file(client, fp, "text/html; charset=utf-8");
        return;
    }
    if (strcmp(method, "GET") == 0 && strcmp(path, "/style.css") == 0) {
        char fp[FILE_PATH_MAX];
        snprintf(fp, sizeof(fp), "%sfrontend/style.css", base_prefix);
        send_static_file(client, fp, "text/css; charset=utf-8");
        return;
    }
    if (strcmp(method, "GET") == 0 && strcmp(path, "/script.js") == 0) {
        char fp[FILE_PATH_MAX];
        snprintf(fp, sizeof(fp), "%sfrontend/script.js", base_prefix);
        send_static_file(client, fp, "application/javascript; charset=utf-8");
        return;
    }

    /* API: GET /api/state */
    if (strcmp(method, "GET") == 0 && strcmp(path, "/api/state") == 0) {
        StrBuf sb;
        if (!sb_init(&sb, 16384)) {
            send_json(client, 500, "Internal Server Error", "{\"ok\":false}");
            return;
        }
        build_full_state_json(&sb, g, mgr, sm);
        send_json(client, 200, "OK", sb.data);
        sb_free(&sb);
        return;
    }

    /* API: GET /api/route?src=...&dest=... */
    if (strcmp(path, "/api/route") == 0) {
        char s_buf[32], d_buf[32];
        if (!get_form_param(params, "src", s_buf, sizeof(s_buf)) ||
            !get_form_param(params, "dest", d_buf, sizeof(d_buf))) {
            send_json(client, 400, "Bad Request",
                      "{\"ok\":false,\"message\":\"Missing src or dest parameter.\"}");
            return;
        }
        int src = atoi(s_buf);
        int dest = atoi(d_buf);

        RouteResult primary, min_edge;
        RouteResult alts[MAX_ALTERNATE_ROUTES];
        CorridorSimulation sim;

        dijkstra_find_fastest_route(g, src, dest, &primary);
        bfs_find_min_edge_route(g, src, dest, &min_edge);
        int alt_count = bfs_find_alternate_routes(g, src, dest, &primary,
                                                  alts, MAX_ALTERNATE_ROUTES);
        signal_simulate_route(sm, g, &primary, &sim);

        StrBuf sb;
        if (!sb_init(&sb, 4096)) {
            send_json(client, 500, "Internal Server Error", "{\"ok\":false}");
            return;
        }
        sb_appendf(&sb, "{\"ok\":%s,\"primary\":", primary.found ? "true" : "false");
        serialize_route_json(&sb, g, &primary);
        sb_append_str(&sb, ",\"simulation\":");
        serialize_corridor_sim_json(&sb, &sim);
        sb_append_str(&sb, ",\"min_edge\":");
        serialize_route_json(&sb, g, &min_edge);
        sb_append_str(&sb, ",\"alternates\":[");
        for (int i = 0; i < alt_count; i++) {
            if (i > 0) sb_append_str(&sb, ",");
            serialize_route_json(&sb, g, &alts[i]);
        }
        sb_append_str(&sb, "]}");
        send_json(client, 200, "OK", sb.data);
        sb_free(&sb);
        return;
    }

    /* API: POST /api/requests */
    if (strcmp(method, "POST") == 0 && strcmp(path, "/api/requests") == 0) {
        char vid[MAX_VEH_ID_LEN], vtype[MAX_VEH_TYPE_LEN];
        char start_s[16], hosp_s[16], dest_s[16], prio_s[16], auto_s[8];

        get_form_param(params, "vehicle_id", vid, sizeof(vid));
        get_form_param(params, "vehicle_type", vtype, sizeof(vtype));
        get_form_param(params, "start", start_s, sizeof(start_s));
        get_form_param(params, "hospital_id", hosp_s, sizeof(hosp_s));
        get_form_param(params, "dest", dest_s, sizeof(dest_s));
        get_form_param(params, "priority", prio_s, sizeof(prio_s));
        get_form_param(params, "auto_dispatch", auto_s, sizeof(auto_s));

        int start_id = (start_s[0] != '\0') ? atoi(start_s) : -1;
        int hosp_id = (hosp_s[0] != '\0') ? atoi(hosp_s) : 0;
        int prio = atoi(prio_s);
        int req_id = 0;

        if (hosp_id > 0) {
            req_id = emergency_register_request(mgr, g, vid, vtype, start_id,
                                                hosp_id, (EmergencyPriority)prio);
        } else {
            int dest_id = (dest_s[0] != '\0') ? atoi(dest_s) : -1;
            req_id = emergency_register_to_intersection(mgr, g, vid, vtype,
                                                        start_id, dest_id, 0,
                                                        (EmergencyPriority)prio);
        }

        if (req_id <= 0) {
            send_json(client, 400, "Bad Request",
                      "{\"ok\":false,\"message\":\"Invalid registration fields or duplicate active vehicle ID.\"}");
            return;
        }

        if (strcmp(auto_s, "1") == 0) {
            corridor_dispatch_and_activate(g, mgr, sm);
        }
        file_save_all_data(g, mgr, sm, base_prefix);

        char resp[256];
        snprintf(resp, sizeof(resp),
                 "{\"ok\":true,\"request_id\":%d,\"message\":\"Emergency request registered in Priority Queue.\"}",
                 req_id);
        send_json(client, 200, "OK", resp);
        return;
    }

    /* API: POST /api/dispatch */
    if (strcmp(method, "POST") == 0 && strcmp(path, "/api/dispatch") == 0) {
        EmergencyRequest *req = corridor_dispatch_and_activate(g, mgr, sm);
        if (req == NULL) {
            send_json(client, 400, "Bad Request",
                      "{\"ok\":false,\"message\":\"No pending emergency requests in queue.\"}");
            return;
        }
        file_save_all_data(g, mgr, sm, base_prefix);
        StrBuf sb;
        sb_init(&sb, 512);
        sb_appendf(&sb, "{\"ok\":true,\"request_id\":%d,\"vehicle_id\":", req->request_id);
        sb_append_json_str(&sb, req->vehicle_id);
        sb_append_str(&sb, ",\"status\":");
        sb_append_json_str(&sb, emergency_status_str(req->status));
        sb_appendf(&sb, ",\"time_saved_sec\":%d}", req->time_saved_sec);
        send_json(client, 200, "OK", sb.data);
        sb_free(&sb);
        return;
    }

    /* API: POST /api/complete */
    if (strcmp(method, "POST") == 0 && strcmp(path, "/api/complete") == 0) {
        char rid_s[16];
        get_form_param(params, "request_id", rid_s, sizeof(rid_s));
        int rid = atoi(rid_s);
        if (!corridor_complete_and_release(mgr, sm, rid)) {
            send_json(client, 400, "Bad Request",
                      "{\"ok\":false,\"message\":\"Request is not active or not found.\"}");
            return;
        }
        file_save_all_data(g, mgr, sm, base_prefix);
        send_json(client, 200, "OK", "{\"ok\":true,\"message\":\"Journey completed and Green Corridor released.\"}");
        return;
    }

    /* API: POST /api/roads/block */
    if (strcmp(method, "POST") == 0 && strcmp(path, "/api/roads/block") == 0) {
        char rid_s[16], reason[MAX_REASON_LEN];
        get_form_param(params, "road_id", rid_s, sizeof(rid_s));
        get_form_param(params, "reason", reason, sizeof(reason));
        int road_id = atoi(rid_s);

        RerouteSummary summary;
        if (!corridor_block_road_and_reroute(g, mgr, sm, road_id, reason, &summary)) {
            send_json(client, 400, "Bad Request",
                      "{\"ok\":false,\"message\":\"Road ID not found.\"}");
            return;
        }
        file_save_all_data(g, mgr, sm, base_prefix);

        char resp[256];
        snprintf(resp, sizeof(resp),
                 "{\"ok\":true,\"affected_count\":%d,\"rerouted_count\":%d,"
                 "\"unreachable_count\":%d}",
                 summary.affected_count, summary.rerouted_count, summary.unreachable_count);
        send_json(client, 200, "OK", resp);
        return;
    }

    /* API: POST /api/roads/unblock */
    if (strcmp(method, "POST") == 0 && strcmp(path, "/api/roads/unblock") == 0) {
        char rid_s[16];
        get_form_param(params, "road_id", rid_s, sizeof(rid_s));
        int road_id = atoi(rid_s);

        RerouteSummary summary;
        if (!corridor_unblock_road_and_reroute(g, mgr, sm, road_id, &summary)) {
            send_json(client, 400, "Bad Request",
                      "{\"ok\":false,\"message\":\"Road ID not found.\"}");
            return;
        }
        file_save_all_data(g, mgr, sm, base_prefix);

        char resp[256];
        snprintf(resp, sizeof(resp),
                 "{\"ok\":true,\"affected_count\":%d,\"rerouted_count\":%d}",
                 summary.affected_count, summary.rerouted_count);
        send_json(client, 200, "OK", resp);
        return;
    }

    /* API: POST /api/signals/cycle */
    if (strcmp(method, "POST") == 0 && strcmp(path, "/api/signals/cycle") == 0) {
        signal_advance_normal_cycle(sm);
        file_save_all_data(g, mgr, sm, base_prefix);
        send_json(client, 200, "OK", "{\"ok\":true,\"message\":\"Signal cycle advanced.\"}");
        return;
    }

    /* API: POST /api/reports/save */
    if (strcmp(method, "POST") == 0 && strcmp(path, "/api/reports/save") == 0) {
        char rid_s[16];
        get_form_param(params, "request_id", rid_s, sizeof(rid_s));
        EmergencyRequest *req = emergency_find_request(mgr, atoi(rid_s));
        if (req == NULL) {
            send_json(client, 404, "Not Found",
                      "{\"ok\":false,\"message\":\"Emergency request not found.\"}");
            return;
        }

        char reports_dir[FILE_PATH_MAX];
        char report_path[FILE_PATH_MAX];
        snprintf(reports_dir, sizeof(reports_dir), "%sreports", base_prefix);
        if (!file_save_journey_report(g, mgr, req, reports_dir,
                                      report_path, sizeof(report_path))) {
            send_json(client, 500, "Internal Server Error",
                      "{\"ok\":false,\"message\":\"Could not write report file.\"}");
            return;
        }

        StrBuf sb;
        sb_init(&sb, 512);
        sb_append_str(&sb, "{\"ok\":true,\"filepath\":");
        sb_append_json_str(&sb, report_path);
        sb_append_str(&sb, "}");
        send_json(client, 200, "OK", sb.data);
        sb_free(&sb);
        return;
    }

    /* API: POST /api/reset */
    if (strcmp(method, "POST") == 0 && strcmp(path, "/api/reset") == 0) {
        for (int i = 0; i < g->num_roads; i++) {
            if (g->roads[i].is_blocked) {
                graph_set_road_blocked(g, g->roads[i].id, 0, NULL);
            }
        }
        mgr->num_requests = 0;
        mgr->next_request_id = 1;
        pq_init(&mgr->pending_pq);
        signal_manager_init(sm, g);
        file_save_all_data(g, mgr, sm, base_prefix);
        send_json(client, 200, "OK", "{\"ok\":true,\"message\":\"Simulation reset to baseline.\"}");
        return;
    }

    send_json(client, 404, "Not Found", "{\"ok\":false,\"message\":\"API endpoint not found.\"}");
}

int server_start(Graph *g, EmergencyManager *mgr, SignalManager *sm,
                 const char *base_prefix, int port) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "Error: WSAStartup failed.\n");
        return 1;
    }
#endif

    net_socket_t listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_sock == NET_INVALID_SOCKET) {
        fprintf(stderr, "Error: Could not create socket.\n");
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    int opt = 1;
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(listen_sock, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        fprintf(stderr, "Error: Failed to bind port %d. Is another instance running?\n", port);
        NET_CLOSE(listen_sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    if (listen(listen_sock, 16) != 0) {
        fprintf(stderr, "Error: listen() failed on port %d.\n", port);
        NET_CLOSE(listen_sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    printf("============================================================\n");
    printf("  Emergency Vehicle Green Corridor System - Web Server\n");
    printf("  Open in browser: http://127.0.0.1:%d\n", port);
    printf("  Press Ctrl+C to stop the server.\n");
    printf("============================================================\n");
    fflush(stdout);

    while (1) {
        struct sockaddr_in client_addr;
#ifdef _WIN32
        int client_len = (int)sizeof(client_addr);
#else
        socklen_t client_len = sizeof(client_addr);
#endif
        net_socket_t client = accept(listen_sock, (struct sockaddr *)&client_addr, &client_len);
        if (client == NET_INVALID_SOCKET) {
            continue;
        }
        handle_client(client, g, mgr, sm, base_prefix);
        NET_CLOSE(client);
    }

    NET_CLOSE(listen_sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
