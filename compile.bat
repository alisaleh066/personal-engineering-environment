@echo off
echo Compiling...

gcc -Wall -Wextra -o apex.exe main.c overview.c mechanical.c electrical.c finance.c analytics.c utils.c input.c second_order.c file_import.c productivity.c control.c formula.c csv_analyzer.c settings.c -lm

if errorlevel 1 (
    echo Build failed
    exit /b 1
)

echo Build successful
echo Run with: .\apex.exe
