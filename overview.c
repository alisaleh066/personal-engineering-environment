#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "overview.h"
#include "utils.h"
#include "input.h"
#include "productivity.h"
#include "finance.h"
#include "settings.h"
#include "colors.h"

static void get_last_simulation(char *desc) {
    strcpy(desc, "None");
    
    FILE *f = fopen("simulation_log.txt", "r");
    if (!f) return;
    
    char line[200];
    char last_line[200] = "";
    
    while (fgets(line, sizeof(line), f)) {
        strcpy(last_line, line);
    }
    fclose(f);
    
    if (strlen(last_line) > 0) {
        char *start = strchr(last_line, ']');
        if (start) {
            start += 2;
            char *end = strchr(start, ':');
            if (end) {
                *end = '\0';
                strcpy(desc, start);
            }
        }
    }
}

static void print_bar(double value, double max, int width) {
    int filled = (int)((value / max) * width);
    if (filled > width) filled = width;
    if (filled < 0) filled = 0;
    
    printf("[");
    for (int i = 0; i < width; i++) {
        if (i < filled) color_printf(COLOR_GREEN "#" COLOR_RESET);
        else printf("-");
    }
    printf("]");
}

void show_overview(void) {
    print_header("Dashboard");
    
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    printf("Today: %04d-%02d-%02d %02d:%02d\n\n", 
           t->tm_year + 1900, t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min);
    
    color_printf(COLOR_CYAN "=== Study ===" COLOR_RESET "\n");
    int sessions, streak;
    double hours;
    get_study_stats(&sessions, &hours, &streak);
    printf("This week:     %.1f hrs ", hours);
    print_bar(hours, app_settings.weekly_study_goal, 15);
    printf("\n");
    printf("Total:         %d sessions\n", sessions);
    printf("Streak:        %d day%s ", streak, streak == 1 ? "" : "s");
    if (streak >= 7) color_printf(COLOR_GREEN "Great" COLOR_RESET);
    else if (streak >= 3) color_printf(COLOR_YELLOW "Good" COLOR_RESET);
    printf("\n\n");
    
    color_printf(COLOR_CYAN "=== Assignments ===" COLOR_RESET "\n");
    char next_name[50];
    int days_left;
    if (get_next_deadline(next_name, sizeof(next_name), &days_left)) {
        printf("Next:          %s\n", next_name);
        printf("Due in:        ");
        if (days_left == 0) color_printf(COLOR_RED "Today" COLOR_RESET);
        else if (days_left == 1) color_printf(COLOR_YELLOW "Tomorrow" COLOR_RESET);
        else if (days_left <= 3) color_printf(COLOR_YELLOW "%d days" COLOR_RESET, days_left);
        else color_printf(COLOR_GREEN "%d days" COLOR_RESET, days_left);
        printf("\n");
    } else {
        printf("No upcoming deadlines\n");
    }
    printf("\n");
    
    color_printf(COLOR_CYAN "=== Forex ===" COLOR_RESET "\n");
    double total_pnl;
    int total_trades, wins;
    get_trade_stats(&total_pnl, &total_trades, &wins);
    if (total_trades > 0) {
        double win_rate = (double)wins / total_trades * 100;
        printf("Trades:        %d\n", total_trades);
        printf("Win rate:      %.1f%%\n", win_rate);
        printf("Total P/L:     ");
        if (total_pnl >= 0) color_printf(COLOR_GREEN "$%.2f" COLOR_RESET, total_pnl);
        else color_printf(COLOR_RED "$%.2f" COLOR_RESET, total_pnl);
        printf("\n");
    } else {
        printf("No closed trades yet\n");
    }
    printf("\n");
    
    color_printf(COLOR_CYAN "=== Last Simulation ===" COLOR_RESET "\n");
    char sim_desc[100];
    get_last_simulation(sim_desc);
    printf("%s\n\n", sim_desc);
    
    color_printf(COLOR_CYAN "=== Quick Actions ===" COLOR_RESET "\n");
    printf("[1] Start Pomodoro  [2] Log Trade  [3] Add Assignment  [0] Back\n\n");
    printf("Action: ");
    
    int c;
    if (!read_choice(0, 3, &c)) {
        printf("\n*** Invalid - choose 0-3 ***\n");
        go_back();
        return;
    }
    
    if (c == 1) {
        pomodoro_timer();
    } else if (c == 2) {
        trade_journal();
    } else if (c == 3) {
        assignment_tracker();
    }
}
