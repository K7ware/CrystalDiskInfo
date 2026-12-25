#pragma once

#include <atlwin.h>
#include <atltypes.h>
#include <commctrl.h>
#include "GdiFx.h"

#pragma comment(lib, "comctl32.lib")

//------------------------------------------------
// Menus belong to the window, including all submenus.
//------------------------------------------------

class CMenu
{
public:
	CMenu(HMENU menu = NULL) : m_hMenu(menu) {}
	void Attach(HMENU menu) { m_hMenu = menu; }
	void Detach() { m_hMenu = NULL; }
	HMENU GetSafeHmenu() const { return m_hMenu; }
	CMenu GetSubMenu(int index) const { return ::GetSubMenu(m_hMenu, index); }
	CMenu* operator->() { return this; }
	UINT GetMenuState(UINT id, UINT flags) { return ::GetMenuState(m_hMenu, id, flags); }
	BOOL EnableMenuItem(UINT id, UINT flags) { return ::EnableMenuItem(m_hMenu, id, flags); }
	DWORD CheckMenuItem(UINT id, UINT flags) { return ::CheckMenuItem(m_hMenu, id, flags); }
	BOOL CheckMenuRadioItem(UINT first, UINT last, UINT id, UINT flags) { return ::CheckMenuRadioItem(m_hMenu, first, last, id, flags); }
	BOOL ModifyMenu(UINT id, UINT flags, UINT_PTR newId, LPCTSTR text) { return ::ModifyMenu(m_hMenu, id, flags, newId, text); }
	BOOL AppendMenu(UINT flags, UINT_PTR id = 0, LPCTSTR text = NULL) { return ::AppendMenu(m_hMenu, flags, id, text); }
	BOOL InsertMenuItem(UINT pos, MENUITEMINFO* item, BOOL byPosition = TRUE) { return ::InsertMenuItem(m_hMenu, pos, byPosition, item); }
	BOOL RemoveMenu(UINT id, UINT flags) { return ::RemoveMenu(m_hMenu, id, flags); }
private:
	HMENU m_hMenu;
};

class CWnd : public CWindow
{
public:
	CWnd(HWND hWnd = NULL) : CWindow(hWnd) {}
	HWND GetSafeHwnd() const { return m_hWnd; }
	BOOL SetForegroundWindow() { return ::SetForegroundWindow(m_hWnd); }
	CMenu* GetMenu()
	{
		m_Menu.Attach(CWindow::GetMenu());
		return &m_Menu;
	}
	BOOL SetMenu(CMenu* menu) { return CWindow::SetMenu(menu ? menu->GetSafeHmenu() : NULL); }
	void SetFont(CFont* font, BOOL redraw = TRUE) { CWindow::SetFont(*font, redraw); }
private:
	CMenu m_Menu;
};

class CWaitCursor
{
public:
	CWaitCursor() : m_Cursor(::SetCursor(::LoadCursor(NULL, IDC_WAIT))) {}
	~CWaitCursor() { ::SetCursor(m_Cursor); }
private:
	HCURSOR m_Cursor;
};

//------------------------------------------------
// Keep the existing handler signatures and the maps in the .cpp files.
// Dispatch directly through ATL's CMessageMap, without a runtime class table.
//------------------------------------------------

#define afx_msg
#define DECLARE_MESSAGE_MAP() \
	BOOL ProcessWindowMessage(HWND, UINT, WPARAM, LPARAM, LRESULT&, DWORD = 0) override;
#define BEGIN_MESSAGE_MAP(type, base) \
	BOOL type::ProcessWindowMessage(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, LRESULT& lResult, DWORD dwMsgMapID) \
	{ \
		typedef base BaseClass; \
		lResult = 0;
#define END_MESSAGE_MAP() \
		return BaseClass::ProcessWindowMessage(hWnd, uMsg, wParam, lParam, lResult, dwMsgMapID); \
	}
#define ON_COMMAND(id, fn) \
	if (uMsg == WM_COMMAND && LOWORD(wParam) == (id) && (!lParam || HIWORD(wParam) == 0)) { (this->*fn)(); return TRUE; }
#define ON_BN_CLICKED(id, fn) ON_COMMAND(id, fn)
#define ON_CBN_SELCHANGE(id, fn) \
	if (uMsg == WM_COMMAND && LOWORD(wParam) == (id) && HIWORD(wParam) == CBN_SELCHANGE) { (this->*fn)(); return TRUE; }
#define ON_MESSAGE(msg, fn) \
	if (uMsg == (msg)) { lResult = (this->*fn)(wParam, lParam); return TRUE; }
#define ON_REGISTERED_MESSAGE(msg, fn) \
	if (uMsg == (msg) && uMsg != WM_NULL) { lResult = fn(wParam, lParam); return TRUE; }
#define ON_WM_TIMER() if (uMsg == WM_TIMER) { OnTimer(wParam); return TRUE; }
#define ON_WM_PAINT() if (uMsg == WM_PAINT) { OnPaint(); return TRUE; }
#define ON_WM_SIZE() if (uMsg == WM_SIZE) { OnSize((UINT)wParam, LOWORD(lParam), HIWORD(lParam)); return TRUE; }
#define ON_WM_SHOWWINDOW() if (uMsg == WM_SHOWWINDOW) { OnShowWindow((BOOL)wParam, (UINT)lParam); return FALSE; }
#define ON_WM_WINDOWPOSCHANGING() if (uMsg == WM_WINDOWPOSCHANGING) { OnWindowPosChanging((WINDOWPOS*)lParam); return FALSE; }
#define ON_WM_GETMINMAXINFO() if (uMsg == WM_GETMINMAXINFO) { OnGetMinMaxInfo((MINMAXINFO*)lParam); return TRUE; }
#define ON_WM_ERASEBKGND() if (uMsg == WM_ERASEBKGND) { CDC dc((HDC)wParam); lResult = OnEraseBkgnd(&dc); return lResult != 0; }
#define ON_WM_HSCROLL() \
	if (uMsg == WM_HSCROLL && lParam) { CScrollBar bar((HWND)lParam); OnHScroll(LOWORD(wParam), HIWORD(wParam), &bar); return TRUE; }
#define ON_WM_CTLCOLOR() \
	if (uMsg >= WM_CTLCOLORMSGBOX && uMsg <= WM_CTLCOLORSTATIC) { CDC dc((HDC)wParam); CWnd wnd((HWND)lParam); \
		lResult = (LRESULT)OnCtlColor(&dc, &wnd, uMsg - WM_CTLCOLORMSGBOX); if (lResult) return TRUE; }
#define ON_WM_CTLCOLOR_REFLECT() \
	if (uMsg >= OCM__BASE + WM_CTLCOLORMSGBOX && uMsg <= OCM__BASE + WM_CTLCOLORSTATIC) { CDC dc((HDC)wParam); \
		lResult = (LRESULT)CtlColor(&dc, uMsg - OCM__BASE - WM_CTLCOLORMSGBOX); return TRUE; }
#define ON_NOTIFY_REFLECT(codeId, fn) \
	if (uMsg == OCM_NOTIFY && ((NMHDR*)lParam)->code == (codeId)) { (this->*fn)((NMHDR*)lParam, &lResult); return TRUE; }
#define ON_CONTROL_REFLECT(code, fn) if (uMsg == OCM_COMMAND && HIWORD(wParam) == (code)) { fn(); return TRUE; }
#define ON_WM_MOUSEMOVE() if (uMsg == WM_MOUSEMOVE) { OnMouseMove((UINT)wParam, CPoint(lParam)); return FALSE; }
#define ON_WM_MOUSEHOVER() if (uMsg == WM_MOUSEHOVER) { OnMouseHover((UINT)wParam, CPoint(lParam)); return FALSE; }
#define ON_WM_MOUSELEAVE() if (uMsg == WM_MOUSELEAVE) { OnMouseLeave(); return FALSE; }
#define ON_WM_KILLFOCUS() if (uMsg == WM_KILLFOCUS) { OnKillfocus(); return FALSE; }
#define ON_WM_SETFOCUS() if (uMsg == WM_SETFOCUS) { OnSetfocus(); return FALSE; }
#define ON_WM_SETCURSOR() \
	if (uMsg == WM_SETCURSOR) { CWnd wnd((HWND)wParam); lResult = OnSetCursor(&wnd, LOWORD(lParam), HIWORD(lParam)); return lResult != 0; }
#define ON_WM_KEYDOWN() if (uMsg == WM_KEYDOWN) { OnKeyDown((UINT)wParam, LOWORD(lParam), HIWORD(lParam)); return TRUE; }

//------------------------------------------------
// Dialog controls and text
//------------------------------------------------

struct CDataExchange
{
	HWND hWnd;
	BOOL bSave;
};

template <class T>
void DDX_Control(CDataExchange* pDX, int id, T& control)
{
	if (!pDX->bSave && !control.m_hWnd)
	{
		HWND hWnd = ::GetDlgItem(pDX->hWnd, id);
		if (hWnd) { control.SubclassWindow(hWnd); }
	}
}

inline void DDX_Text(CDataExchange* pDX, int id, CString& text)
{
	CWindow wnd(::GetDlgItem(pDX->hWnd, id));
	if (!wnd.m_hWnd) { return; }
	if (pDX->bSave) { wnd.GetWindowText(text); }
	else { wnd.SetWindowText(text); }
}

class CDialog : public CDialogImpl<CDialog, CWnd>
{
public:
	CDialog(UINT id, CWnd* parent) : IDD(id), m_Parent(parent) {}
	virtual ~CDialog() {}
	UINT IDD;

	INT_PTR DoModal()
	{
		// DialogBox runs the message loop, including the modeless settings windows.
		HHOOK hook = ::SetWindowsHookEx(WH_MSGFILTER, MessageFilter, NULL, ::GetCurrentThreadId());
		INT_PTR result = CDialogImpl::DoModal(m_Parent ? m_Parent->m_hWnd : NULL);
		if (hook) { ::UnhookWindowsHookEx(hook); }
		return result;
	}
	BOOL Create(UINT id, CWnd* parent)
	{
		IDD = id;
		return CDialogImpl::Create(parent ? parent->m_hWnd : NULL) != NULL;
	}
	void UpdateData(BOOL save = TRUE)
	{
		CDataExchange dx = { m_hWnd, save };
		DoDataExchange(&dx);
	}

protected:
	virtual void DoDataExchange(CDataExchange*) {}
	virtual BOOL OnInitDialog() { UpdateData(FALSE); return TRUE; }
	virtual void OnOK() { EndDialog(IDOK); }
	virtual void OnCancel() { EndDialog(IDCANCEL); }
	virtual void PostNcDestroy() {}
	BOOL m_bModelessDlg = FALSE;
	virtual BOOL PreTranslateMessage(MSG* msg) { return m_bModelessDlg && IsDialogMessage(msg); }
	virtual BOOL OnCommand(WPARAM wParam, LPARAM)
	{
		if (LOWORD(wParam) == IDOK) { OnOK(); return TRUE; }
		if (LOWORD(wParam) == IDCANCEL) { OnCancel(); return TRUE; }
		return FALSE;
	}
	void OnFinalMessage(HWND) override { PostNcDestroy(); }
	BOOL ProcessWindowMessage(HWND, UINT msg, WPARAM wp, LPARAM lp, LRESULT& result, DWORD = 0) override
	{
		switch (msg)
		{
		case WM_INITDIALOG:
			::SetProp(m_hWnd, _T("Priscilla.Dialog"), this);
			result = OnInitDialog();
			return TRUE;
		case WM_NCDESTROY:
			::RemoveProp(m_hWnd, _T("Priscilla.Dialog"));
			return FALSE;
		case WM_CLOSE:
			OnCancel();
			return TRUE;
		case WM_COMMAND:
			if (lp && HIWORD(wp) == EN_CHANGE) { ::SendMessage((HWND)lp, OCM_COMMAND, wp, lp); }
			return OnCommand(wp, lp);
		case WM_DRAWITEM:
		case WM_MEASUREITEM:
		case WM_NOTIFY:
		case WM_CTLCOLOREDIT:
		case WM_CTLCOLORSTATIC:
			{
				BOOL handled = TRUE;
				result = ReflectNotifications(msg, wp, lp, handled);
				return handled && (msg == WM_NOTIFY || result != 0);
			}
		}
		return FALSE;
	}

private:
	CWnd* m_Parent;
	static LRESULT CALLBACK MessageFilter(int code, WPARAM wp, LPARAM lp)
	{
		if (code == MSGF_DIALOGBOX)
		{
			MSG* msg = (MSG*)lp;
			if (msg->message >= WM_KEYFIRST && msg->message <= WM_KEYLAST)
			{
				HWND root = ::GetAncestor(msg->hwnd, GA_ROOT);
				CDialog* dlg = (CDialog*)::GetProp(root, _T("Priscilla.Dialog"));
				if (dlg && dlg->PreTranslateMessage(msg)) { return TRUE; }
			}
		}
		return ::CallNextHookEx(NULL, code, wp, lp);
	}
};
