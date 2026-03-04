#include "pch.h"
#include "Helpers.h"

bool ParseArgs(int argc, char** argv, SESSION_PARAMS* out)
{
	if (!out) return false;
	SecureZeroMemory(out, sizeof(SESSION_PARAMS));

	for (int i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], "--help") == 0)
		{
			PrintHelpMessage();
			return false;
		}
		else if (strcmp(argv[i], "-h") == 0 && i + 1 < argc)
		{
			strncpy_s(out->hostaddr, sizeof(out->hostaddr), argv[++i], _TRUNCATE);
		}
		else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc)
		{
			strncpy_s(out->domain, sizeof(out->domain), argv[++i], _TRUNCATE);
		}
		else if (strcmp(argv[i], "-u") == 0 && i + 1 < argc)
		{
			strncpy_s(out->username, sizeof(out->username), argv[++i], _TRUNCATE);
		}
		else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc)
		{
			out->port = (SHORT)atoi(argv[++i]);
		}
		else if (strcmp(argv[i], "--record") == 0)
		{
			out->captureEnabled = TRUE;
		}
		else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
		{
			out->loggingEnabled = TRUE;
			strncpy_s(out->outputLogPath, sizeof(out->outputLogPath), argv[++i], _TRUNCATE);
		}
		else
		{
			wchar_t buf[256] = {};
			StringCchPrintf(
				buf,
				sizeof(buf) / sizeof(buf[0]),
				L"Unknown argument: %s\n",
				argv[i]
			);
			OutputDebugString(buf);
			fprintf(stdout, "Unknown argument: %s\n", argv[i]);
			return false;
		}
	}

	if (out->port == 0)
	{
		out->port = 3389L;
	}

	if (out->hostaddr[0] == '\0' ||
		out->domain[0]   == '\0' ||
		out->username[0] == '\0')
	{
		PrintHelpMessage();
		return false;
	}

	return true;
}

bool PromptPassword(SESSION_PARAMS* session_info)
{
	if (!session_info) return false;

	wchar_t hostBuf[256] = {};
	wchar_t userBuf[256] = {};
	wchar_t domainBuf[256] = {};
	wchar_t passBuf[256] = {};
	BOOL save = FALSE;

	// Convert to unicode
	ToUnicodeString(session_info->hostaddr, hostBuf, _countof(hostBuf));
	ToUnicodeString(session_info->username, userBuf, _countof(userBuf));
	ToUnicodeString(session_info->domain, domainBuf, _countof(domainBuf));

	wchar_t fullHostBuf[64] = {};
	swprintf_s(fullHostBuf, L"%ls:%ld", hostBuf, session_info->port);

	wchar_t fullUserBuf[64] = {};
	swprintf_s(fullUserBuf, L"%ls\\%ls", domainBuf, userBuf);

	CREDUI_INFOW ui = {};
	ui.cbSize = sizeof(ui);
	ui.hwndParent = nullptr;
	ui.pszMessageText = fullHostBuf;
	ui.pszCaptionText = L"Authentication Required";

	// Prompt for credentials
	DWORD result = CredUIPromptForCredentialsW(
		&ui,
		fullHostBuf,
		nullptr,
		0,
		fullUserBuf, _countof(fullUserBuf),
		passBuf, _countof(passBuf),
		&save,
		CREDUI_FLAGS_GENERIC_CREDENTIALS |
		CREDUI_FLAGS_ALWAYS_SHOW_UI |
		CREDUI_FLAGS_DO_NOT_PERSIST
	);
	if (result != NO_ERROR)
	{
		return false;
	}

	// Convert to ANSI && paste directly into the session struct
	wchar_t outDomain[64] = {};
	wchar_t outUser[64] = {};

	if (SplitDomainAndUser(fullUserBuf, 
		outDomain, _countof(outDomain),
		outUser, _countof(outUser)))
	{
		if (outDomain[0] && outDomain != domainBuf)
		{
			ToAnsiString(outDomain, session_info->domain, sizeof(session_info->domain));
		}

		if (outUser[0] && outUser != userBuf)
		{
			ToAnsiString(outUser, session_info->username, sizeof(session_info->username));
		}
	}

	ToAnsiString(passBuf, session_info->password, sizeof(session_info->password));

	// Destroy the password from memory
	SecureZeroMemory(passBuf, sizeof(passBuf));
	SecureZeroMemory(userBuf, sizeof(userBuf));

	return true;
}

void PrintHelpMessage()
{
	fprintf(stdout,
		"Usage: RemoteClient -h <host> -d <domain> -u <user> [options]\n"
		"\n"
		"Required:\n"
		"  -h <host>            RDP host address (IP (IPv4) or hostname)\n"
		"  -d <domain>          Domain name the user falls under\n"
		"  -u <user>            Username for the RDP session\n"
		"\n"
		"Optional:\n"
		"  --port <port>        TCP port (default: 3389)\n"
		"  -o <path>            Log file path (e.g., output.log)\n"
		"\n"
		"Examples:\n"
		"  RemoteClient -h 192.168.1.10 -d . -u admin\n"
		"  RemoteClient -h example.com -d mydomain -u john --port 2222 -o C:\\logs\\cmd.log\n\n"
	);
}

bool GetCmdLineArgsA(int* outArgc, char*** outArgv)
{
	if (!outArgc || !outArgv) return false;

	*outArgc = 0;
	*outArgv = NULL;

	// Parse wide command line
	LPWSTR* argvW = CommandLineToArgvW(GetCommandLineW(), outArgc);
	if (!argvW) return false;

	// Allocate argv array (ANSI)
	char** argvA = (char**)malloc((*outArgc) * sizeof(char*));
	if (!argvA)
	{
		LocalFree(argvW);
		return false;
	}

	for (int i = 0; i < *outArgc; i++)
	{
		int len = WideCharToMultiByte(CP_ACP, 0, argvW[i], -1, NULL, 0, NULL, NULL);
		argvA[i] = (char*)malloc(len);

		if (argvA[i])
			WideCharToMultiByte(CP_ACP, 0, argvW[i], -1, argvA[i], len, NULL, NULL);
		else
			argvA[i] = NULL;
	}

	*outArgv = argvA;
	LocalFree(argvW);
	return true;
}

void FreeCmdLineArgsA(int argc, char** argv)
{
	if (!argv) return;

	for (int i = 0; i < argc; i++)
		if (argv[i]) free(argv[i]);

	free(argv);
}

// Helper to get session info from command line arguments
bool GetSessionInfoFromArgs(RemoteClient* client, SESSION_PARAMS* out_info)
{
	if (!client || !out_info) return false;

	// Fetch command line arguments
	int argc = 0;
	char** argv = nullptr;
	if (!GetCmdLineArgsA(&argc, &argv))
	{
		client->PrintW(FALSE, L"Failed to get command line arguments.\n");
		return false;
	}

	if (!ParseArgs(argc, argv, out_info))
	{
		fprintf(stdout, "Too many/few arguments in function call\n");
		return false;
	}

	// Enable logging if path provided
	if (out_info->outputLogPath[0] != '\0')
	{
		client->SetOutputPath(out_info->outputLogPath);
		client->SetLoggingEnabled(TRUE);
	}
	else
	{
		client->SetLoggingEnabled(FALSE);
	}

	// Set capture option
	client->SetCaptureEnabled(out_info->captureEnabled);

	// Prompt for password
	if (!PromptPassword(out_info))
	{
		fprintf(stdout, "Password prompt failed\n");
		SecureZeroMemory(out_info->password, sizeof(out_info->password));
		return false;
	}

	return true;
}

bool ToUnicodeString(const char* src, wchar_t* dest, size_t destSize)
{
	if (!src || !dest || destSize == 0)
		return false;

	int result = MultiByteToWideChar(CP_ACP, 0, src, -1, dest, (int)destSize);
	if (result == 0)
	{
		dest[0] = L'\0';
		return false;
	}

	return true;
}

bool ToAnsiString(const wchar_t* src, char* dest, size_t destSize)
{
	if (!src || !dest || destSize == 0)
		return false;

	int result = WideCharToMultiByte(CP_ACP, 0, src, -1, dest, (int)destSize, NULL, NULL);
	if (result == 0)
	{
		dest[0] = '\0';
		return false;
	}

	return true;
}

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

	// Debug output
	OutputDebugString(buffer);

	// Show message box
	MessageBox(NULL, buffer, L"Info", MB_OK | MB_ICONINFORMATION);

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

bool EndsWithOutputLog(const char* path)
{
	if (!path) return false;

	const size_t len = strlen(path);
	const size_t need = 10; // "output.log"

	if (len < need) return false;
	if (len == need)
		return _stricmp(path, "output.log") == 0;

	// Check for a separator
	if (path[len - need - 1] != '\\' && path[len - need - 1] != '/')
		return false;

	// Compare for output.log
	return _stricmp(path + len - need, "output.log") == 0;
}

bool SplitDomainAndUser(
	const wchar_t* input,
	wchar_t* outDomain, size_t domainLen,
	wchar_t* outUser, size_t userLen)
{
	if (!input || !outDomain || !outUser)
		return false;

	const wchar_t* slashFwd = wcschr(input, L'/');
	const wchar_t* slashBack = wcschr(input, L'\\');

	// Pick the first occurrence (whichever comes earlier)
	const wchar_t* slash = nullptr;

	if (slashFwd && slashBack)
		slash = (slashFwd < slashBack) ? slashFwd : slashBack;
	else if (slashFwd)
		slash = slashFwd;
	else if (slashBack)
		slash = slashBack;

	if (!slash)
	{
		if (wcscpy_s(outDomain, domainLen, L".") != 0)
			return false;

		if (wcscpy_s(outUser, userLen, input) != 0)
			return false;

		return true;
	}

	size_t domPartLen = (size_t)(slash - input);
	size_t userPartLen = wcslen(slash + 1);

	if (domPartLen + 1 > domainLen)
		return false;

	if (userPartLen + 1 > userLen)
		return false;

	wcsncpy_s(outDomain, domainLen, input, domPartLen);

	if (wcscpy_s(outUser, userLen, slash + 1) != 0)
		return false;

	return true;
}

void GetMonitorResolution(HWND hWnd, int& width, int& height)
{
	HMONITOR hMon = MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);

	MONITORINFO mi{};
	mi.cbSize = sizeof(mi);
	GetMonitorInfo(hMon, &mi);

	width = mi.rcMonitor.right - mi.rcMonitor.left;
	height = mi.rcMonitor.bottom - mi.rcMonitor.top;
}

void GetDesktopResolution(int& horizontal, int& vertical) 
{
	horizontal = GetSystemMetrics(SM_CXSCREEN);
	vertical = GetSystemMetrics(SM_CYSCREEN);
}