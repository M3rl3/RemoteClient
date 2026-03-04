#include "pch.h"
#include "SessionParams.h"

// Constructor
SessionParams::SessionParams()
	: 
	port(3389L),
	loggingEnabled(FALSE),
	captureEnabled(FALSE)
{
	strcpy_s(hostaddr, "\0");
	strcpy_s(domain, "\0");
	strcpy_s(username, "\0");
	strcpy_s(password, "\0");
	strcpy_s(outputLogPath, "\0");
}

// Destructor
SessionParams::~SessionParams()
{
	SecureZeroMemory(hostaddr, sizeof(hostaddr));
	SecureZeroMemory(domain, sizeof(domain));
	SecureZeroMemory(username, sizeof(username));
	SecureZeroMemory(password, sizeof(password));
	SecureZeroMemory(outputLogPath, sizeof(outputLogPath));
}

// Copy constructor
SessionParams::SessionParams(const SessionParams& other)
	: port(other.port),
	loggingEnabled(other.loggingEnabled),
	captureEnabled(other.captureEnabled)
{
	strcpy_s(hostaddr, other.hostaddr);
	strcpy_s(domain, other.domain);
	strcpy_s(username, other.username);
	strcpy_s(outputLogPath, other.outputLogPath);
	SecureZeroMemory(password, sizeof(password));
}

// Assignment operator overload
SessionParams SessionParams::operator=(const SessionParams& other)
{
	if (this != &other)
	{
		strcpy_s(hostaddr, other.hostaddr);
		strcpy_s(domain, other.domain);
		strcpy_s(username, other.username);
		strcpy_s(outputLogPath, other.outputLogPath);
		SecureZeroMemory(password, sizeof(password));
		port = other.port;
		loggingEnabled = other.loggingEnabled;
		captureEnabled = other.captureEnabled;
	}
	return *this;
}
