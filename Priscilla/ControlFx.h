#pragma once

#include "WindowFx.h"

//------------------------------------------------
// Common controls
//------------------------------------------------

class CControlFx : public CWindowImpl<CControlFx, CWnd>
{
public:
	BOOL SubclassWindow(HWND hWnd)
	{
		if (!CWindowImpl::SubclassWindow(hWnd)) { return FALSE; }
		PreSubclassWindow();
		return TRUE;
	}

protected:
	virtual void PreSubclassWindow() {}
	virtual void DrawItem(LPDRAWITEMSTRUCT) {}
	virtual void MeasureItem(LPMEASUREITEMSTRUCT) {}
	void OnKeyDown(UINT, UINT, UINT) { DefWindowProc(); }
	void OnPaint() { DefWindowProc(); }
	HBRUSH OnCtlColor(CDC*, CWnd*, UINT) { return (HBRUSH)DefWindowProc(); }
	BOOL ProcessWindowMessage(HWND, UINT msg, WPARAM wp, LPARAM lp, LRESULT& result, DWORD = 0) override
	{
		switch (msg)
		{
		case OCM_DRAWITEM:
			DrawItem((LPDRAWITEMSTRUCT)lp);
			result = TRUE;
			return TRUE;
		case OCM_MEASUREITEM:
			MeasureItem((LPMEASUREITEMSTRUCT)lp);
			result = TRUE;
			return TRUE;
		case WM_DRAWITEM: // List view header
			result = ::SendMessage(((LPDRAWITEMSTRUCT)lp)->hwndItem, OCM_DRAWITEM, wp, lp);
			return result != FALSE;
		}
		return FALSE;
	}
};

typedef CControlFx CButton;
typedef CControlFx CStatic;

class CEdit : public CControlFx
{
public:
	void GetRect(LPRECT rect) { SendMessage(EM_GETRECT, 0, (LPARAM)rect); }
	void SetRect(LPCRECT rect) { SendMessage(EM_SETRECT, 0, (LPARAM)rect); }
	void SetMargins(UINT left, UINT right) { SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(left, right)); }
};

class CScrollBar : public CWindow
{
public:
	explicit CScrollBar(HWND hWnd) : CWindow(hWnd) {}
	// A trackbar already moved its thumb before sending WM_HSCROLL.
	int GetScrollPos() { return CWindow::GetScrollPos(SB_CTL); }
	void SetScrollPos(int pos) { CWindow::SetScrollPos(SB_CTL, pos); }
};

class CSliderCtrl : public CControlFx
{
public:
	void SetRange(int minPos, int maxPos, BOOL redraw = TRUE) { SendMessage(TBM_SETRANGE, redraw, MAKELPARAM(minPos, maxPos)); }
	void SetPos(int pos) { SendMessage(TBM_SETPOS, TRUE, pos); }
	int GetPos() { return (int)SendMessage(TBM_GETPOS); }
};

class CComboBox : public CControlFx
{
public:
	int GetCount() { return (int)SendMessage(CB_GETCOUNT); }
	int GetCurSel() { return (int)SendMessage(CB_GETCURSEL); }
	int SetCurSel(int index) { return (int)SendMessage(CB_SETCURSEL, index); }
	void ResetContent() { SendMessage(CB_RESETCONTENT); }
	int AddString(LPCTSTR text) { return (int)SendMessage(CB_ADDSTRING, 0, (LPARAM)text); }
	int FindStringExact(int index, LPCTSTR text) { return (int)SendMessage(CB_FINDSTRINGEXACT, index, (LPARAM)text); }
	int GetItemHeight(int index) { return (int)SendMessage(CB_GETITEMHEIGHT, index); }
	void SetItemHeight(int index, UINT height) { SendMessage(CB_SETITEMHEIGHT, index, height); }
	int GetLBText(int index, CString& text)
	{
		int length = (int)SendMessage(CB_GETLBTEXTLEN, index);
		if (length == CB_ERR) { text.Empty(); return CB_ERR; }
		length = (int)SendMessage(CB_GETLBTEXT, index, (LPARAM)text.GetBuffer(length + 1));
		text.ReleaseBuffer(length == CB_ERR ? 0 : length);
		return length;
	}
};

class CHeaderCtrl : public CControlFx
{
public:
	int GetItemCount() const { return Header_GetItemCount(m_hWnd); }
	BOOL GetItem(int index, HDITEM* item) { return Header_GetItem(m_hWnd, index, item); }
	BOOL SetItem(int index, HDITEM* item) { return Header_SetItem(m_hWnd, index, item); }
};

class CImageList
{
public:
	HIMAGELIST m_hImageList = NULL;
	CImageList() = default;
	CImageList(const CImageList&) = delete;
	CImageList& operator=(const CImageList&) = delete;
	~CImageList() { if (m_hImageList) { ImageList_Destroy(m_hImageList); } }
	BOOL Create(int cx, int cy, UINT flags, int initial, int grow)
	{
		m_hImageList = ImageList_Create(cx, cy, flags, initial, grow);
		return m_hImageList != NULL;
	}
	int Add(HICON icon) { return ImageList_AddIcon(m_hImageList, icon); }
};

class CListCtrl : public CControlFx
{
public:
	void SetImageList(CImageList* list, int type)
	{
		ModifyStyle(0, LVS_SHAREIMAGELISTS);
		ListView_SetImageList(m_hWnd, list->m_hImageList, type);
	}
	int GetItemCount() const { return ListView_GetItemCount(m_hWnd); }
	BOOL DeleteColumn(int column) { return ListView_DeleteColumn(m_hWnd, column); }
	BOOL DeleteAllItems() { return ListView_DeleteAllItems(m_hWnd); }
	BOOL SetBkColor(COLORREF color) { return ListView_SetBkColor(m_hWnd, color); }
	BOOL SetBkImage(LPTSTR url)
	{
		LVBKIMAGE image = {};
		image.ulFlags = LVBKIF_SOURCE_URL;
		image.pszImage = url;
		return ListView_SetBkImage(m_hWnd, &image);
	}
	BOOL SetBkImage(HBITMAP bitmap)
	{
		// The list view takes ownership of the bitmap on success.
		LVBKIMAGE image = {};
		image.ulFlags = LVBKIF_SOURCE_HBITMAP;
		image.hbm = (HBITMAP)::CopyImage(bitmap, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
		if (!image.hbm) { return FALSE; }
		if (ListView_SetBkImage(m_hWnd, &image)) { return TRUE; }
		::DeleteObject(image.hbm);
		return FALSE;
	}
	int InsertColumn(int index, LPCTSTR text, int format, int width, int subItem)
	{
		LVCOLUMN column = { LVCF_TEXT | LVCF_FMT | LVCF_WIDTH | LVCF_SUBITEM, format, width, (LPTSTR)text, 0, subItem };
		return ListView_InsertColumn(m_hWnd, index, &column);
	}
	int InsertItem(int index, LPCTSTR text, int image)
	{
		LVITEM item = { LVIF_TEXT | LVIF_IMAGE, index, 0, 0, 0, (LPTSTR)text, 0, image };
		return ListView_InsertItem(m_hWnd, &item);
	}
	BOOL SetItem(int index, int subItem, UINT mask, LPCTSTR text, int image, UINT state, UINT stateMask, LPARAM param, int indent)
	{
		LVITEM item = { mask, index, subItem, state, stateMask, (LPTSTR)text, 0, image, param, indent };
		return ListView_SetItem(m_hWnd, &item);
	}
	void SetItemText(int index, int subItem, LPCTSTR text) { ListView_SetItemText(m_hWnd, index, subItem, (LPTSTR)text); }
};

//------------------------------------------------
// TTF_SUBCLASS relays the mouse messages for us.
//------------------------------------------------

class CToolTipCtrl : public CWnd
{
public:
	BOOL Create(CWnd* parent, DWORD style)
	{
		m_hWnd = ::CreateWindowEx(WS_EX_TOPMOST, TOOLTIPS_CLASS, NULL, WS_POPUP | style,
			CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, parent->m_hWnd, NULL, _AtlBaseModule.GetModuleInstance(), NULL);
		return m_hWnd != NULL;
	}
	void Activate(BOOL active) { SendMessage(TTM_ACTIVATE, active); }
	void SetDelayTime(DWORD type, int time) { SendMessage(TTM_SETDELAYTIME, type, time); }
	int GetToolCount() { return (int)SendMessage(TTM_GETTOOLCOUNT); }
	void AddTool(CWnd* wnd, LPCTSTR text, LPCRECT rect, UINT id)
	{
		TOOLINFO info = { sizeof(info), TTF_SUBCLASS, wnd->m_hWnd, id, *rect };
		m_Text = text;
		info.lpszText = (LPTSTR)m_Text.GetString();
		SendMessage(TTM_ADDTOOL, 0, (LPARAM)&info);
	}
	void UpdateTipText(LPCTSTR text, CWnd* wnd, UINT id)
	{
		TOOLINFO info = { sizeof(info), TTF_SUBCLASS, wnd->m_hWnd, id };
		m_Text = text;
		info.lpszText = (LPTSTR)m_Text.GetString();
		SendMessage(TTM_UPDATETIPTEXT, 0, (LPARAM)&info);
	}
	void DelTool(CWnd* wnd, UINT id)
	{
		TOOLINFO info = { sizeof(info), TTF_SUBCLASS, wnd->m_hWnd, id };
		SendMessage(TTM_DELTOOL, 0, (LPARAM)&info);
	}
private:
	CString m_Text;
};
