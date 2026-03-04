## Remote Desktop (RDP) Protocol Client
- Custom RDP client built for Audix Technologies.

## Build Instructions
- Built using Visual Studio 18 (2026) Insiders - Retarget solution if necessary.
- All build requirements and other files are included within the project.
- Support exlusively for Windows x64 based systems.

## Tech Stack
- Language Standard: ISO C++20
- Visual C++ Build Tools: MSVC 14.50.35717.0
- Platform Toolset: Visual Studio 2026 Insiders (v145)
- SDK: Windows 11 SDK 10.0.26100.0
- Display Rendering: DirectX 11 (D3D11)
- Window Capture: Windows Graphics Capture API (WinRT-WGC)
- External Libraries:
	- [libssh2](https://libssh2.org/)
	- [OpenSSL](https://www.openssl.org/)
    - [zlib](https://zlib.net/)
    - [stb_image](https://github.com/nothings/stb/tree/master)
- Other Tools:
	- [CMake](https://cmake.org/)
	- [vcpkg](https://vcpkg.io/en/)
	
## Usage
`RemoteClient -h <host> -d <domain> -u <user> [--port <port>] [-o <output.log>]`

Required:
    `-h <host>`            RDP host address (IP (IPv4) or hostname)  
    `-d <domain>`          Domain name the user falls under  
    `-u <user>`            Username for the SSH session

Optional:
    `--port <port>`        TCP port (default: 3389)
    `-o <path>`            Log file path (e.g., output.log)

Examples:  
`RemoteClient -h 192.168.1.10 -d . -u admin`  
`RemoteClient -h example.com -d mydomain -u john --port 2222 -o C:\\path_to_log\\output.log`