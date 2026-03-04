#include "pch.h"
#include "Renderer.h"
#include "Helpers.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#include <stdio.h>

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
	m_sOutputPath[0] = '\0';
	strcpy_s(m_sOutputPath, "C:\\Captures");
}

Renderer::Renderer(HWND window)
	:
	m_spDxDevice(nullptr),
	m_spDxContext(nullptr),
	m_spD3DDevice(nullptr),
	m_spSession(nullptr),
	m_spFramePool(nullptr),
	m_spCaptureItem(nullptr),
	m_bStopRequested(FALSE),
	m_hCopyWnd(window),
	m_iFps(60),
	m_iFrameIndex(0)
{
	m_sOutputPath[0] = '\0';
	strcpy_s(m_sOutputPath, "C:\\Captures");
}

Renderer::~Renderer()
{
}

bool Renderer::Initialize()
{
	// Creation flags
	int iFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT	| 
				 D3D11_CREATE_DEVICE_VIDEO_SUPPORT	;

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

	// Create capture item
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

	if (!CreateDirectoryA(m_sOutputPath, nullptr))
	{
		PRINTW(L"CreateDirectory failed or directory already exists: 0x%08lX\n", GetLastError());
	}

	return true;
}

bool Renderer::CaptureFrames()
{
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

	winrt::Windows::Foundation::TimeSpan timeSpan = m_spSession.MinUpdateInterval();
	PRINTW(L"MinUpdateInterval in ticks: %ld\n", timeSpan.count());

    // Convert to milliseconds using std::chrono
    std::chrono::milliseconds milliSeconds = std::chrono::duration_cast<std::chrono::milliseconds>(timeSpan);
	PRINTW(L"Frame Rate: %.2lf\n", CalculateMaxFps(milliSeconds.count()));
	PRINTW(L"Frame Time: %ldms\n", milliSeconds.count());
	
	//m_spSession.StartCapture();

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

bool Renderer::ProcessFrame(winrt::Windows::Graphics::Capture::Direct3D11CaptureFrame frame)
{
	if (!frame)
	{
		PRINTW(L"Initial sanity check failed: 0x%08lX\n", E_INVALIDARG);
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
		return false;
	}

	winrt::com_ptr<ID3D11Texture2D> texture;
	HRESULT hr = dxgiAccess->GetInterface(IID_PPV_ARGS(texture.put()));
	if (FAILED(hr) || !texture)
	{
		PRINTW(L"Create Direct3D11CaptureFramePool failed: 0x%08lX\n", hr);
		return false;
	}

	D3D11_TEXTURE2D_DESC desc = {};
	texture->GetDesc(&desc);

	desc.Usage = D3D11_USAGE_STAGING;
	desc.BindFlags = 0;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	desc.MiscFlags = 0;

	ID3D11Texture2D* stagingTexture = nullptr;
	hr = m_spDxDevice->CreateTexture2D(&desc, nullptr, &stagingTexture);
	if (FAILED(hr) || !stagingTexture)
	{
		PRINTW(L"CreateTexture2D failed: 0x%08lX\n", hr);
		return false;
	}

	m_spDxContext->CopyResource(stagingTexture, texture.get());

	D3D11_MAPPED_SUBRESOURCE mapped = {};
	hr = m_spDxContext->Map(stagingTexture, 0, D3D11_MAP_READ, 0, &mapped);
	if (FAILED(hr))
	{
		PRINTW(L"Map texture failed: 0x%08lX\n", hr);
		return false;
	}

	int width = desc.Width;
	int height = desc.Height;
	int channels = 4; // BGRA

	std::vector<uint8_t> pixels;
	pixels.resize(width * height * channels);

	uint8_t* dst = pixels.data();
	uint8_t* src = (uint8_t*)mapped.pData;

	for (int y = 0; y < height; y++)
	{
		memcpy(dst + y * width * channels,
			src + y * mapped.RowPitch,
			width * channels);
	}

	// Convert BGRA to RGBA
	for (int i = 0; i < width * height; i++)
	{
		std::swap(pixels[i * 4 + 0], pixels[i * 4 + 2]); // B <-> R
	}

	// Save as jpeg
	char buf[256] = {};
	sprintf_s(buf, sizeof(buf), "%s\\frame_%07d.jpg", m_sOutputPath, m_iFrameIndex++);

	if (!stbi_write_jpg(buf, width, height, 4, pixels.data(), 90))
	{
		PRINTW(L"stbi_write_jpg failed at %s\n", buf);
		return false;
	}

	return true;
}

void Renderer::Shutdown()
{
	m_bStopRequested = true;

	if (m_spSession)
	{
		m_spSession.Close();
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
		return -1;
	}
}
