#pragma once

//------------------------------------------------
// GDI objects used by the owner-drawn controls
//------------------------------------------------

template <class T>
class CGdiObjectFx
{
public:
	CGdiObjectFx() = default;
	CGdiObjectFx(const CGdiObjectFx&) = delete;
	CGdiObjectFx& operator=(const CGdiObjectFx&) = delete;
	~CGdiObjectFx() { DeleteObject(); }

	operator T() const { return m_hObject; }
	T GetSafeHandle() const { return m_hObject; }
	T Detach()
	{
		T handle = m_hObject;
		m_hObject = NULL;
		return handle;
	}
	BOOL Attach(T handle, BOOL owner = TRUE)
	{
		DeleteObject();
		m_hObject = handle;
		m_bOwner = owner;
		return handle != NULL;
	}
	void DeleteObject()
	{
		T handle = Detach();
		if (handle && m_bOwner) { ::DeleteObject(handle); }
	}

	T m_hObject = NULL;
private:
	BOOL m_bOwner = TRUE;
};

class CDC;

class CBitmap : public CGdiObjectFx<HBITMAP>
{
public:
	BOOL CreateCompatibleBitmap(CDC* dc, int width, int height);
	int GetBitmap(BITMAP* bitmap) const { return ::GetObject(m_hObject, sizeof(BITMAP), bitmap); }
	LONG GetBitmapBits(LONG count, void* bits) { return ::GetBitmapBits(m_hObject, count, bits); }
	LONG SetBitmapBits(DWORD count, const void* bits) { return ::SetBitmapBits(m_hObject, count, bits); }
};

class CBrush : public CGdiObjectFx<HBRUSH>
{
public:
	CBrush() = default;
	explicit CBrush(COLORREF color) { CreateSolidBrush(color); }
	BOOL CreateSolidBrush(COLORREF color) { return Attach(::CreateSolidBrush(color)); }
	BOOL CreatePatternBrush(CBitmap* bitmap) { return Attach(::CreatePatternBrush(*bitmap)); }
};

class CPen : public CGdiObjectFx<HPEN>
{
public:
	BOOL CreatePen(int style, int width, COLORREF color) { return Attach(::CreatePen(style, width, color)); }
};

class CFont : public CGdiObjectFx<HFONT>
{
public:
	BOOL CreateFontIndirect(const LOGFONT* lf) { return Attach(::CreateFontIndirect(lf)); }
};

//------------------------------------------------
// Only a compatible DC belongs to CDC. A draw item lends its DC.
//------------------------------------------------

class CDC
{
public:
	HDC m_hDC;
	explicit CDC(HDC dc = NULL) : m_hDC(dc) {}
	CDC(const CDC&) = delete;
	CDC& operator=(const CDC&) = delete;
	~CDC() { DeleteDC(); }

	operator HDC() const { return m_hDC; }
	HDC GetSafeHdc() const { return m_hDC; }
	BOOL CreateCompatibleDC(CDC* dc)
	{
		DeleteDC();
		m_hDC = ::CreateCompatibleDC(dc ? dc->m_hDC : NULL);
		m_bMemory = m_hDC != NULL;
		return m_bMemory;
	}
	void DeleteDC()
	{
		if (m_bMemory) { ::DeleteDC(m_hDC); }
		m_hDC = NULL;
		m_bMemory = FALSE;
	}
	HGDIOBJ SelectObject(HGDIOBJ object) { return ::SelectObject(m_hDC, object); }
	template <class T> HGDIOBJ SelectObject(CGdiObjectFx<T>* object) { return SelectObject(object->GetSafeHandle()); }
	int GetDeviceCaps(int index) const { return ::GetDeviceCaps(m_hDC, index); }
	UINT RealizePalette() { return ::RealizePalette(m_hDC); }
	int SetStretchBltMode(int mode) { return ::SetStretchBltMode(m_hDC, mode); }
	int SetBkMode(int mode) { return ::SetBkMode(m_hDC, mode); }
	COLORREF SetTextColor(COLORREF color) { return ::SetTextColor(m_hDC, color); }
	BOOL DrawIcon(int x, int y, HICON icon) { return ::DrawIcon(m_hDC, x, y, icon); }
	int FrameRect(LPCRECT rect, CBrush* brush) { return ::FrameRect(m_hDC, rect, *brush); }
	int FillRect(LPCRECT rect, CBrush* brush) { return ::FillRect(m_hDC, rect, *brush); }
	int DrawText(LPCTSTR text, int count, LPRECT rect, UINT format) { return ::DrawText(m_hDC, text, count, rect, format); }
	CSize GetTextExtent(LPCTSTR text) const
	{
		CSize size(0, 0);
		::GetTextExtentPoint32(m_hDC, text, lstrlen(text), &size);
		return size;
	}
	BOOL BitBlt(int x, int y, int w, int h, CDC* src, int sx, int sy, DWORD rop)
	{
		return ::BitBlt(m_hDC, x, y, w, h, src->m_hDC, sx, sy, rop);
	}
	BOOL StretchBlt(int x, int y, int w, int h, CDC* src, int sx, int sy, int sw, int sh, DWORD rop)
	{
		return ::StretchBlt(m_hDC, x, y, w, h, src->m_hDC, sx, sy, sw, sh, rop);
	}

private:
	BOOL m_bMemory = FALSE;
};

inline BOOL CBitmap::CreateCompatibleBitmap(CDC* dc, int width, int height)
{
	return Attach(::CreateCompatibleBitmap(dc->m_hDC, width, height));
}

class CClientDC : public CDC
{
public:
	explicit CClientDC(CWindow* wnd) : m_hWnd(wnd->m_hWnd) { m_hDC = ::GetDC(m_hWnd); }
	~CClientDC() { if (m_hDC) { ::ReleaseDC(m_hWnd, m_hDC); } }
private:
	HWND m_hWnd;
};

class CPaintDC : public CDC
{
public:
	explicit CPaintDC(CWindow* wnd) : m_hWnd(wnd->m_hWnd) { m_hDC = ::BeginPaint(m_hWnd, &m_ps); }
	~CPaintDC() { ::EndPaint(m_hWnd, &m_ps); }
private:
	HWND m_hWnd;
	PAINTSTRUCT m_ps{};
};
