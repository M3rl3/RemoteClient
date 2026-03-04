#pragma once
#include <atlbase.h>

// Define the global ATL module instance for EXE hosts
class CRemoteClientModule : public CAtlExeModuleT<CRemoteClientModule> {};
CRemoteClientModule _AtlModule;