#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include "input.h"

#define LINE_SIZE 128

void read_line(char *buf, size_t size) {
    fflush(stdout);
    if (fgets(buf, (int)size, stdin) == NULL) {
        printf("\n");
        exit(0);
    }
    size_t len = strcspn(buf, "\n");
    if (buf[len] == '\n') {
        buf[len] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
    }
    len = strlen(buf);
    while (len > 0 && isspace((unsigned char)buf[len - 1])) buf[--len] = '\0';
}

static int only_spaces(const char *s) {
    while (isspace((unsigned char)*s)) s++;
    return *s == '\0';
}

static int parse_double(const char *s, double *out) {
    char *end;
    double v = strtod(s, &end);
    if (end == s || !only_spaces(end) || !isfinite(v)) return 0;
    *out = v;
    return 1;
}

int read_choice(int mn, int mx, int *out) {
    char line[LINE_SIZE];
    char *end;
    read_line(line, sizeof(line));
    errno = 0;
    long v = strtol(line, &end, 10);
    if (end == line || !only_spaces(end) || errno == ERANGE || v < mn || v > mx) return 0;
    *out = (int)v;
    return 1;
}

double get_double(const char *p, int pos) {
    char line[LINE_SIZE];
    double v;
    printf("%s", p);
    while (1) {
        read_line(line, sizeof(line));
        if (parse_double(line, &v) && (!pos || v > 0)) return v;
        printf(pos ? "Invalid - positive number: " : "Invalid - enter a number: ");
    }
}

double get_double_range(const char *p, double mn, double mx) {
    char line[LINE_SIZE];
    double v;
    printf("%s", p);
    while (1) {
        read_line(line, sizeof(line));
        if (parse_double(line, &v) && v >= mn && v <= mx) return v;
        printf("Invalid - enter %g to %g: ", mn, mx);
    }
}

double get_double_default(const char *p, double mn, double mx, double def) {
    char line[LINE_SIZE];
    double v;
    printf("%s[Enter = %g]: ", p, def);
    while (1) {
        read_line(line, sizeof(line));
        if (only_spaces(line)) return def;
        if (parse_double(line, &v) && v >= mn && v <= mx) return v;
        printf("Invalid - enter %g to %g: ", mn, mx);
    }
}

int get_int(const char *p, int mn, int mx) {
    int v;
    printf("%s", p);
    while (!read_choice(mn, mx, &v)) printf("Invalid - choose %d-%d: ", mn, mx);
    return v;
}

char get_yn(const char *p) {
    char line[LINE_SIZE];
    while (1) {
        printf("%s", p);
        read_line(line, sizeof(line));
        const char *s = line;
        while (isspace((unsigned char)*s)) s++;
        char c = (char)tolower((unsigned char)*s);
        if (c == 'y' || c == 'n') return c;
        printf("Invalid - type y or n\n");
    }
}

void get_text(const char *p, char *buf, size_t size) {
    while (1) {
        printf("%s", p);
        read_line(buf, size);
        size_t lead = strspn(buf, " \t");
        memmove(buf, buf + lead, strlen(buf + lead) + 1);
        if (buf[0] == '\0') printf("Invalid - cannot be empty\n");
        else if (strchr(buf, '|')) printf("Invalid - cannot contain |\n");
        else return;
    }
}

void wait_enter(void) {
    char line[LINE_SIZE];
    read_line(line, sizeof(line));
}
