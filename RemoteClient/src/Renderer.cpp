#include "pch.h"
#include "Renderer.h"
#include "Helpers.h"

#ifndef STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#endif

#include <stb_image_write.h>

Renderer::Renderer()
	:
	m_spDxDevice(nullptr),
	m_spDxContext(nullptr),
	m_spD3DDevice(nullptr),
	m_spSession(nullptr),
	m_spFramePool(nullptr),
	m_spCaptureItem(nullptr),
	m_bStopRequested(FALSE),
	m_hCopyWnd(nullptr),
	m_iFps(60),
	m_iFrameIndex(0)
{
	m_sCaptureDir[0] = '\0';
	m_sSessionDir[0] = '\0';
}

Renderer::~Renderer()
{
}

bool Renderer::Initialize(HWND window, char* application_name, bool create_directories)
{
	if (!window)
	{
		PRINTW(L"Invalid window handle: 0x%08lX\n", E_INVALIDARG);
		return false;
	}
	m_hCopyWnd = window;

	// Creation flags
	int iFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT |
				 D3D11_CREATE_DEVICE_VIDEO_SUPPORT;

	// Create device
	D3D_FEATURE_LEVEL featureLevel = {};
	HRESULT hr = D3D11CreateDevice(
		nullptr,
		D3D_DRIVER_TYPE_HARDWARE,
		nullptr,
		iFlags,
		nullptr, 0,
		D3D11_SDK_VERSION,
		&m_spDxDevice,
		&featureLevel,
		&m_spDxContext);
	if (FAILED(hr))
	{
		PRINTW(L"D3D11CreateDevice failed: 0x%08lX\n", hr);
		return false;
	}

	// Query interface for DXGI Device	
	winrt::com_ptr<IDXGIDevice> spDxGiDevice = {};
	hr = m_spDxDevice->QueryInterface(IID_PPV_ARGS(&spDxGiDevice));
	if (FAILED(hr) || !spDxGiDevice)
	{
		PRINTW(L"QueryInterface on IDXGIDevice failed: 0x%08lX\n", hr);
		return false;
	}

	// Create the Direct3D Device
	winrt::com_ptr<IInspectable> spInspectable = {};
	hr = CreateDirect3D11DeviceFromDXGIDevice(spDxGiDevice.get(), spInspectable.put());
	if (FAILED(hr) || !spInspectable)
	{
		PRINTW(L"CreateDirect3D11DeviceFromDXGIDevice failed: 0x%08lX\n", hr);
		return false;
	}

	m_spD3DDevice = spInspectable.as<winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DDevice>();
	if (!m_spD3DDevice)
	{
		PRINTW(L"Conversion to IDirect3DDevice failed: 0x%08lX\n", GetLastError());
		return false;
	}

	// Get activation factory
	winrt::Windows::Foundation::IActivationFactory spActivationFactory = {};
	spActivationFactory = winrt::get_activation_factory<winrt::Windows::Graphics::Capture::GraphicsCaptureItem>();
	if (!spActivationFactory)
	{
		PRINTW(L"get_activation_factory failed: 0x%08lX\n", GetLastError());
		return false;
	}

	// Create capture item for the window
	winrt::com_ptr<IGraphicsCaptureItemInterop> spInterop = {};
	spInterop = spActivationFactory.as<IGraphicsCaptureItemInterop>();
	if (!spInterop)
	{
		PRINTW(L"conversion to IGraphicsCaptureItemInterop failed: 0x%08lX\n", GetLastError());
		return false;
	}

	hr = spInterop->CreateForWindow(
		m_hCopyWnd,
		winrt::guid_of<winrt::Windows::Graphics::Capture::GraphicsCaptureItem>(),
		winrt::put_abi(m_spCaptureItem)
	);
	if (FAILED(hr))
	{
		PRINTW(L"CreateForWindow failed: 0x%08lX\n", hr);
		return false;
	}

	// Setup output directory
	if (create_directories)
	{
		if (!SetupOutputDirectory(application_name))
		{
			PRINTW(L"SetupOutputDirectory failed: 0x%08lX\n", GetLastError());
			return false;
		}
	}

	return true;
}

bool Renderer::CaptureFrames()
{
	// Validate capture item
	if (!m_spCaptureItem)
	{
		PRINTW(L"Invalid capture item: 0x%08lX\n", E_INVALIDARG);
		return false;
	}

	// Create frame pool
	m_spFramePool =
		winrt::Windows::Graphics::Capture::Direct3D11CaptureFramePool::
		Create(
			m_spD3DDevice,
			winrt::Windows::Graphics::DirectX::DirectXPixelFormat::B8G8R8A8UIntNormalized,
			2,
			m_spCaptureItem.Size()
		);
	if (!m_spFramePool)
	{
		PRINTW(L"Create Direct3D11CaptureFramePool failed: 0x%08lX\n", GetLastError());
		return false;
	}

	m_spSession = m_spFramePool.CreateCaptureSession(m_spCaptureItem);

	m_spSession.IsBorderRequired(false);
	m_spSession.IsCursorCaptureEnabled(true);

	// Capture loop
	while (!m_bStopRequested)
	{
		auto frame = m_spFramePool.TryGetNextFrame();
		if (!frame) continue;

		if (!ProcessFrame(frame))
		{
			PRINTW(L"ProcessFrame failed: 0x%08lX\n", GetLastError());
			return false;
		}
		frame.Close();

		Sleep(5);
	}

	return true;
}

bool Renderer::ProcessFrame(const winrt::Windows::Graphics::Capture::Direct3D11CaptureFrame& frame)
{
	if (!frame)
	{
		PRINTW(L"Invalid frame passed: 0x%08lX\n", E_INVALIDARG);
		return false;
	}

	winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DSurface surface = frame.Surface();
	if (!surface)
	{
		PRINTW(L"Surface creation failed: 0x%08lX\n", GetLastError());
		return false;
	}

	winrt::com_ptr<Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess> dxgiAccess = {};
	surface.as(dxgiAccess);
	if (!dxgiAccess)
	{
		PRINTW(L"conversion to IDirect3DDxgiInterfaceAccess failed: 0x%08lX\n", GetLastError());
		surface.Close();
		return false;
	}

	winrt::com_ptr<ID3D11Texture2D> texture = {};
	HRESULT hr = dxgiAccess->GetInterface(IID_PPV_ARGS(texture.put()));
	if (FAILED(hr) || !texture)
	{
		PRINTW(L"Create Direct3D11CaptureFramePool failed: 0x%08lX\n", hr);
		surface.Close();
		return false;
	}

	D3D11_TEXTURE2D_DESC desc = {};
	texture->GetDesc(&desc);

	desc.Usage = D3D11_USAGE_STAGING;
	desc.BindFlags = 0;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	desc.MiscFlags = 0;

	winrt::com_ptr<ID3D11Texture2D> stagingTexture = {};
	hr = m_spDxDevice->CreateTexture2D(&desc, nullptr, stagingTexture.put());
	if (FAILED(hr) || !stagingTexture)
	{
		PRINTW(L"CreateTexture2D failed: 0x%08lX\n", hr);
		surface.Close();
		return false;
	}

	m_spDxContext->CopyResource(stagingTexture.get(), texture.get());

	D3D11_MAPPED_SUBRESOURCE mapped = {};
	hr = m_spDxContext->Map(stagingTexture.get(), 0, D3D11_MAP_READ, 0, &mapped);
	if (FAILED(hr))
	{
		PRINTW(L"Map texture failed: 0x%08lX\n", hr);
		surface.Close();
		return false;
	}

	size_t width = desc.Width;
	size_t height = desc.Height;
	size_t channels = 4;	// BGRA

	std::vector<uint8_t> pixels = {};
	pixels.resize(width * height * channels);
	if (pixels.empty())
	{
		PRINTW(L"Failed to allocate pixel buffer: 0x%08lX\n", E_OUTOFMEMORY);
		m_spDxContext->Unmap(stagingTexture.get(), 0);
		surface.Close();
		return false;
	}

	uint8_t* dst = pixels.data();
	uint8_t* src = (uint8_t*)mapped.pData;

	for (int i = 0; i < height; i++)
	{
		memcpy(dst + i * width * channels,
			   src + i * mapped.RowPitch,
			   width   * channels);
	}

	// Convert pixel layout from BGRA to RGBA
	for (size_t i = 0; i < width * height; i++)
	{
		std::swap(pixels[i * 4 + 0], pixels[i * 4 + 2]);	// B <-> R
	}

	// Save as jpeg
	char buf[256] = {};
	int written = snprintf(buf, sizeof(buf), "%s\\frame_%07d.jpg", m_sSessionDir, m_iFrameIndex++);
	if (written <= 0)
	{
		PRINTW(L"snprintf failed for frame path\n");
		m_spDxContext->Unmap(stagingTexture.get(), 0);
		surface.Close();
		return false;
	}

	if (!stbi_write_jpg(buf, width, height, 4, pixels.data(), 90))
	{
		PRINTW(L"stbi_write_jpg failed at %s\n", buf);
		m_spDxContext->Unmap(stagingTexture.get(), 0);
		surface.Close();
		return false;
	}

	// m_spDxContext->Unmap(stagingTexture.get(), 0);
	surface.Close();

	return true;
}

bool Renderer::GetDocumentsFolder(char* outPath, DWORD outPathSize)
{
	if (!outPath || outPathSize == 0)
		return false;

	HRESULT hr = SHGetFolderPathA(
		NULL,
		CSIDL_PERSONAL,          // Documents
		NULL,
		SHGFP_TYPE_CURRENT,
		outPath
	);
	if (FAILED(hr))
	{
		return false;
	}

	return true;
}

bool Renderer::MakeTimestampedDirectory(
	const char* root,
	char* outPath,
	size_t outPathSize
) 
{
	if (!root) return false;

	SYSTEMTIME st;
	GetLocalTime(&st);

	char buf[64] = {};
	int written = snprintf(
					buf,
					sizeof(buf),
					"capture %04d%02d%02d_%02d%02d%02d",
					st.wYear,
					st.wMonth,
					st.wDay,
					st.wHour,
					st.wMinute,
					st.wSecond
				);
	if (written <= 0) return false;

	written = snprintf(outPath, outPathSize, "%s\\%s", root, buf);
	if (written <= 0) return false;

	if (!CreateDirectoryA(outPath, nullptr))
	{
		DWORD err = GetLastError();
		if (err != ERROR_ALREADY_EXISTS)
		{
			PRINTW(L"CreateDirectoryA failed at %s: 0x%08lX\n", outPath, err);
			return false;
		}
	}

	return true;
}

bool Renderer::SetupOutputDirectory(const char* application_name)
{
	// Setup output directory
	if (application_name && application_name[0] != '\0')
	{
		if (!GetDocumentsFolder(m_sCaptureDir, sizeof(m_sCaptureDir)))
		{
			PRINTW(L"GetDocumentsFolder failed: 0x%08lX\n", GetLastError());
			return false;
		}
		else
		{
			strcat_s(m_sCaptureDir, sizeof(m_sCaptureDir), "\\");
			strcat_s(m_sCaptureDir, sizeof(m_sCaptureDir), application_name);
		}

		if (!CreateDirectoryA(m_sCaptureDir, nullptr))
		{
			DWORD err = GetLastError();
			if (err != ERROR_ALREADY_EXISTS)
			{
				PRINTW(L"CreateDirectoryA failed: 0x%08lX\n", m_sCaptureDir, err);
				return false;
			}
		}

		if (!MakeTimestampedDirectory(m_sCaptureDir, m_sSessionDir, sizeof(m_sSessionDir)))
		{
			PRINTW(L"MakeTimestampedDirectory failed: 0x%08lX\n", GetLastError());
			return false;
		}
	}
	else
	{
		strcpy_s(m_sSessionDir, sizeof(m_sSessionDir), ".\\");

		if (!MakeTimestampedDirectory(m_sSessionDir, m_sSessionDir, sizeof(m_sSessionDir)))
		{
			PRINTW(L"MakeTimestampedDirectory failed: 0x%08lX\n", GetLastError());
			return false;
		}
	}

	return true;
}

void Renderer::Shutdown()
{
	m_bStopRequested = true;

	if (m_spSession)
	{
		m_spSession.Close();
		m_spSession = nullptr;
	}

	if (m_spFramePool)
	{
		m_spFramePool.Close();
		m_spFramePool = nullptr;
	}

	if (m_spCaptureItem)
	{
		m_spCaptureItem = nullptr;
	}

	if (m_spD3DDevice)
	{
		m_spD3DDevice = nullptr;
	}

	if (m_spDxContext)
	{
		m_spDxContext->ClearState();
		m_spDxContext->Flush();
		m_spDxContext = nullptr;
	}

	if (m_spDxDevice)
	{
		m_spDxDevice = nullptr;
	}
}

DWORD __stdcall Renderer::CaptureThreadProc(LPVOID lpParam)
{
	HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (FAILED(hr))
	{
		PRINTW(L"CoInitializeEx failed: 0x%08lX\n", hr);
		return -1;
	}

	Renderer* pRenderer = reinterpret_cast<Renderer*>(lpParam);
	if (!pRenderer->CaptureFrames())
	{
		// return -1;
	}

	CoUninitialize();
	return 0UL;
}