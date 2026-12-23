#include <stdio.h>
#include <stdlib.h> 
#include <math.h>
#include <string.h>
#include "types.h"
#include "utils.h"
#include "input.h"
#include "colors.h"
#include "file_import.h"
#include "second_order.h"

#define PI 3.14159265359

DataSeries global_series[3];
int global_count = 0;

typedef struct { char name[30]; double E_GPa; } Material;
Material presets[5] = {{"Steel", 200.0}, {"Aluminum", 70.0}, {"Concrete", 30.0}, {"Wood", 11.0}, {"Titanium", 110.0}};

void plot_ascii(DataSeries *d) {
    double max = d->data[0], min = d->data[0];
    for (int i = 1; i < d->length; i++) { if (d->data[i] > max) max = d->data[i]; if (d->data[i] < min) min = d->data[i]; }
    printf("\n%s\n", d->label);
    for (int row = 15; row >= 0; row--) {
        double level = min + (max - min) * row / 15;
        printf("%7.2f |", level);
        for (int i = 0; i < 50; i++) {
            int idx = i * d->length / 50;
            printf(fabs(d->data[idx] - level) < (max - min) / 15 ? "*" : " ");
        }
        printf("\n");
    }
    printf("        +"); for (int i = 0; i < 50; i++) printf("-"); printf("\n");
    printf("         0 to %g  %s\n", d->step * (d->length - 1), d->x_label);
}

void export_series(DataSeries *d, const char *script) {
    if (get_yn("Save to file? (y/n): ") != 'y') return;
    char name[46];
    char fname[50];
    get_text("Filename: ", name, sizeof(name));
    snprintf(fname, sizeof(fname), "%s.csv", name);
    
    FILE *f = fopen(fname, "w");
    if (!f) { printf("Error opening file\n"); return; }
    fprintf(f, "%s,%s\n", d->x_label, d->label);
    for (int i = 0; i < d->length; i++) fprintf(f, "%.8g,%.6f\n", i * d->step, d->data[i]);
    fclose(f);
    printf("Saved to %s\n", fname);
    
    if (get_yn("Generate graph? (y/n): ") == 'y') {
        if (run_python(script, fname, NULL) == 0) printf("Graph generated\n");
        else printf("Failed to generate graph\n");
    }
}

void save_to_file(DataSeries *d) {
    export_series(d, "plot_mechanical.py");
}

void save_to_lab(DataSeries *d, char *msg) {
    if (get_yn("\nSend to Analytics Lab? (y/n): ") == 'y') {
        if (global_count < 3) { global_series[global_count++] = *d; printf("%s (slot %d/3)\n", msg, global_count); }
        else printf("Lab full - clear first\n");
    }
}

void compare_lab(void) {
    print_header("Cross-Domain Analytics Lab");
    if (global_count == 0) { printf("No data stored\n"); go_back(); return; }
    printf("Stored series: %d/3\n\n", global_count);
    for (int i = 0; i < global_count; i++) printf("%d. %s (max: %.4f)\n", i+1, global_series[i].label, global_series[i].data[global_series[i].length-1]);
    printf("\n1. Plot  2. Export  3. Clear  4. Back\nSelect: ");
    int c = get_int("", 1, 4);
    if (c == 1) { int s = get_int("Plot which? ", 1, global_count); plot_ascii(&global_series[s-1]); go_back(); }
    else if (c == 2) { int s = get_int("Export which? ", 1, global_count); save_to_file(&global_series[s-1]); go_back(); }
    else if (c == 3) { global_count = 0; printf("Lab cleared\n"); go_back(); }
}

static void unit_converter(void) {
    static const Conversion list[] = {
        {"mm", "inches", 1 / 25.4},
        {"inches", "mm", 25.4},
        {"GPa", "PSI", 145037.738},
        {"PSI", "GPa", 1 / 145037.738},
        {"kN", "lbf", 224.808943},
        {"lbf", "kN", 1 / 224.808943}
    };
    run_converter(list, sizeof(list) / sizeof(list[0]));
}

static void quick_calc(void) {
    print_header("Quick Reference");
    printf("1. Stress σ = F/A\n2. Strain ε = ΔL/L\n3. Moment of Inertia (rectangle)\n4. Back\nSelect: ");
    int c = get_int("", 1, 4);
    if (c == 1) { double F = get_double("Force F (N): ", 0), A = get_double("Area A (m²): ", 1); printf("Stress = %.2f MPa\n", F / A / 1e6); }
    else if (c == 2) { double dL = get_double("ΔL (mm): ", 0), L = get_double("L (mm): ", 1); printf("Strain = %.6f\n", dL / L); }
    else if (c == 3) { double b = get_double("Width b (mm): ", 1), h = get_double("Height h (mm): ", 1); printf("I = %.2e mm⁴\n", b * h * h * h / 12); }
    if (c != 4) go_back();
}

static void cantilever_beam_deflection(void) {
    print_header("Cantilever Beam Deflection");
    
    printf("1. Manual input\n2. Import from file (beam_input.txt)\nSelect: ");
    int input_mode = get_int("", 1, 2);
    
    double L, E, I, load;
    int t, mp;
    
    if (input_mode == 2) {
        if (load_beam_params(&L, &E, &I, &t, &load)) {
            printf("Parameters loaded from file\n");
            printf("L=%.4gm, E=%.4gGPa, I=%.4gm⁴, Type=%d, Load=%.4g %s\n", L, E, I, t, load, t == 1 ? "kN" : "kN/m");
            E *= 1e9;
            load *= 1000;
        } else {
            printf("Could not load file, using manual input\n");
            input_mode = 1;
        }
    }
    
    if (input_mode == 1) {
        L = get_double("L (m): ", 1);
        printf("\nMaterial presets:\n");
        for (int i = 0; i < 5; i++) printf("%d. %s (%.0f GPa)\n", i+1, presets[i].name, presets[i].E_GPa);
        printf("6. Custom\nSelect: "); 
        mp = get_int("", 1, 6);
        E = (mp == 6 ? get_double("E (GPa): ", 1) : presets[mp-1].E_GPa) * 1e9;
        I = get_double("I (m⁴): ", 1);
        t = get_int("\n1. Point load  2. Uniform load\nChoose: ", 1, 2);
        load = (t == 1 ? get_double("P (kN): ", 1) : get_double("w (kN/m): ", 1)) * 1000;
    }
    
    DataSeries d; strcpy(d.label, "Deflection (mm)"); d.length = 100;
    strcpy(d.x_label, "Position (m)"); d.step = L / 99;
    
    if (t == 1) {
        printf("\nδ(x) = Px²(3L-x)/(6EI)\n");
        for (int i = 0; i < 100; i++) { 
            double x = L * i / 99.0; 
            d.data[i] = load * x * x * (3*L - x) / (6 * E * I) * 1000; 
        }
    } else {
        printf("\nδ(x) = wx²(6L²-4Lx+x²)/(24EI)\n");
        for (int i = 0; i < 100; i++) { 
            double x = L * i / 99.0; 
            d.data[i] = load * x * x * (6*L*L - 4*L*x + x*x) / (24 * E * I) * 1000; 
        }
    }
    
    printf("\nMax deflection = %.4f mm\n", d.data[99]);
    if (d.data[99] > 10) {
        printf("Large deflection - increase I or E\n");
    }
    
    char log_msg[200];
    snprintf(log_msg, sizeof(log_msg), "L=%.4gm, E=%.4gGPa, Max=%.4gmm", L, E/1e9, d.data[99]);
    log_simulation("Mechanical", "Beam Deflection", log_msg);
    
    plot_ascii(&d); 
    save_to_file(&d); 
    save_to_lab(&d, "Beam data saved"); 
    go_back();
}

void spring_mass_damper(DataSeries *s, double zeta, double wn) {
    s->length = 1000;
    s->step = second_order_window(zeta, wn) / (s->length - 1);
    strcpy(s->x_label, "Time (s)");
    for (int i = 0; i < s->length; i++) s->data[i] = second_order_release(zeta, wn, i * s->step);
}

static void spring_mass_damper_sim(void) {
    print_header("Spring-Mass-Damper");
    double m = get_double("Mass m (kg): ", 1), k = get_double("Spring k (N/m): ", 1), c = get_double_range("Damping c (Ns/m): ", 0, 1e12);
    double wn = sqrt(k/m), zeta = c/(2*sqrt(m*k));
    printf("\nωₙ = %.3f rad/s | ζ = %.3f → %s\n", wn, zeta, zeta < 0.95 ? "underdamped" : zeta < 1.05 ? "critical" : "overdamped");
    if (zeta < 0.7) printf("Underdamped (oscillatory)\n");
    DataSeries s; strcpy(s.label, "Displacement x(t)"); spring_mass_damper(&s, zeta, wn);
    plot_ascii(&s); save_to_file(&s); save_to_lab(&s, "Spring data saved"); go_back();
}

static void simple_pendulum_sim(void) {
    print_header("Simple Pendulum");
    double L = get_double("Length L (m): ", 1);
    double th0 = get_double_range("Initial angle θ₀ (degrees): ", -180, 180);
    double b = get_double_range("Damping b (1/s, 0=none): ", 0, 1e6);
    double th = th0 * PI / 180, g = 9.81, w0 = sqrt(g/L), zeta = b / (2*w0);
    int linear = fabs(th0) <= 15;
    printf("\nPeriod ≈ %.3f s\n", 2*PI/w0);
    
    DataSeries s;
    strcpy(s.label, "Angle θ(t) (rad)");
    strcpy(s.x_label, "Time (s)");
    s.length = 1000;
    s.step = second_order_window(zeta, w0) / (s.length - 1);
    
    if (linear) {
        for (int i = 0; i < s.length; i++) s.data[i] = th * second_order_release(zeta, w0, i * s.step);
    } else {
        double thv = th, w = 0, dt = s.step / 20;
        for (int i = 0; i < s.length; i++) {
            s.data[i] = thv;
            for (int k = 0; k < 20; k++) {
                w = (w - (g/L) * sin(thv) * dt) / (1 + b * dt);
                thv += w * dt;
            }
        }
        printf("Nonlinear behavior\n");
    }
    plot_ascii(&s); save_to_file(&s); save_to_lab(&s, "Pendulum data saved"); go_back();
}

void mechanical_suite(void) {
    int c;
    while (1) {
        print_header("Mechanical Calculator");
        printf("1. Beam Deflection\n2. Spring-Mass-Damper\n3. Simple Pendulum\n4. Unit Converter\n5. Quick Calculator\n6. Back\n\nSelect: ");
        if (!read_choice(1, 6, &c)) {
            printf("\n*** Invalid - choose 1-6 ***\n");
            go_back();
            continue;
        }
        if (c == 1) cantilever_beam_deflection();
        else if (c == 2) spring_mass_damper_sim();
        else if (c == 3) simple_pendulum_sim();
        else if (c == 4) unit_converter();
        else if (c == 5) quick_calc();
        else if (c == 6) return;
    }
}

DataSeries* get_global_series(int *count) { *count = global_count; return global_series; }
