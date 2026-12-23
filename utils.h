#ifndef UTILS_H
#define UTILS_H

#include <time.h>

#ifdef _WIN32
#define PYTHON "python"
#define PYTHON_CHECK PYTHON " --version > NUL 2>&1"
#else
#define PYTHON "python3"
#define PYTHON_CHECK PYTHON " --version > /dev/null 2>&1"
#endif

typedef struct {
    const char *from;
    const char *to;
    double factor;
} Conversion;

void setup_console(void);
void clear_screen(void);
void print_header(const char *title);
void print_separator(void);
void go_back(void);
void log_simulation(const char *suite, const char *sim_name, const char *params);
int run_python(const char *script, const char *arg1, const char *arg2);
int calendar_days_between(time_t from, time_t to);
void repair_record(char *line, int separators);
void run_converter(const Conversion *list, int count);

#endif
