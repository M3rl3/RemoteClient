#pragma once
#include <stdio.h>
#include <windows.h>

#define PRINTW(...) PrintW(__VA_ARGS__)
void PrintW(const wchar_t* fmt, ...);
double CalculateMaxFps(double interval_ms);