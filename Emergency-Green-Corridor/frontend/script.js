/* Minimal Frontend Controller communicating with the C11 Backend HTTP Server */

let appState = null;
let selectedReportReqId = null;

const SECTION_META = {
  dashboard: {
    title: "Operations Dashboard",
    subtitle: "Live statistics, city road network, and active green corridors"
  },
  planner: {
    title: "Route Planner",
    subtitle: "Dijkstra fastest-time optimization and BFS alternate path exploration"
  },
  signals: {
    title: "Traffic Signal Monitor",
    subtitle: "Live intersection signal states and green corridor preemption"
  },
  roads: {
    title: "Road Management",
    subtitle: "Simulate accidents/closures and observe automatic rerouting"
  },
  requests: {
    title: "Emergency Requests",
    subtitle: "Vehicle registration and Max-Heap Priority Queue dispatch"
  },
  reports: {
    title: "Journey Reports",
    subtitle: "Route analytics, signal savings, and C file-system report export"
  }
};

function showToast(msg, type = "success") {
  const el = document.getElementById("toast-banner");
  el.textContent = msg;
  el.className = `toast ${type}`;
  clearTimeout(showToast._timer);
  showToast._timer = setTimeout(() => {
    el.className = "toast hidden";
  }, 5000);
}

async function apiGet(url) {
  const res = await fetch(url);
  return res.json();
}

async function apiPost(url, paramsObj = {}) {
  const body = new URLSearchParams(paramsObj);
  const res = await fetch(url, {
    method: "POST",
    headers: { "Content-Type": "application/x-www-form-urlencoded" },
    body: body.toString()
  });
  return res.json();
}

function escapeHtml(text) {
  const div = document.createElement("div");
  div.textContent = text == null ? "" : String(text);
  return div.innerHTML;
}

function priorityBadge(label) {
  if (label === "CRITICAL") return '<span class="badge badge-red">CRITICAL</span>';
  if (label === "HIGH") return '<span class="badge badge-amber">HIGH</span>';
  if (label === "MEDIUM") return '<span class="badge badge-blue">MEDIUM</span>';
  return '<span class="badge badge-slate">LOW</span>';
}

function statusBadge(label) {
  if (label === "ACTIVE") return '<span class="badge badge-green">ACTIVE</span>';
  if (label === "PENDING") return '<span class="badge badge-amber">PENDING</span>';
  if (label === "COMPLETED") return '<span class="badge badge-blue">COMPLETED</span>';
  return '<span class="badge badge-red">UNREACHABLE</span>';
}

function signalBadge(state) {
  if (state === "GREEN") return '<span class="badge badge-green">GREEN</span>';
  if (state === "YELLOW") return '<span class="badge badge-amber">YELLOW</span>';
  return '<span class="badge badge-red">RED</span>';
}

function switchSection(sectionId) {
  document.querySelectorAll(".nav-btn").forEach((btn) => {
    btn.classList.toggle("active", btn.dataset.section === sectionId);
  });
  document.querySelectorAll(".panel-section").forEach((sec) => {
    sec.classList.toggle("active", sec.id === `sec-${sectionId}`);
  });
  const meta = SECTION_META[sectionId] || SECTION_META.dashboard;
  document.getElementById("page-title").textContent = meta.title;
  document.getElementById("page-subtitle").textContent = meta.subtitle;
}

/* Populate dropdown selectors cleanly without losing current user selections */
function populateDropdowns(state) {
  const interSelects = [
    document.getElementById("plan-src"),
    document.getElementById("plan-dest"),
    document.getElementById("reg-start")
  ];
  interSelects.forEach((sel, idx) => {
    const prev = sel.value;
    sel.innerHTML = state.intersections
      .map((i) => {
        const tag = i.is_hospital ? " [Hospital]" : "";
        return `<option value="${i.id}">[${i.id}] ${escapeHtml(i.name)}${tag}</option>`;
      })
      .join("");
    if (prev && [...sel.options].some((o) => o.value === prev)) {
      sel.value = prev;
    } else if (idx === 1 && state.hospitals.length > 0) {
      sel.value = String(state.hospitals[0].intersection_id);
    }
  });

  const hospSel = document.getElementById("reg-hospital");
  const prevH = hospSel.value;
  hospSel.innerHTML = state.hospitals
    .map((h) => `<option value="${h.id}">${escapeHtml(h.name)} (Node ${h.intersection_id})</option>`)
    .join("");
  if (prevH && [...hospSel.options].some((o) => o.value === prevH)) {
    hospSel.value = prevH;
  }
}

/* Render SVG city network graph with live blocked roads and active corridors */
function renderCityMap(state) {
  const svg = document.getElementById("city-map-svg");
  const interMap = {};
  state.intersections.forEach((i) => { interMap[i.id] = i; });

  const signalMap = {};
  state.signals.forEach((s) => { signalMap[s.intersection_id] = s; });

  const corridorRoadIds = new Set();
  state.requests.forEach((req) => {
    if (req.status_label === "ACTIVE" && req.green_corridor_active && req.route.road_ids) {
      req.route.road_ids.forEach((rid) => corridorRoadIds.add(rid));
    }
  });

  let html = "";

  /* Draw edges */
  state.roads.forEach((r) => {
    const u = interMap[r.src];
    const v = interMap[r.dest];
    if (!u || !v) return;

    let stroke = "#94a3b8";
    let width = 3;
    let dash = "";
    if (r.is_blocked) {
      stroke = "#dc2626";
      width = 4;
      dash = 'stroke-dasharray="7 5"';
    } else if (corridorRoadIds.has(r.id)) {
      stroke = "#16a34a";
      width = 6;
    }

    const mx = (u.x + v.x) / 2;
    const my = (u.y + v.y) / 2;
    html += `<line x1="${u.x}" y1="${u.y}" x2="${v.x}" y2="${v.y}" stroke="${stroke}" stroke-width="${width}" ${dash} stroke-linecap="round" />`;
    html += `<rect x="${mx - 12}" y="${my - 9}" width="24" height="16" rx="4" fill="#ffffff" stroke="${stroke}" stroke-width="1"/>`;
    html += `<text x="${mx}" y="${my + 3}" text-anchor="middle" font-size="10" font-weight="700" fill="#0f172a">#${r.id}</text>`;
  });

  /* Draw vertices */
  state.intersections.forEach((i) => {
    const sig = signalMap[i.id];
    let fill = "#ffffff";
    let stroke = "#0f172a";
    let r = 16;

    if (i.is_hospital) {
      fill = "#fee2e2";
      stroke = "#dc2626";
      r = 19;
    } else if (sig && sig.corridor_active) {
      fill = "#dcfce7";
      stroke = "#16a34a";
    }

    html += `<circle cx="${i.x}" cy="${i.y}" r="${r}" fill="${fill}" stroke="${stroke}" stroke-width="2.5"/>`;
    html += `<text x="${i.x}" y="${i.y + 4}" text-anchor="middle" font-size="12" font-weight="700" fill="#0f172a">${i.id}</text>`;

    /* Signal indicator dot */
    if (sig) {
      const dotColor = sig.current_state === "GREEN"
        ? "#16a34a"
        : (sig.current_state === "YELLOW" ? "#d97706" : "#dc2626");
      html += `<circle cx="${i.x + r - 3}" cy="${i.y - r + 3}" r="5.5" fill="${dotColor}" stroke="#ffffff" stroke-width="1.5"/>`;
    }

    /* Label */
    const labelY = i.y + r + 14;
    html += `<text x="${i.x}" y="${labelY}" text-anchor="middle" font-size="11" font-weight="600" fill="#1e293b">${escapeHtml(i.name)}</text>`;
  });

  svg.innerHTML = html;
}

function renderDashboard(state) {
  const s = state.stats;
  document.getElementById("stat-total-req").textContent = s.total_requests;
  document.getElementById("stat-pending-sub").textContent = `${s.pending_requests} pending in queue`;
  document.getElementById("stat-active-veh").textContent = s.active_vehicles;
  document.getElementById("stat-avail-roads").textContent = s.available_roads;
  document.getElementById("stat-total-roads-sub").textContent = `of ${s.total_roads} total roads`;
  document.getElementById("stat-blocked-roads").textContent = s.blocked_roads;
  document.getElementById("stat-active-corridors").textContent = s.active_corridors;
  document.getElementById("stat-signals-sub").textContent = `${s.total_signals} city signals`;

  renderCityMap(state);

  const activeBox = document.getElementById("dash-active-list");
  const activeReqs = state.requests.filter((r) => r.status_label === "ACTIVE");
  if (activeReqs.length === 0) {
    activeBox.innerHTML = '<p class="empty-msg">No active green corridors right now.</p>';
  } else {
    activeBox.innerHTML = activeReqs.map((r) => `
      <div class="mini-item corridor-item">
        <div class="mini-top">
          <strong>${escapeHtml(r.vehicle_id)} (${escapeHtml(r.vehicle_type)})</strong>
          ${priorityBadge(r.priority_label)}
        </div>
        <div class="mini-meta">${escapeHtml(r.start_name)} &rarr; ${escapeHtml(r.dest_name)}</div>
        <div class="mini-meta">
          ${r.route.total_distance_km.toFixed(2)} km | ${r.route.total_time_sec}s travel |
          <strong>${r.time_saved_sec}s saved</strong>
        </div>
      </div>
    `).join("");
  }

  const pqBox = document.getElementById("dash-queue-list");
  if (state.pending_queue.length === 0) {
    pqBox.innerHTML = '<p class="empty-msg">Priority queue is empty.</p>';
  } else {
    pqBox.innerHTML = state.pending_queue.map((q) => `
      <div class="mini-item">
        <div class="mini-top">
          <strong>#${q.queue_rank} ${escapeHtml(q.vehicle_id)}</strong>
          ${priorityBadge(q.priority_label)}
        </div>
        <div class="mini-meta">${escapeHtml(q.start_name)} &rarr; ${escapeHtml(q.dest_name)}</div>
      </div>
    `).join("");
  }
}

function renderSignals(state) {
  const tbody = document.getElementById("signals-tbody");
  tbody.innerHTML = state.signals.map((sig) => `
    <tr>
      <td><strong>#${sig.intersection_id}</strong></td>
      <td>${escapeHtml(sig.name)}</td>
      <td>${signalBadge(sig.base_state)}</td>
      <td>${signalBadge(sig.current_state)}</td>
      <td>${sig.normal_wait_sec} sec</td>
      <td>
        ${sig.corridor_active
          ? `<span class="badge badge-green">ACTIVE (${sig.preemption_count} corridor)</span>`
          : '<span class="badge badge-slate">NORMAL CYCLE</span>'}
      </td>
    </tr>
  `).join("");
}

function renderRoads(state) {
  const tbody = document.getElementById("roads-tbody");
  tbody.innerHTML = state.roads.map((r) => `
    <tr>
      <td><strong>#${r.id}</strong></td>
      <td>${escapeHtml(r.name)}</td>
      <td>[${r.src}] ${escapeHtml(r.src_name)} &harr; [${r.dest}] ${escapeHtml(r.dest_name)}</td>
      <td>${r.distance_km.toFixed(2)} km</td>
      <td>${r.travel_time_sec} sec</td>
      <td>
        ${r.is_blocked
          ? '<span class="badge badge-red">BLOCKED</span>'
          : '<span class="badge badge-green">OPEN</span>'}
      </td>
      <td>${r.is_blocked ? escapeHtml(r.block_reason || "Closed") : "-"}</td>
      <td>
        ${r.is_blocked
          ? `<button class="btn btn-green btn-sm" onclick="handleUnblockRoad(${r.id})">Unblock</button>`
          : `<button class="btn btn-red btn-sm" onclick="handleBlockRoad(${r.id}, '${escapeHtml(r.name)}')">Block</button>`}
      </td>
    </tr>
  `).join("");
}

function renderRequests(state) {
  const pqTbody = document.getElementById("pq-tbody");
  if (state.pending_queue.length === 0) {
    pqTbody.innerHTML = '<tr><td colspan="7" class="empty-msg">No pending emergency requests in queue.</td></tr>';
  } else {
    pqTbody.innerHTML = state.pending_queue.map((q) => `
      <tr>
        <td><strong>#${q.queue_rank}</strong></td>
        <td>Req #${q.request_id}</td>
        <td><strong>${escapeHtml(q.vehicle_id)}</strong></td>
        <td>${escapeHtml(q.vehicle_type)}</td>
        <td>${priorityBadge(q.priority_label)}</td>
        <td>[${q.start_intersection}] ${escapeHtml(q.start_name)}</td>
        <td>[${q.dest_intersection}] ${escapeHtml(q.hospital_name || q.dest_name)}</td>
      </tr>
    `).join("");
  }

  const reqTbody = document.getElementById("requests-tbody");
  if (state.requests.length === 0) {
    reqTbody.innerHTML = '<tr><td colspan="8" class="empty-msg">No emergency vehicles registered yet.</td></tr>';
  } else {
    reqTbody.innerHTML = state.requests.map((r) => `
      <tr>
        <td>#${r.request_id}</td>
        <td><strong>${escapeHtml(r.vehicle_id)}</strong><br><span class="mini-meta">${escapeHtml(r.vehicle_type)}</span></td>
        <td>${priorityBadge(r.priority_label)}</td>
        <td>${escapeHtml(r.start_name)} &rarr; ${escapeHtml(r.dest_name)}</td>
        <td>${r.route.found ? `${r.route.total_distance_km.toFixed(2)} km / ${r.route.total_time_sec}s` : "-"}</td>
        <td>${r.route.found ? `<strong>${r.time_saved_sec}s</strong>` : "-"}</td>
        <td>${statusBadge(r.status_label)}</td>
        <td class="actions-cell">
          ${r.status_label === "ACTIVE"
            ? `<button class="btn btn-green btn-sm" onclick="handleCompleteRequest(${r.request_id})">Complete</button>`
            : ""}
          <button class="btn btn-outline btn-sm" onclick="openReportFor(${r.request_id})">Report</button>
        </td>
      </tr>
    `).join("");
  }
}

function renderReports(state) {
  const sel = document.getElementById("report-req-select");
  const body = document.getElementById("report-detail-body");

  if (state.requests.length === 0) {
    sel.innerHTML = "<option value=''>No requests available</option>";
    body.innerHTML = '<p class="empty-msg">Register and dispatch an emergency vehicle to inspect its Journey Report.</p>';
    return;
  }

  sel.innerHTML = state.requests.map((r) => `
    <option value="${r.request_id}">
      Req #${r.request_id} - ${escapeHtml(r.vehicle_id)} (${r.status_label})
    </option>
  `).join("");

  if (selectedReportReqId && state.requests.some((r) => r.request_id === selectedReportReqId)) {
    sel.value = String(selectedReportReqId);
  } else {
    selectedReportReqId = state.requests[0].request_id;
    sel.value = String(selectedReportReqId);
  }

  const req = state.requests.find((r) => r.request_id === Number(sel.value));
  if (!req) return;

  const normalTotal = req.route.total_time_sec + req.normal_wait_sec;
  const corridorTotal = req.route.total_time_sec + req.corridor_wait_sec;
  const maxBar = Math.max(normalTotal, 1);
  const normalPct = Math.round((normalTotal / maxBar) * 100);
  const corridorPct = Math.round((corridorTotal / maxBar) * 100);

  const routeStr = req.route.found
    ? req.route.path_names.map((n, idx) => `[${req.route.path[idx]}] ${escapeHtml(n)}`).join(" &rarr; ")
    : escapeHtml(req.route.status_msg || "No available route");

  body.innerHTML = `
    <div class="report-grid">
      <div class="report-kv"><span>Emergency Vehicle ID</span><strong>${escapeHtml(req.vehicle_id)} (${escapeHtml(req.vehicle_type)})</strong></div>
      <div class="report-kv"><span>Priority &amp; Status</span><strong>${req.priority_label} / ${req.status_label}</strong></div>
      <div class="report-kv"><span>Source</span><strong>[${req.start_intersection}] ${escapeHtml(req.start_name)}</strong></div>
      <div class="report-kv"><span>Destination</span><strong>[${req.dest_intersection}] ${escapeHtml(req.hospital_name || req.dest_name)}</strong></div>
      <div class="report-kv"><span>Total Distance</span><strong>${req.route.found ? req.route.total_distance_km.toFixed(2) + " km" : "-"}</strong></div>
      <div class="report-kv"><span>Estimated Travel Time</span><strong>${req.route.found ? req.route.total_time_sec + " sec" : "-"}</strong></div>
      <div class="report-kv"><span>Number of Intersections</span><strong>${req.route.path_length}</strong></div>
      <div class="report-kv"><span>Number of Signal Changes</span><strong>${req.signals_changed}</strong></div>
      <div class="report-kv"><span>Estimated Time Saved</span><strong style="color:#16a34a">${req.time_saved_sec} sec (${(req.time_saved_sec / 60).toFixed(1)} min)</strong></div>
      <div class="report-kv"><span>Dynamic Reroutes</span><strong>${req.reroute_count}</strong></div>
    </div>

    ${req.route.found ? `
      <div class="compare-bars">
        <div class="bar-row">
          <div class="bar-label">
            <span>Normal Traffic (Road ${req.route.total_time_sec}s + Signal Waits ${req.normal_wait_sec}s)</span>
            <span>${normalTotal} sec</span>
          </div>
          <div class="bar-track"><div class="bar-fill-normal" style="width:${normalPct}%"></div></div>
        </div>
        <div class="bar-row">
          <div class="bar-label">
            <span>Green Corridor (Road ${req.route.total_time_sec}s + Signal Waits ${req.corridor_wait_sec}s)</span>
            <span>${corridorTotal} sec</span>
          </div>
          <div class="bar-track"><div class="bar-fill-corridor" style="width:${corridorPct}%"></div></div>
        </div>
      </div>
    ` : ""}

    <div class="report-kv">
      <span>Selected Route</span>
      <strong style="font-size:13px">${routeStr}</strong>
    </div>
  `;
}

async function refreshState() {
  try {
    const state = await apiGet("/api/state");
    appState = state;
    populateDropdowns(state);
    renderDashboard(state);
    renderSignals(state);
    renderRoads(state);
    renderRequests(state);
    renderReports(state);
  } catch (err) {
    showToast("Could not connect to C backend server.", "error");
  }
}

/* User Action Handlers */
window.handleBlockRoad = async function (roadId, roadName) {
  const reason = window.prompt(`Reason for blocking Road #${roadId} (${roadName}):`, "Traffic accident");
  if (reason === null) return;
  const res = await apiPost("/api/roads/block", { road_id: roadId, reason: reason || "Road closed" });
  if (res.ok) {
    showToast(`Road #${roadId} blocked. Affected: ${res.affected_count}, Rerouted: ${res.rerouted_count}, Unreachable: ${res.unreachable_count}.`);
    await refreshState();
  } else {
    showToast(res.message || "Failed to block road.", "error");
  }
};

window.handleUnblockRoad = async function (roadId) {
  const res = await apiPost("/api/roads/unblock", { road_id: roadId });
  if (res.ok) {
    showToast(`Road #${roadId} unblocked. Re-evaluated/recovered routes: ${res.rerouted_count}.`);
    await refreshState();
  } else {
    showToast(res.message || "Failed to unblock road.", "error");
  }
};

window.handleCompleteRequest = async function (requestId) {
  const res = await apiPost("/api/complete", { request_id: requestId });
  if (res.ok) {
    showToast(res.message);
    await refreshState();
  } else {
    showToast(res.message || "Failed to complete request.", "error");
  }
};

window.openReportFor = function (requestId) {
  selectedReportReqId = requestId;
  switchSection("reports");
  if (appState) renderReports(appState);
};

/* Event Listeners */
document.querySelectorAll(".nav-btn").forEach((btn) => {
  btn.addEventListener("click", () => switchSection(btn.dataset.section));
});

document.getElementById("btn-refresh").addEventListener("click", refreshState);

async function dispatchNext() {
  const res = await apiPost("/api/dispatch");
  if (res.ok) {
    showToast(`Dispatched ${res.vehicle_id} (${res.status}) - ${res.time_saved_sec}s saved via Green Corridor.`);
    await refreshState();
  } else {
    showToast(res.message || "No pending requests to dispatch.", "error");
  }
}

document.getElementById("btn-quick-dispatch").addEventListener("click", dispatchNext);
document.getElementById("btn-dispatch-pq").addEventListener("click", dispatchNext);

document.getElementById("btn-cycle-signals").addEventListener("click", async () => {
  const res = await apiPost("/api/signals/cycle");
  if (res.ok) {
    showToast("Advanced normal signal cycle (active corridor signals kept GREEN).");
    await refreshState();
  }
});

document.getElementById("btn-reset-demo").addEventListener("click", async () => {
  if (!window.confirm("Unblock all roads and clear all emergency requests?")) return;
  const res = await apiPost("/api/reset");
  if (res.ok) {
    selectedReportReqId = null;
    showToast("Simulation reset to baseline city state.");
    await refreshState();
  }
});

document.getElementById("route-planner-form").addEventListener("submit", async (e) => {
  e.preventDefault();
  const src = document.getElementById("plan-src").value;
  const dest = document.getElementById("plan-dest").value;
  const data = await apiGet(`/api/route?src=${encodeURIComponent(src)}&dest=${encodeURIComponent(dest)}`);

  const box = document.getElementById("planner-results");
  box.classList.remove("hidden");

  const badge = document.getElementById("plan-status-badge");
  const primary = data.primary;
  const sim = data.simulation;

  if (!primary.found) {
    badge.className = "badge badge-red";
    badge.textContent = "UNREACHABLE";
    document.getElementById("plan-primary-summary").innerHTML =
      `<p class="empty-msg">${escapeHtml(primary.status_msg)}</p>`;
    document.getElementById("plan-corridor-sim").innerHTML = "";
    document.getElementById("plan-primary-steps").innerHTML = "";
  } else {
    badge.className = "badge badge-green";
    badge.textContent = "FASTEST ROUTE";
    document.getElementById("plan-primary-summary").innerHTML = `
      <div class="metric-chip"><span>Distance</span><strong>${primary.total_distance_km.toFixed(2)} km</strong></div>
      <div class="metric-chip"><span>Travel Time</span><strong>${primary.total_time_sec} sec (${(primary.total_time_sec / 60).toFixed(1)} min)</strong></div>
      <div class="metric-chip"><span>Intersections</span><strong>${primary.path_length}</strong></div>
      <div class="metric-chip"><span>Signals</span><strong>${primary.signal_count}</strong></div>
    `;
    document.getElementById("plan-corridor-sim").innerHTML = `
      <strong>Green Corridor Simulation:</strong>
      Normal traffic total = <strong>${sim.normal_total_sec}s</strong> (${sim.normal_wait_sec}s signal wait) vs
      Green Corridor total = <strong>${sim.corridor_total_sec}s</strong> (0s wait) &mdash;
      <strong>${sim.time_saved_sec}s saved</strong> (${sim.signals_changed} signal switches).
    `;
    document.getElementById("plan-primary-steps").innerHTML = primary.path_names.map((name, idx) => {
      const seg = primary.segments[idx];
      const segHtml = seg
        ? `<span class="hop-road">via Road #${seg.road_id} ${escapeHtml(seg.road_name)} (${seg.distance_km.toFixed(2)} km, ${seg.travel_time_sec}s)</span>`
        : "";
      return `<li><strong>[${primary.path[idx]}] ${escapeHtml(name)}</strong>${segHtml}</li>`;
    }).join("");
  }

  const bfsEl = document.getElementById("plan-bfs-summary");
  if (!data.min_edge.found) {
    bfsEl.innerHTML = `<p class="empty-msg">${escapeHtml(data.min_edge.status_msg)}</p>`;
  } else {
    const me = data.min_edge;
    bfsEl.innerHTML = `
      <div class="mini-meta" style="margin-bottom:6px">
        <strong>${me.path_length - 1} hops</strong> | ${me.total_distance_km.toFixed(2)} km | ${me.total_time_sec} sec
      </div>
      <div class="mini-meta">${me.path_names.map((n, i) => `[${me.path[i]}] ${escapeHtml(n)}`).join(" &rarr; ")}</div>
    `;
  }

  const altsEl = document.getElementById("plan-alternates-list");
  if (!data.alternates || data.alternates.length === 0) {
    altsEl.innerHTML = '<p class="empty-msg">No alternate routes available.</p>';
  } else {
    altsEl.innerHTML = data.alternates.map((a, idx) => `
      <div class="mini-item" style="margin-bottom:8px">
        <div class="mini-top">
          <strong>Alternate #${idx + 1}</strong>
          <span>${a.total_distance_km.toFixed(2)} km | ${a.total_time_sec}s | ${a.path_length - 1} hops</span>
        </div>
        <div class="mini-meta">${a.path_names.map((n, i) => `[${a.path[i]}] ${escapeHtml(n)}`).join(" &rarr; ")}</div>
      </div>
    `).join("");
  }
});

document.getElementById("register-vehicle-form").addEventListener("submit", async (e) => {
  e.preventDefault();
  const payload = {
    vehicle_id: document.getElementById("reg-veh-id").value.trim(),
    vehicle_type: document.getElementById("reg-veh-type").value,
    start: document.getElementById("reg-start").value,
    hospital_id: document.getElementById("reg-hospital").value,
    priority: document.getElementById("reg-priority").value,
    auto_dispatch: document.getElementById("reg-auto-dispatch").checked ? "1" : "0"
  };

  const res = await apiPost("/api/requests", payload);
  if (res.ok) {
    showToast(res.message);
    document.getElementById("reg-veh-id").value = "";
    await refreshState();
  } else {
    showToast(res.message || "Registration failed.", "error");
  }
});

document.getElementById("report-req-select").addEventListener("change", (e) => {
  selectedReportReqId = Number(e.target.value);
  if (appState) renderReports(appState);
});

document.getElementById("btn-save-report").addEventListener("click", async () => {
  const rid = document.getElementById("report-req-select").value;
  if (!rid) {
    showToast("Select a request first.", "error");
    return;
  }
  const res = await apiPost("/api/reports/save", { request_id: rid });
  if (res.ok) {
    showToast(`Journey report saved to ${res.filepath}`);
  } else {
    showToast(res.message || "Could not save report.", "error");
  }
});

/* Initial load */
refreshState();
