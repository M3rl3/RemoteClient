#include "pch.h"
#include "WindowlessRenderer.h"

WindowlessRenderer::WindowlessRenderer()
	:
	m_cRef(1),
	m_hWndParent(nullptr),
	m_hMemDC(nullptr),
	m_hBitmap(nullptr),
	m_pBits(nullptr)
{
}

WindowlessRenderer::~WindowlessRenderer()
{
}

HRESULT WindowlessRenderer::Initialize(HWND hWndParent, INT width, INT height)
{
	if (!hWndParent || width <= 0 || height <= 0)
	{
		return E_INVALIDARG;
	}

	BITMAPINFO bmi = {};
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = width;
	bmi.bmiHeader.biHeight = height;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	void* pBits = nullptr;
	HBITMAP hBitmap = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
	HDC hMemDC = CreateCompatibleDC(nullptr);

	if (!hBitmap || !hMemDC || !pBits)
	{
		return E_FAIL;
	}

	SelectObject(hMemDC, hBitmap);

	m_pBits = pBits;
	m_hMemDC = hMemDC;
	m_hBitmap = hBitmap;
	m_hWndParent = hWndParent;

	return S_OK;
}

VOID WindowlessRenderer::Shutdown()
{
	if (m_hMemDC)
	{
		DeleteDC(m_hMemDC);
		m_hMemDC = nullptr;
	}
	if (m_hBitmap)
	{
		DeleteObject(m_hBitmap);
		m_hBitmap = nullptr;
	}
	if (m_pBits)
	{
		m_pBits = nullptr;
	}
	if (m_hWndParent)
	{
		m_hWndParent = nullptr;
	}
}

// IUnknown
IFACEMETHODIMP WindowlessRenderer::QueryInterface(REFIID riid, void** ppv)
{
	if (!ppv) return E_POINTER;
	*ppv = nullptr;

	if (riid == IID_IUnknown || riid == IID_IOleInPlaceObjectWindowless)
	{
		*ppv = reinterpret_cast<IOleInPlaceObjectWindowless*>(this);
	}
	else if (riid == IID_IOleInPlaceSiteEx)
	{
		*ppv = reinterpret_cast<IOleInPlaceSiteEx*>(this);
	}
	else if (riid == IID_IOleInPlaceSite)
	{
		*ppv = reinterpret_cast<IOleInPlaceSite*>(this);
	}
	else if (riid == IID_IOleWindow)
	{
		*ppv = reinterpret_cast<IOleWindow*>(this);
	}
	else if (riid == IID_IOleClientSite)
	{
		*ppv = reinterpret_cast<IOleClientSite*>(this);
	}
	else
	{
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	AddRef();
	return S_OK;
}

IFACEMETHODIMP_(ULONG) WindowlessRenderer::AddRef()
{
	return InterlockedIncrement(&m_cRef);
}

IFACEMETHODIMP_(ULONG) WindowlessRenderer::Release()
{
	LONG cRef = InterlockedDecrement(&m_cRef);

	if (cRef == 0)
	{
		delete this;
	}

	return cRef;
}

// IOleClientSite
IFACEMETHODIMP WindowlessRenderer::SaveObject()
{
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::GetMoniker(DWORD dwAssign, DWORD dwWhichMoniker, IMoniker** ppmk)
{
	UNREFERENCED_PARAMETER(dwAssign);
	UNREFERENCED_PARAMETER(dwWhichMoniker);
	UNREFERENCED_PARAMETER(ppmk);
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::GetContainer(IOleContainer** ppContainer)
{
	if (!ppContainer) return E_POINTER;
	*ppContainer = new DummyOleContainer();
	return (*ppContainer) ? S_OK : E_OUTOFMEMORY;
}

IFACEMETHODIMP WindowlessRenderer::ShowObject()
{
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::OnShowWindow(BOOL fShow)
{
	UNREFERENCED_PARAMETER(fShow);
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::RequestNewObjectLayout()
{
	return E_NOTIMPL;
}

// IOleWindow
IFACEMETHODIMP WindowlessRenderer::GetWindow(HWND* phwnd)
{
	*phwnd = m_hWndParent;
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::ContextSensitiveHelp(BOOL fEnterMode)
{
	UNREFERENCED_PARAMETER(fEnterMode);
	return E_NOTIMPL;
}

// IOleInPlaceSite
IFACEMETHODIMP WindowlessRenderer::CanInPlaceActivate()
{
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::OnInPlaceActivate()
{
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::OnUIActivate()
{
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::GetWindowContext(IOleInPlaceFrame** ppFrame, IOleInPlaceUIWindow** ppDoc, LPRECT lprcPosRect, LPRECT lprcClipRect, LPOLEINPLACEFRAMEINFO lpFrameInfo)
{
	if (ppFrame) *ppFrame = nullptr;
	if (ppDoc) *ppDoc = nullptr;

	if (lprcPosRect) SetRect(lprcPosRect, 0, 0, 1, 1);
	if (lprcClipRect) SetRect(lprcClipRect, 0, 0, 1, 1);

	if (lpFrameInfo)
	{
		lpFrameInfo->fMDIApp = FALSE;
		lpFrameInfo->hwndFrame = m_hWndParent;
		lpFrameInfo->haccel = nullptr;
		lpFrameInfo->cAccelEntries = 0;
	}	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::Scroll(SIZE scrollExtant)
{
	UNREFERENCED_PARAMETER(scrollExtant);
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::OnUIDeactivate(BOOL fUndoable)
{
	UNREFERENCED_PARAMETER(fUndoable);
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::OnInPlaceDeactivate()
{
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::DiscardUndoState()
{
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::DeactivateAndUndo()
{
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::OnPosRectChange(LPCRECT lprcPosRect)
{
	UNREFERENCED_PARAMETER(lprcPosRect);
	return E_NOTIMPL;
}

// IOleInPlaceSiteEx
IFACEMETHODIMP WindowlessRenderer::OnInPlaceActivateEx(BOOL* pfNoRedraw, DWORD dwFlags)
{
	UNREFERENCED_PARAMETER(dwFlags);
	if (pfNoRedraw) *pfNoRedraw = FALSE;
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::OnInPlaceDeactivateEx(BOOL fNoRedraw)
{
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::RequestUIActivate()
{
	return S_FALSE;
}

// IOleInPlaceSiteWindowless
IFACEMETHODIMP WindowlessRenderer::CanWindowlessActivate()
{
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::GetCapture()
{
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::SetCapture(BOOL fCapture)
{
	UNREFERENCED_PARAMETER(fCapture);
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::GetFocus()
{
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::SetFocus(BOOL fFocus)
{
	UNREFERENCED_PARAMETER(fFocus);
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::GetDC(LPCRECT pRect, DWORD dwFlags, HDC* phDC)
{
	if (!m_hMemDC || !phDC) return E_POINTER;
	*phDC = m_hMemDC;
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::ReleaseDC(HDC hDC)
{
	if (!m_hMemDC || hDC != m_hMemDC) return E_INVALIDARG;
	return S_OK;
}

IFACEMETHODIMP WindowlessRenderer::InvalidateRect(LPCRECT pRect, BOOL fErase)
{
	UNREFERENCED_PARAMETER(pRect);
	UNREFERENCED_PARAMETER(fErase);
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::InvalidateRgn(HRGN hRGN, BOOL fErase)
{
	UNREFERENCED_PARAMETER(hRGN);
	UNREFERENCED_PARAMETER(fErase);
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::ScrollRect(INT dx, INT dy, LPCRECT pRectScroll, LPCRECT pRectClip)
{
	UNREFERENCED_PARAMETER(dx);
	UNREFERENCED_PARAMETER(dy);
	UNREFERENCED_PARAMETER(pRectScroll);
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::AdjustRect(LPRECT prc)
{
	UNREFERENCED_PARAMETER(prc);
	return E_NOTIMPL;
}

IFACEMETHODIMP WindowlessRenderer::OnDefWindowMessage(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* plResult)
{
	UNREFERENCED_PARAMETER(msg);
	UNREFERENCED_PARAMETER(wParam);
	UNREFERENCED_PARAMETER(lParam);
	UNREFERENCED_PARAMETER(plResult);
	return S_FALSE;
}