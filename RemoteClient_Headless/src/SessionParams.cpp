#include "pch.h"
#include "SessionParams.h"

// Constructor
SessionParams::SessionParams()
	: port(3389L)
{
	strcpy_s(hostaddr, "\0");
	strcpy_s(domain, "\0");
	strcpy_s(username, "\0");
	strcpy_s(password, "\0");
}

// Destructor
SessionParams::~SessionParams()
{
	SecureZeroMemory(hostaddr, sizeof(hostaddr));
	SecureZeroMemory(domain, sizeof(domain));
	SecureZeroMemory(username, sizeof(username));
	SecureZeroMemory(password, sizeof(password));
}

// Copy constructor
SessionParams::SessionParams(const SessionParams& other)
	: port(other.port)
{
	strcpy_s(hostaddr, other.hostaddr);
	strcpy_s(domain, other.domain);
	strcpy_s(username, other.username);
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
		SecureZeroMemory(password, sizeof(password));
		port = other.port;
	}
	return *this;
}
