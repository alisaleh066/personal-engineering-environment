#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#ifdef _WIN32
#include <process.h>
#include <windows.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#endif
#include "utils.h"
#include "input.h"
#include "settings.h"
#include "colors.h"

void color_printf(const char *fmt, ...) {
    char text[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);

    for (const char *s = text; *s; s++) {
        if (*s == '\033' && !app_settings.color_enabled) {
            while (*s && *s != 'm') s++;
            if (*s == '\0') break;
        } else {
            putchar(*s);
        }
    }
}

void setup_console(void) {
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    SetConsoleOutputCP(CP_UTF8);
    if (GetConsoleMode(console, &mode)) {
        SetConsoleMode(console, mode | 0x0004);
    }
#endif
}

void clear_screen(void) {
#ifdef _WIN32
    int result = system("cls");
#else
    int result = system("clear");
#endif
    if (result != 0) printf("\n");
}

void print_header(const char *title) {
    clear_screen();
    color_printf("\n" COLOR_CYAN "==========================================\n");
    printf("  %s\n", title);
    color_printf("==========================================" COLOR_RESET "\n\n");
}

void go_back(void) {
    char input[10];
    printf("\nPress Enter to continue (or 'q' to quit): ");
    read_line(input, sizeof(input));
    
    if (input[0] == 'q' || input[0] == 'Q') {
        print_header("Exit");
        exit(0);
    }
}

void log_simulation(const char *suite, const char *sim_name, const char *params) {
    FILE *log = fopen("simulation_log.txt", "a");
    if (!log) return;
    
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    
    fprintf(log, "[%04d-%02d-%02d %02d:%02d] %s - %s: %s\n",
            t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
            t->tm_hour, t->tm_min, suite, sim_name, params);
    fclose(log);
}

int run_python(const char *script, const char *arg1, const char *arg2) {
    fflush(stdout);
#ifdef _WIN32
    char quoted1[260], quoted2[260];
    snprintf(quoted1, sizeof(quoted1), "\"%s\"", arg1);
    snprintf(quoted2, sizeof(quoted2), "\"%s\"", arg2 ? arg2 : "");
    for (char *s = quoted1 + 1; s[0] && s[1]; s++) if (*s == '"') *s = '\'';
    for (char *s = quoted2 + 1; s[0] && s[1]; s++) if (*s == '"') *s = '\'';
    void (*previous)(int) = signal(SIGINT, SIG_IGN);
    int status = (int)_spawnlp(_P_WAIT, PYTHON, PYTHON, script, quoted1,
                               arg2 ? quoted2 : NULL, NULL);
    signal(SIGINT, previous);
    return status;
#else
    void (*previous)(int) = signal(SIGINT, SIG_IGN);
    pid_t child = fork();
    if (child == 0) {
        signal(SIGINT, SIG_DFL);
        execlp(PYTHON, PYTHON, script, arg1, arg2, (char *)NULL);
        _exit(127);
    }

    int status = -1;
    if (child > 0 && waitpid(child, &status, 0) != child) status = -1;
    signal(SIGINT, previous);

    if (status == -1) return -1;
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return 128 + WTERMSIG(status);
#endif
}

int calendar_days_between(time_t from, time_t to) {
    struct tm a = *localtime(&from);
    struct tm b = *localtime(&to);
    a.tm_hour = b.tm_hour = 12;
    a.tm_min = b.tm_min = 0;
    a.tm_sec = b.tm_sec = 0;
    a.tm_isdst = b.tm_isdst = -1;
    double days = difftime(mktime(&b), mktime(&a)) / 86400.0;
    return (int)(days < 0 ? days - 0.5 : days + 0.5);
}

void repair_record(char *line, int separators) {
    int extra = -separators;
    for (const char *s = line; *s; s++) if (*s == '|') extra++;
    for (char *s = line; *s && extra > 0; s++) {
        if (*s == '|') {
            *s = '/';
            extra--;
        }
    }
}

void run_converter(const Conversion *list, int count) {
    print_header("Unit Converter");
    for (int i = 0; i < count; i++) printf("%d. %s to %s\n", i + 1, list[i].from, list[i].to);
    printf("%d. Back\nSelect: ", count + 1);
    int c = get_int("", 1, count + 1);
    if (c > count) return;

    double v = get_double("Value: ", 0);
    printf("%g %s = %.6g %s\n", v, list[c - 1].from, v * list[c - 1].factor, list[c - 1].to);
    go_back();
}
