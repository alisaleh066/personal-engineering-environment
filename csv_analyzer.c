#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "csv_analyzer.h"
#include "utils.h"
#include "input.h"
#include "colors.h"

static double data[MAX_ROWS];
static int row_number[MAX_ROWS];
static int row_count = 0;


static int compare_doubles(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static char *next_field(char **cursor) {
    char *field = *cursor;
    if (!field) return NULL;
    char *comma = strchr(field, ',');
    if (comma) *comma = '\0';
    *cursor = comma ? comma + 1 : NULL;
    return field;
}

static int parse_cell(const char *cell, double *out) {
    char *end;
    double v = strtod(cell, &end);
    if (end == cell || !isfinite(v)) return 0;
    while (*end == ' ' || *end == '\t') end++;
    if (*end != '\0') return 0;
    *out = v;
    return 1;
}

static void fail(FILE *f, const char *msg) {
    if (f) fclose(f);
    PRINT_ERROR(msg);
    printf("\nPress Enter to continue...");
    wait_enter();
}

static void analyze_column(void) {
    if (row_count == 0) {
        PRINT_ERROR("No data loaded");
        return;
    }
    
    double sum = 0, min = data[0], max = data[0];
    for (int i = 0; i < row_count; i++) {
        sum += data[i];
        if (data[i] < min) min = data[i];
        if (data[i] > max) max = data[i];
    }
    double mean = sum / row_count;
    
    double var_sum = 0;
    for (int i = 0; i < row_count; i++) {
        var_sum += (data[i] - mean) * (data[i] - mean);
    }
    double std_dev = sqrt(var_sum / row_count);
    
    double sorted[MAX_ROWS];
    for (int i = 0; i < row_count; i++) sorted[i] = data[i];
    qsort(sorted, (size_t)row_count, sizeof(sorted[0]), compare_doubles);
    double median = row_count % 2 == 0 ? 
        (sorted[row_count/2 - 1] + sorted[row_count/2]) / 2 : sorted[row_count/2];
    
    printf("\nStatistics:\n\n");
    printf("Count:      %d\n", row_count);
    printf("Sum:        %.4f\n", sum);
    printf("Mean:       %.4f\n", mean);
    printf("Median:     %.4f\n", median);
    printf("Std Dev:    %.4f\n", std_dev);
    printf("Min:        %.4f\n", min);
    printf("Max:        %.4f\n", max);
    printf("Range:      %.4f\n", max - min);
    
    printf("\nOutliers (>2 std dev):\n");
    int outliers = 0;
    for (int i = 0; i < row_count; i++) {
        if (fabs(data[i] - mean) > 2 * std_dev) {
            printf("Row %d: %.4f\n", row_number[i], data[i]);
            outliers++;
        }
    }
    if (outliers == 0) printf("None\n");
}

void csv_analyzer(void) {
    print_header("CSV Analyzer");
    
    char filename[50];
    get_text("Filename: ", filename, sizeof(filename));
    
    FILE *f = fopen(filename, "r");
    if (!f) {
        fail(NULL, "File not found");
        return;
    }
    
    static char header[MAX_LINE], line[MAX_LINE];
    if (!fgets(header, sizeof(header), f)) {
        fail(f, "File is empty");
        return;
    }
    header[strcspn(header, "\r\n")] = '\0';
    if (header[0] == '\0') {
        fail(f, "No column names on the first line");
        return;
    }
    
    char *cols[MAX_COLS];
    int num_cols = 0;
    char *cursor = header, *field;
    while (num_cols < MAX_COLS && (field = next_field(&cursor))) cols[num_cols++] = field;
    
    printf("\nColumns:\n");
    for (int i = 0; i < num_cols; i++) {
        printf("  %d. %s\n", i + 1, cols[i]);
    }
    
    int col = get_int("\nAnalyze which? ", 1, num_cols) - 1;
    
    row_count = 0;
    int skipped = 0;
    for (int row = 1; row_count < MAX_ROWS && fgets(line, sizeof(line), f); row++) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;
        cursor = line;
        field = next_field(&cursor);
        for (int i = 0; i < col && field; i++) field = next_field(&cursor);
        if (field && parse_cell(field, &data[row_count])) row_number[row_count++] = row;
        else skipped++;
    }
    fclose(f);
    
    printf("\nLoaded %d rows\n", row_count);
    if (skipped > 0) printf("Skipped %d rows with a blank or non-numeric value\n", skipped);
    if (row_count == 0) {
        fail(NULL, "No numbers in that column");
        return;
    }
    analyze_column();
    
    if (get_yn("\nExport stats? (y/n): ") == 'y') {
        char outfile[60];
        strcpy(outfile, filename);
        char *dot = strrchr(outfile, '.');
        if (dot) *dot = '\0';
        strcat(outfile, "_stats.txt");
        
        FILE *out = fopen(outfile, "w");
        if (out) {
            fprintf(out, "Analysis of %s\n", filename);
            fprintf(out, "Count: %d\n", row_count);
            double sum = 0;
            for (int i = 0; i < row_count; i++) sum += data[i];
            fprintf(out, "Mean: %.4f\n", sum / row_count);
            fclose(out);
            printf("Saved to %s\n", outfile);
        }
    }
    
    printf("\nPress Enter to continue...");
    wait_enter();
}
