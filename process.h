#ifndef PROCESS_H
#define PROCESS_H

#include <sys/types.h>

#define PROC_NAME_LEN 128
#define PROC_LABEL_LEN 32
#define PROC_STATUS_LEN 32

typedef struct {
    pid_t pid;
    double cpu_percent;
    int nice_value;
    char status[PROC_STATUS_LEN];
    char name[PROC_NAME_LEN];
    char label[PROC_LABEL_LEN];
} ProcessInfo;

/* Refresh the process list using the platform's ps command. */
int scan_processes(ProcessInfo **out_list, int *out_count);

/* Free memory returned by scan_processes. */
void free_processes(ProcessInfo *list);

#endif
