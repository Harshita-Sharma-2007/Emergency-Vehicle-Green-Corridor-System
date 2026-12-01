#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include "graph.h"
#include "emergency.h"
#include "traffic_signal.h"
#include <stddef.h>

/*
 * file_handler.h
 * --------------
 * CSV Persistence & Journey Report generation module using C file I/O.
 *
 * Concepts demonstrated:
 * - Loading and saving city intersections, signals, roads, hospitals, and
 *   emergency history across program restarts via CSV files.
 * - Safe manual CSV tokenization (preserving empty fields).
 * - Generating formatted journey report text files in `reports/`.
 */

#define FILE_PATH_MAX 260

/* Resolve project base directory (checks "data/roads.csv" vs "../data/roads.csv") */
const char *file_detect_base_prefix(void);

/* Load datasets from CSV files */
int file_load_signals_and_intersections(Graph *g, SignalManager *sm, const char *filepath);
int file_load_roads(Graph *g, const char *filepath);
int file_load_hospitals(EmergencyManager *mgr, const Graph *g, const char *filepath);
int file_load_emergency_history(EmergencyManager *mgr, const Graph *g,
                                SignalManager *sm, const char *filepath);

/* Save datasets to CSV files */
int file_save_signals(const Graph *g, const SignalManager *sm, const char *filepath);
int file_save_roads(const Graph *g, const char *filepath);
int file_save_hospitals(const EmergencyManager *mgr, const char *filepath);
int file_save_emergency_history(const EmergencyManager *mgr, const char *filepath);

/* High-level load/save helpers using detected base prefix ("./" or "../") */
int file_load_all_data(Graph *g, EmergencyManager *mgr, SignalManager *sm,
                       const char *base_prefix);
int file_save_all_data(const Graph *g, const EmergencyManager *mgr,
                       const SignalManager *sm, const char *base_prefix);

/* Journey Report generation */
int file_save_journey_report(const Graph *g, const EmergencyManager *mgr,
                             const EmergencyRequest *req, const char *reports_dir,
                             char *out_filepath, size_t max_path);

#endif /* FILE_HANDLER_H */
