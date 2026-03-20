#define _POSIX_C_SOURCE 200809L

#include "process.h"
#include "utils.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static struct termios g_orig_termios;
static int g_terminal_raw = 0;
static volatile sig_atomic_t g_running = 1;

static double parse_cpu_threshold(int argc, char **argv) {
    double threshold = 75.0;
    for (int i = 1; i < argc; ++i) {
        if ((strcmp(argv[i], "-t") == 0 || strcmp(argv[i], "--threshold") == 0) && i + 1 < argc) {
            threshold = atof(argv[++i]);
        }
    }
    if (threshold < 1.0) threshold = 1.0;
    if (threshold > 100.0) threshold = 100.0;
    return threshold;
}

static int parse_refresh_interval(int argc, char **argv) {
    int interval = 1;
    for (int i = 1; i < argc; ++i) {
        if ((strcmp(argv[i], "-i") == 0 || strcmp(argv[i], "--interval") == 0) && i + 1 < argc) {
            interval = atoi(argv[++i]);
        }
    }
    if (interval < 1) interval = 1;
    if (interval > 10) interval = 10;
    return interval;
}

static int should_quiet_mode(int argc, char **argv) {
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--quiet") == 0) {
            return 1;
        }
    }
    return 0;
}

static void usage(const char *prog) {
    fprintf(stderr, "Usage: %s [--threshold N] [--interval N] [--quiet]\n", prog);
}

static void disable_raw_mode(void) {
    if (g_terminal_raw) {
        tcsetattr(STDIN_FILENO, TCSANOW, &g_orig_termios);
        g_terminal_raw = 0;
    }
}

static void enable_raw_mode(void) {
    if (tcgetattr(STDIN_FILENO, &g_orig_termios) == -1) {
        return;
    }

    struct termios raw = g_orig_termios;
    raw.c_lflag &= (tcflag_t) ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0) {
        g_terminal_raw = 1;
        atexit(disable_raw_mode);
    }
}

static void handle_signal(int signo) {
    (void)signo;
    g_running = 0;
}

static void install_signal_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

static void sort_by_cpu_desc(ProcessInfo *list, int count) {
    if (!list || count <= 1) {
        return;
    }

    for (int i = 0; i < count - 1; ++i) {
        for (int j = i + 1; j < count; ++j) {
            int swap = 0;

            if (list[j].cpu_percent > list[i].cpu_percent) {
                swap = 1;
            } else if (list[j].cpu_percent == list[i].cpu_percent &&
                       list[j].pid < list[i].pid) {
                swap = 1;
            }

            if (swap) {
                ProcessInfo tmp = list[i];
                list[i] = list[j];
                list[j] = tmp;
            }
        }
    }
}

static int poll_key(int timeout_ms, char *out_key) {
    if (!out_key) {
        return -1;
    }

    fd_set readfds;
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);

    struct timeval tv;
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;

    int rc = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &tv);
    if (rc <= 0) {
        return 0;
    }

    char ch;
    ssize_t n = read(STDIN_FILENO, &ch, 1);
    if (n == 1) {
        *out_key = ch;
        return 1;
    }

    return 0;
}

static void print_controls_line(int paused, int auto_renice, double threshold, int interval) {
    printf("Mode: %s | auto-renice: %s | threshold: %.1f%% | interval: %ds\n",
           paused ? "PAUSED" : "LIVE",
           auto_renice ? "ON" : "OFF",
           threshold,
           interval);

    printf("Controls: q quit | p pause/resume | r toggle renice | + / - threshold\n\n");
}

int main(int argc, char **argv) {
    if (argc > 1 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        usage(argv[0]);
        return 0;
    }

    double threshold = parse_cpu_threshold(argc, argv);
    int interval = parse_refresh_interval(argc, argv);
    int quiet = should_quiet_mode(argc, argv);

    int paused = 0;
    int auto_renice = 1;

    install_signal_handlers();
    enable_raw_mode();

    ProcessInfo *list = NULL;
    int count = 0;

    while (g_running) {
        if (!paused) {
            if (list) {
                free_processes(list);
                list = NULL;
                count = 0;
            }

            if (scan_processes(&list, &count) != 0) {
                fprintf(stderr, "Failed to scan processes: %s\n", strerror(errno));
                break;
            }

            sort_by_cpu_desc(list, count);
        }

        clear_screen();
        printf("Real-time Process Dashboard\n\n");
        print_controls_line(paused, auto_renice, threshold, interval);
        print_dashboard_header();

        int hot_count = 0;
        int adjusted_count = 0;

        for (int i = 0; i < count; ++i) {
            ProcessInfo *p = &list[i];

            errno = 0;
            int nice_now = getpriority(PRIO_PROCESS, (id_t)p->pid);
            if (nice_now != -1 || errno == 0) {
                p->nice_value = nice_now;
            } else {
                p->nice_value = 0;
            }

            snprintf(p->label, sizeof(p->label), "%s", label_process(p));

            int hot = (p->cpu_percent >= threshold);
            if (hot) {
                hot_count++;
                if (auto_renice && maybe_lower_priority(p, threshold)) {
                    adjusted_count++;
                    errno = 0;
                    int new_nice = getpriority(PRIO_PROCESS, (id_t)p->pid);
                    if (new_nice != -1 || errno == 0) {
                        p->nice_value = new_nice;
                    }
                }
            }

            if (!quiet && (p->cpu_percent >= 0.1 || hot)) {
                print_process_row(p, hot);
            }
        }

        printf("\nProcesses scanned: %d | hot: %d | priority adjusted: %d\n",
               count, hot_count, adjusted_count);
        fflush(stdout);

        int elapsed_ms = 0;
        while (elapsed_ms < interval * 1000 && g_running) {
            char key = 0;
            int got_key = poll_key(100, &key);
            elapsed_ms += 100;

            if (!got_key) {
                continue;
            }

            if (key == 'q' || key == 'Q') {
                g_running = 0;
                break;
            } else if (key == 'p' || key == 'P') {
                paused = !paused;
                break;
            } else if (key == 'r' || key == 'R') {
                auto_renice = !auto_renice;
                break;
            } else if (key == '+') {
                threshold += 5.0;
                if (threshold > 100.0) {
                    threshold = 100.0;
                }
                break;
            } else if (key == '-') {
                threshold -= 5.0;
                if (threshold < 1.0) {
                    threshold = 1.0;
                }
                break;
            }
        }
    }

    if (list) {
        free_processes(list);
    }

    disable_raw_mode();
    clear_screen();

    return 0;
}
