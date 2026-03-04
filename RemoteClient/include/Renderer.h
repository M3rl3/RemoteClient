#pragma once
#include <windows.h>
#include <vector>
#include <d3d11.h>
#include <dxgi.h>

// Renderer for headless RDP client
typedef class Renderer
{
public:
	// Object Lifecycle
	Renderer();
	~Renderer();

	// Disable copy semantics
	Renderer(const Renderer&) = delete;
	Renderer& operator=(const Renderer&) = delete;

	// Disable move semantics
	Renderer(Renderer&&) = delete;
	Renderer& operator=(Renderer&&) = delete;

	// Renderer Lifecycle
	bool Initialize(HWND window, char* application_name = nullptr, bool create_directories = true);
	void Shutdown();

	// Thread Procedure
	static DWORD WINAPI CaptureThreadProc(LPVOID lpParam);

	// Getters
	bool IsStopRequested() const { return m_bStopRequested; }
	void SetStopRequested(bool value) { m_bStopRequested = value; }
	HWND GetCurrentTargetWindow() const { return m_hCopyWnd; }
	winrt::Windows::Graphics::Capture::GraphicsCaptureSession GetCaptureSession() const { return m_spSession; }

private:
	// Frame capture method that runs every tick
	bool CaptureFrames();
	bool ProcessFrame(const winrt::Windows::Graphics::Capture::Direct3D11CaptureFrame& frame);
	bool GetDocumentsFolder(char* outPath, DWORD outPathSize);
	bool MakeTimestampedDirectory(const char* root, char* outPath, size_t outPathSize);
	bool SetupOutputDirectory(const char* application_name);

private:
	HWND m_hCopyWnd;
	BOOL m_bStopRequested;

	CHAR m_sCaptureDir[128];
	CHAR m_sSessionDir[128];
	UINT m_iFrameIndex;
	INT m_iFps;

	CComPtr<ID3D11Device> m_spDxDevice;
	CComPtr<ID3D11DeviceContext> m_spDxContext;

	winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DDevice m_spD3DDevice;
	winrt::Windows::Graphics::Capture::Direct3D11CaptureFramePool m_spFramePool;
	winrt::Windows::Graphics::Capture::GraphicsCaptureItem m_spCaptureItem;
	winrt::Windows::Graphics::Capture::GraphicsCaptureSession m_spSession;

} DXGI_RENDERER;