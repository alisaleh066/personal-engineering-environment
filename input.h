#ifndef INPUT_H
#define INPUT_H

#include <stddef.h>

void read_line(char *buf, size_t size);
int read_choice(int mn, int mx, int *out);
double get_double(const char *p, int pos);
double get_double_range(const char *p, double mn, double mx);
double get_double_default(const char *p, double mn, double mx, double def);
int get_int(const char *p, int mn, int mx);
char get_yn(const char *p);
void get_text(const char *p, char *buf, size_t size);
void wait_enter(void);

#endif
