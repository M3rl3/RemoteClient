#pragma once
#include "RemoteClient.h"

#define PRINTW(...) PrintW(__VA_ARGS__)

// Helper function declarations
bool ParseArgs(int argc, char** argv, SESSION_PARAMS* out);
bool PromptPassword(SESSION_PARAMS* session_info);
void PrintHelpMessage();
bool GetCmdLineArgsA(int* outArgc, char*** outArgv);
void FreeCmdLineArgsA(int argc, char** argv);
bool GetSessionInfoFromArgs(RemoteClient* client, SESSION_PARAMS* out_info);
bool ToUnicodeString(const char* src, wchar_t* dest, size_t destSize);
bool ToAnsiString(const wchar_t* src, char* dest, size_t destSize);
void PrintW(const wchar_t* fmt, ...);
double CalculateMaxFps(double interval_ms);
bool EndsWithOutputLog(const char* path);
bool SplitDomainAndUser(const wchar_t* input, wchar_t* outDomain, size_t domainLen, wchar_t* outUser, size_t userLen);
void GetMonitorResolution(HWND hWnd, int& width, int& height);
void GetDesktopResolution(int& horizontal, int& vertical);
