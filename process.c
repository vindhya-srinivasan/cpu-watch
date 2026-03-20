#define _POSIX_C_SOURCE 200809L

#include "process.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void trim_newline(char *s) {
    if (!s) return;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

static void set_default_label(ProcessInfo *p) {
    snprintf(p->label, sizeof(p->label), "%s", "background");
}

static void set_default_status(ProcessInfo *p) {
    snprintf(p->status, sizeof(p->status), "%s", "?");
}

static void set_name_from_comm(ProcessInfo *p, const char *comm) {
    if (comm && *comm) {
        snprintf(p->name, sizeof(p->name), "%s", comm);
    } else {
        snprintf(p->name, sizeof(p->name), "%s", "unknown");
    }
}

/* Sort by CPU descending, then PID ascending */
static int compare_cpu_desc(const void *a, const void *b) {
    const ProcessInfo *pa = (const ProcessInfo *)a;
    const ProcessInfo *pb = (const ProcessInfo *)b;

    if (pb->cpu_percent > pa->cpu_percent) return 1;
    if (pb->cpu_percent < pa->cpu_percent) return -1;

    if (pa->pid < pb->pid) return -1;
    if (pa->pid > pb->pid) return 1;
    return 0;
}

int scan_processes(ProcessInfo **out_list, int *out_count) {
    if (!out_list || !out_count) {
        return -1;
    }

    *out_list = NULL;
    *out_count = 0;

#if defined(__APPLE__)
    const char *cmd = "ps -axo pid=,pcpu=,stat=,comm=";
#else
    const char *cmd = "ps -eo pid=,pcpu=,stat=,comm=";
#endif

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        return -1;
    }

    size_t cap = 64;
    size_t count = 0;
    ProcessInfo *list = calloc(cap, sizeof(ProcessInfo));
    if (!list) {
        pclose(fp);
        return -1;
    }

    char *line = NULL;
    size_t line_cap = 0;
    ssize_t nread;

    while ((nread = getline(&line, &line_cap, fp)) != -1) {
        (void)nread;
        trim_newline(line);

        if (line[0] == '\0') {
            continue;
        }

        ProcessInfo p;
        memset(&p, 0, sizeof(p));
        set_default_status(&p);
        set_default_label(&p);
        snprintf(p.name, sizeof(p.name), "%s", "unknown");

        int pid = 0;
        double cpu = 0.0;
        char statbuf[PROC_STATUS_LEN] = {0};
        char commbuf[PROC_NAME_LEN] = {0};

        /*
         * Parse the ps line.
         * We read the first three whitespace-delimited fields, then treat the rest
         * of the line as the command name.
         */
        char *saveptr = NULL;
        char *tok1 = strtok_r(line, " \t", &saveptr);
        char *tok2 = strtok_r(NULL, " \t", &saveptr);
        char *tok3 = strtok_r(NULL, " \t", &saveptr);
        char *rest = saveptr;

        if (!tok1 || !tok2 || !tok3) {
            continue;
        }

        pid = atoi(tok1);
        cpu = strtod(tok2, NULL);
        snprintf(statbuf, sizeof(statbuf), "%s", tok3);

        if (rest) {
            while (*rest == ' ' || *rest == '\t') {
                rest++;
            }
            if (*rest) {
                snprintf(commbuf, sizeof(commbuf), "%s", rest);
            }
        }

        p.pid = (pid_t)pid;
        p.cpu_percent = cpu;
        snprintf(p.status, sizeof(p.status), "%s", statbuf);
        if (commbuf[0] != '\0') {
            set_name_from_comm(&p, commbuf);
        }

        if (count == cap) {
            cap *= 2;
            ProcessInfo *tmp = realloc(list, cap * sizeof(ProcessInfo));
            if (!tmp) {
                free(line);
                pclose(fp);
                free(list);
                return -1;
            }
            list = tmp;
        }

        list[count++] = p;
    }

    free(line);
    int rc = pclose(fp);
    (void)rc;

    qsort(list, count, sizeof(ProcessInfo), compare_cpu_desc);

    *out_list = list;
    *out_count = (int)count;
    return 0;
}

void free_processes(ProcessInfo *list) {
    free(list);
}
