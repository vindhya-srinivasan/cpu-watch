#ifndef UTILS_H
#define UTILS_H

#include "process.h"
#include <stddef.h>
const char *label_process(const ProcessInfo *proc);
void format_status(const char *raw_status, char *out, size_t out_size);
int maybe_lower_priority(const ProcessInfo *proc, double threshold_cpu);
void clear_screen(void);
void print_dashboard_header(void);
void print_process_row(const ProcessInfo *proc, int is_hot);

#endif
