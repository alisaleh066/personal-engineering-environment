#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "control.h"
#include "utils.h"
#include "input.h"
#include "colors.h"
#include "second_order.h"

#define PI 3.14159265359

static SystemParams sys = {0};
static PIDConfig pid = {0};


static void calc_response(double zeta, double wn, SystemParams *s) {
    s->zeta = zeta;
    s->omega_n = wn;
    
    if (zeta < 1.0) {
        double wd = wn * sqrt(1 - zeta * zeta);
        s->peak_time = PI / wd;
        s->overshoot = 100 * exp(-PI * zeta / sqrt(1 - zeta * zeta));
    } else {
        s->peak_time = 0;
        s->overshoot = 0;
    }
    
    s->rise_time = (1.8) / wn;
    s->settle_time = second_order_settling(zeta, wn);
}

static void display_response(SystemParams *s) {
    printf("\nSystem Response:\n\n");
    printf("Damping Ratio (zeta):    %.3f\n", s->zeta);
    printf("Natural Frequency (wn):  %.3f rad/s\n", s->omega_n);
    printf("Rise Time:               %.3f s\n", s->rise_time);
    printf("Peak Time:               %.3f s\n", s->peak_time);
    printf("Settling Time (2%%):      %.3f s\n", s->settle_time);
    printf("Overshoot:               %.1f%%\n\n", s->overshoot);
    
    if (s->zeta < 1.0) printf("Underdamped\n");
    else if (s->zeta == 1.0) printf("Critically damped\n");
    else printf("Overdamped\n");
}

static double zeta_from_overshoot(double percent) {
    double l = log(percent / 100);
    return sqrt(l * l / (PI * PI + l * l));
}

static int export_step_csv(const SystemParams *s) {
    FILE *f = fopen("step_response.csv", "w");
    if (!f) return 0;
    
    fprintf(f, "Time,Response\n");
    double dt = second_order_window(s->zeta, s->omega_n) / (MAX_POINTS - 1);
    for (int i = 0; i < MAX_POINTS; i++) {
        double t = i * dt;
        fprintf(f, "%.8g,%.6f\n", t, second_order_step(s->zeta, s->omega_n, t));
    }
    fclose(f);
    return 1;
}

void second_order_designer(void) {
    print_header("Second-Order System Designer");
    
    printf("Standard form: G(s) = wn^2 / (s^2 + 2*zeta*wn*s + wn^2)\n\n");
    printf("1. Enter zeta and wn directly\n");
    printf("2. Design from specs (settling time & overshoot)\n");
    printf("3. Back\nChoice: ");
    
    int c = get_int("", 1, 3);
    if (c == 3) return;
    
    if (c == 1) {
        double z = get_double_range("Damping ratio (zeta, 0.01-10): ", 0.01, 10);
        double w = get_double("Natural frequency (wn, rad/s): ", 1);
        calc_response(z, w, &sys);
        
    } else {
        double ts = get_double("Desired settling time (s): ", 1);
        double mp = get_double_range("Desired overshoot (%): ", 0.01, 99);
        
        double z = zeta_from_overshoot(mp);
        double w = 4.0 / (z * ts);
        
        printf("\nCalculated parameters:\n");
        printf("zeta = %.3f, wn = %.3f rad/s\n", z, w);
        calc_response(z, w, &sys);
    }
    
    display_response(&sys);
    
    if (get_yn("Export step response? (y/n): ") == 'y') {
        if (!export_step_csv(&sys)) {
            PRINT_ERROR("Could not write step_response.csv");
        } else {
            printf("Saved to step_response.csv\n");
            if (get_yn("Generate plot? (y/n): ") == 'y' &&
                run_python("plot_step.py", "step_response.csv", NULL) != 0) {
                PRINT_ERROR("Failed to generate plot");
            }
        }
    }
    
    printf("\n[F] View Control Formulas  [Enter] Back\n");
    char input[10];
    read_line(input, sizeof(input));
    if (input[0] == 'F' || input[0] == 'f') {
        extern void formula_library_filtered(const char *cat);
        formula_library_filtered("Control");
    }
}

void step_response_calc(void) {
    print_header("Step Response Calculator");
    
    printf("Enter two known values:\n\n");
    printf("1. From overshoot & peak time\n");
    printf("2. From settling time & overshoot\n");
    printf("3. From rise time & overshoot\n");
    printf("4. Back\nChoice: ");
    
    int c = get_int("", 1, 4);
    if (c == 4) return;
    
    double z, w;
    
    if (c == 1) {
        double mp = get_double_range("Overshoot (%): ", 0.01, 99);
        double tp = get_double("Peak time (s): ", 1);
        
        z = zeta_from_overshoot(mp);
        double wd = PI / tp;
        w = wd / sqrt(1 - z * z);
        
    } else if (c == 2) {
        double ts = get_double("Settling time (s): ", 1);
        double mp = get_double_range("Overshoot (%): ", 0.01, 99);
        
        z = zeta_from_overshoot(mp);
        w = 4.0 / (z * ts);
        
    } else {
        double tr = get_double("Rise time (s): ", 1);
        double mp = get_double_range("Overshoot (%): ", 0.01, 99);
        
        z = zeta_from_overshoot(mp);
        w = 1.8 / tr;
    }
    
    printf("\nCalculated system parameters:\n");
    printf("zeta = %.3f\n", z);
    printf("wn = %.3f rad/s\n", w);
    
    calc_response(z, w, &sys);
    display_response(&sys);
    
    printf("\nPress Enter to continue...");
    wait_enter();
}

void pid_tuner(void) {
    print_header("PID Tuner (Ziegler-Nichols)");
    
    printf("Ultimate Gain Method:\n");
    printf("1. Set Ki=0, Kd=0\n");
    printf("2. Increase Kp until sustained oscillation\n");
    printf("3. Record Ku and Tu\n\n");
    
    double Ku = get_double("Ultimate Gain (Ku): ", 1);
    double Tu = get_double("Ultimate Period (Tu, seconds): ", 1);
    
    printf("\nZiegler-Nichols Tuning:\n\n");
    
    printf("P Controller:\n");
    printf("  Kp = %.3f\n\n", 0.5 * Ku);
    
    printf("PI Controller:\n");
    printf("  Kp = %.3f\n", 0.45 * Ku);
    printf("  Ki = %.3f\n\n", 0.54 * Ku / Tu);
    
    printf("PID Controller:\n");
    pid.Kp = 0.6 * Ku;
    pid.Ki = 1.2 * Ku / Tu;
    pid.Kd = 0.075 * Ku * Tu;
    printf("  Kp = %.3f\n", pid.Kp);
    printf("  Ki = %.3f\n", pid.Ki);
    printf("  Kd = %.3f\n", pid.Kd);
    
    if (get_yn("\nSave PID config? (y/n): ") == 'y') {
        get_text("Config name: ", pid.name, sizeof(pid.name));
        
        FILE *f = fopen("pid_configs.txt", "a");
        if (f) {
            fprintf(f, "%s: Kp=%.3f Ki=%.3f Kd=%.3f (Ku=%.3f Tu=%.3f)\n", 
                    pid.name, pid.Kp, pid.Ki, pid.Kd, Ku, Tu);
            fclose(f);
            printf("Saved to pid_configs.txt\n");
        }
    }
    printf("\nPress Enter to continue...");
    wait_enter();
}

void control_suite(void) {
    int c;
    while (1) {
        print_header("Control Systems Suite");
        printf("1. Second-Order System Designer\n");
        printf("2. Step Response Calculator\n");
        printf("3. PID Tuner\n");
        printf("0. Back\n\nChoice: ");
        
        if (!read_choice(0, 3, &c)) {
            printf("\nInvalid input, try 0-3\n");
            printf("Press Enter to continue...");
            wait_enter();
            continue;
        }
        
        if (c == 1) second_order_designer();
        else if (c == 2) step_response_calc();
        else if (c == 3) pid_tuner();
        else return;
    }
}
