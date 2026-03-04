#include "pch.h"
#include "Helpers.h"

void PrintW(const wchar_t* fmt, ...)
{
	SYSTEMTIME lt = {};
	GetLocalTime(&lt);

	wchar_t buffer[1024];
	int prefixLen = swprintf_s
	(
		buffer, 1024,							// buffer
		L"(%04d-%02d-%02d %02d:%02d:%02d) ",	// date && time format
		lt.wYear, lt.wMonth, lt.wDay,			// append local date
		lt.wHour, lt.wMinute, lt.wSecond		// append local time
	);
	if (prefixLen < 0) return;

	va_list args;
	va_start(args, fmt);
	int len = _vsnwprintf_s
	(
		buffer + prefixLen,		// where to continue writing
		1024 - prefixLen,		// remaining space
		_TRUNCATE,				// safely truncate if too long
		fmt, args				// string to be printed
	);
	va_end(args);

	if (len < 0) return;

	// Console output
	fputws(buffer, stdout);
	fflush(stdout);
}

double CalculateMaxFps(double interval_ms) {

	double interval_seconds = interval_ms / 1000.0;

	if (interval_seconds > 0.0) 
	{
		double fps = 1.0 / interval_seconds;	// Inverse of time interval
		return fps;
	}
	else 
	{
		return 0.0;
	}
}
