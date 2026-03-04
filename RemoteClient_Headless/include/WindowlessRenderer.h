#pragma once

#include <windows.h>
#include <atlbase.h>

class WindowlessRenderer :
	public IUnknown,
	public IOleWindow,
	public IOleClientSite,
	public IOleInPlaceSite,
	public IOleInPlaceSiteEx,
	public IOleInPlaceSiteWindowless
{
public:
	// Constructor / Destructor
	WindowlessRenderer();
	virtual ~WindowlessRenderer();

	// Disable copy
	WindowlessRenderer(const WindowlessRenderer&) = delete;
	WindowlessRenderer& operator=(const WindowlessRenderer&) = delete;

	// Disable move
	WindowlessRenderer(WindowlessRenderer&&) = delete;
	WindowlessRenderer& operator=(WindowlessRenderer&&) = delete;

	// Lifecycle
	HRESULT Initialize(HWND hWndParent, INT width, INT height);
	VOID Shutdown();

	// Getters
	VOID GetDeviceContext(HDC* hdc) { *hdc = m_hMemDC; }
	VOID GetBitmap(HBITMAP* hBitmap) { *hBitmap = m_hBitmap; }
	VOID GetBitmapBits(void** ppBits) { *ppBits = m_pBits; }

	// IUnknown
	IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) override;
	IFACEMETHODIMP_(ULONG) AddRef() override;
	IFACEMETHODIMP_(ULONG) Release() override;

	// IOleClientSite
	IFACEMETHODIMP SaveObject() override;
	IFACEMETHODIMP GetMoniker(DWORD dwAssign, DWORD dwWhichMoniker, IMoniker** ppmk) override;
	IFACEMETHODIMP GetContainer(IOleContainer** ppContainer) override;
	IFACEMETHODIMP ShowObject() override;
	IFACEMETHODIMP OnShowWindow(BOOL fShow) override;
	IFACEMETHODIMP RequestNewObjectLayout() override;

	// IOleWindow
	IFACEMETHODIMP GetWindow(HWND* phwnd) override;
	IFACEMETHODIMP ContextSensitiveHelp(BOOL fEnterMode) override;

	// IOleInPlaceSite
	IFACEMETHODIMP CanInPlaceActivate() override;
	IFACEMETHODIMP OnInPlaceActivate() override;
	IFACEMETHODIMP OnUIActivate() override;
	IFACEMETHODIMP GetWindowContext(IOleInPlaceFrame** ppFrame, IOleInPlaceUIWindow** ppDoc, LPRECT lprcPosRect, LPRECT lprcClipRect, LPOLEINPLACEFRAMEINFO lpFrameInfo) override;
	IFACEMETHODIMP Scroll(SIZE scrollExtant) override;
	IFACEMETHODIMP OnUIDeactivate(BOOL fUndoable) override;
	IFACEMETHODIMP OnInPlaceDeactivate() override;
	IFACEMETHODIMP DiscardUndoState() override;
	IFACEMETHODIMP DeactivateAndUndo() override;
	IFACEMETHODIMP OnPosRectChange(LPCRECT lprcPosRect) override;

	// IOleInPlaceSiteEx
	IFACEMETHODIMP OnInPlaceActivateEx(BOOL* pfNoRedraw, DWORD dwFlags) override;
	IFACEMETHODIMP OnInPlaceDeactivateEx(BOOL fNoRedraw) override;
	IFACEMETHODIMP RequestUIActivate() override;

	// IOleInPlaceSiteWindowless
	IFACEMETHODIMP CanWindowlessActivate() override;
	IFACEMETHODIMP GetCapture() override;
	IFACEMETHODIMP SetCapture(BOOL fCapture) override;
	IFACEMETHODIMP GetFocus() override;
	IFACEMETHODIMP SetFocus(BOOL fFocus) override;
	IFACEMETHODIMP GetDC(LPCRECT pRect, DWORD dwFlags, HDC* phDC) override;
	IFACEMETHODIMP ReleaseDC(HDC hDC) override;
	IFACEMETHODIMP InvalidateRect(LPCRECT pRect, BOOL fErase) override;
	IFACEMETHODIMP InvalidateRgn(HRGN hRGN, BOOL fErase) override;
	IFACEMETHODIMP ScrollRect(INT dx, INT dy, LPCRECT pRectScroll, LPCRECT pRectClip) override;
	IFACEMETHODIMP AdjustRect(LPRECT prc) override;
	IFACEMETHODIMP OnDefWindowMessage(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* plResult) override;

private:
	LONG m_cRef;
	HWND m_hWndParent;
	HDC m_hMemDC;
	HBITMAP m_hBitmap;
	VOID* m_pBits;
};

class DummyOleContainer : public IOleContainer
{
    ULONG m_cRef = 1;
public:
    STDMETHOD(QueryInterface)(REFIID riid, void** ppv)
    {
        if (!ppv) return E_POINTER;
        if (riid == IID_IUnknown || riid == IID_IOleContainer)
        {
            *ppv = static_cast<IOleContainer*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    STDMETHOD_(ULONG, AddRef)() { return ++m_cRef; }
    STDMETHOD_(ULONG, Release)() {
        ULONG c = --m_cRef;
        if (!c) delete this;
        return c;
    }

    STDMETHOD(ParseDisplayName)(IBindCtx*, LPOLESTR, ULONG*, IMoniker**) { return E_NOTIMPL; }
    STDMETHOD(EnumObjects)(DWORD, IEnumUnknown**) { return E_NOTIMPL; }
    STDMETHOD(LockContainer)(BOOL) { return S_OK; }
};