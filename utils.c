#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <sys/resource.h>
#include <unistd.h>

#include "utils.h"

/* COLOR DEFINITIONS */

#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_GREEN   "\033[32m"

/* CPU COLOR LOGIC */

const char* cpu_color(double cpu) {
    if (cpu >= 80.0)
        return COLOR_RED;
    else if (cpu >= 50.0)
        return COLOR_YELLOW;
    else
        return COLOR_GREEN;
}

/* LABELING LOGIC */

const char *label_process(const ProcessInfo *proc) {
    if (!proc || strlen(proc->name) == 0)
        return "unknown";

    if (strstr(proc->name, "chrome") ||
        strstr(proc->name, "firefox") ||
        strstr(proc->name, "safari"))
        return "browser";

    if (strstr(proc->name, "python") ||
        strstr(proc->name, "node") ||
        strstr(proc->name, "bash") ||
        strstr(proc->name, "sh"))
        return "script";

    if (strstr(proc->name, "gcc") ||
        strstr(proc->name, "clang") ||
        strstr(proc->name, "make"))
        return "build";

    return "background";
}

/* STATUS FORMATTER */

void format_status(const char *raw_status, char *out, size_t out_size) {
    if (!raw_status || !out) return;

    if (strncmp(raw_status, "R", 1) == 0)
        snprintf(out, out_size, "RUN");
    else if (strncmp(raw_status, "S", 1) == 0)
        snprintf(out, out_size, "SLEEP");
    else
        snprintf(out, out_size, "%s", raw_status);
}

/* PRIORITY ADJUSTMENT */

int maybe_lower_priority(const ProcessInfo *proc, double threshold_cpu) {
    if (!proc) return 0;

    if (proc->cpu_percent < threshold_cpu)
        return 0;

    int current = getpriority(PRIO_PROCESS, proc->pid);
    if (current == -1 && errno != 0)
        return 0;

    int new_nice = current + 5;
    if (new_nice > 19)
        new_nice = 19;

    if (setpriority(PRIO_PROCESS, proc->pid, new_nice) == -1)
        return 0;

    return 1;
}

/* TERMINAL HELPERS */

void clear_screen(void) {
    printf("\033[H\033[J");
}

/* DASHBOARD HEADER */

void print_dashboard_header(void) {
    printf("PID     CPU%%   STATUS   LABEL       NAME\n");
    printf("-------------------------------------------------------\n");

    printf("Legend: ");
    printf("%sLOW%s ", COLOR_GREEN, COLOR_RESET);
    printf("%sMED%s ", COLOR_YELLOW, COLOR_RESET);
    printf("%sHIGH%s\n\n", COLOR_RED, COLOR_RESET);
}

/* PRINT PROCESS ROW */

void print_process_row(const ProcessInfo *proc, int is_hot) {
    (void)is_hot;

    if (!proc) return;

    const char *color = cpu_color(proc->cpu_percent);

    char status[16];
    format_status(proc->status, status, sizeof(status));

    const char *label = label_process(proc);

    printf("%s%-6d %-6.1f %-8s %-12s %s%s\n",
           color,
           proc->pid,
           proc->cpu_percent,
           status,
           label,
           proc->name,
           COLOR_RESET);
}
