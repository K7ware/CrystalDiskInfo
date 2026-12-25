/*---------------------------------------------------------------------------*/
//       Author : hiyohiyo
//         Mail : hiyohiyo@crystalmark.info
//          Web : https://crystalmark.info/
//      License : MIT License
/*---------------------------------------------------------------------------*/

#include "stdafx.h"
#include "resource.h"
#include "DHtmlDialogEx.h"

#include "OsInfoFx.h"

#include <Shlwapi.h>

_ATL_FUNC_INFO CDHtmlDialogEx::m_DocumentCompleteInfo = { CC_STDCALL, VT_EMPTY, 2, { VT_DISPATCH, VT_VARIANT | VT_BYREF } };
_ATL_FUNC_INFO CDHtmlDialogEx::m_ClickInfo = { CC_STDCALL, VT_BOOL, 1, { VT_DISPATCH } };

CDHtmlDialogEx::CDHtmlDialogEx(UINT dlgResouce, UINT /*dlgHtml*/, CWnd* pParent)
				:CDialog(dlgResouce, pParent)
{
	m_bShowWindow = FALSE;
	m_bModelessDlg = FALSE;
	m_ParentWnd = NULL;
	m_DlgWnd = NULL;
	m_MenuId = 0;
	m_hAccelerator = NULL;
	m_Ini[0] = '\0';

	m_ZoomRatio = 1.0;
	m_ZoomType = ZoomTypeAuto;
}

CDHtmlDialogEx::~CDHtmlDialogEx()
{
	if (m_Document) { CDocumentEvents::DispEventUnadvise(m_Document); }
	if (m_pBrowserApp) { CBrowserEvents::DispEventUnadvise(m_pBrowserApp); }
}

BOOL CDHtmlDialogEx::OnInitDialog()
{
	CRect rect;
	GetClientRect(&rect);
	if (!m_Browser.Create(m_hWnd, rect, L"Shell.Explorer.2", WS_CHILD | WS_VISIBLE | WS_TABSTOP)
	|| FAILED(m_Browser.QueryControl(&m_pBrowserApp)) || !m_pBrowserApp
	|| FAILED(CBrowserEvents::DispEventAdvise(m_pBrowserApp)))
	{
		DebugPrint(_T("WebBrowser initialization failed"));
		m_pBrowserApp.Release();
		PostMessage(WM_CLOSE);
		return FALSE;
	}

	CComPtr<IAxWinAmbientDispatch> host;
	if (SUCCEEDED(m_Browser.QueryHost(&host)))
	{
		host->put_OptionKeyPath(CComBSTR(L"Software"));
		host->put_AllowContextMenu(VARIANT_FALSE);
		host->put_DocHostFlags(DOCHOSTUIFLAG_NO3DBORDER | DOCHOSTUIFLAG_SCROLL_NO | DOCHOSTUIFLAG_DIALOG | DOCHOSTUIFLAG_THEME);
	}

	m_hAccelerator = ::LoadAccelerators(_AtlBaseModule.GetModuleInstance(),
		                                MAKEINTRESOURCE(IDR_ACCELERATOR));
	return TRUE;
}

BEGIN_MESSAGE_MAP(CDHtmlDialogEx, CDialog)
	ON_WM_SIZE()
	ON_WM_TIMER()
END_MESSAGE_MAP()

BEGIN_DHTML_EVENT_MAP(CDHtmlDialogEx)
END_DHTML_EVENT_MAP()

BOOL CDHtmlDialogEx::PreTranslateMessage(MSG* pMsg) 
{
	if(m_hAccelerator != NULL)
	{
		if(::TranslateAccelerator(m_hWnd, m_hAccelerator, pMsg) != 0)
		{
			return TRUE;
		}
	}

	if (m_Browser.IsWindow() && m_Browser.SendMessage(WM_FORWARDMSG, 0, (LPARAM)pMsg)) { return TRUE; }
	return CDialog::PreTranslateMessage(pMsg);
}

void CDHtmlDialogEx::OnSize(UINT nType, int cx, int cy)
{
	if (m_Browser.IsWindow() && nType != SIZE_MINIMIZED) { m_Browser.MoveWindow(0, 0, cx, cy); }
}

void __stdcall CDHtmlDialogEx::OnDocumentComplete(IDispatch* disp, VARIANT* url)
{
	if (!m_pBrowserApp.IsEqualObject(disp) || !url || url->vt != VT_BSTR) { return; }
	CString cstr = url->bstrVal;
	if (cstr.Find(_T("html")) == -1 && cstr.Find(_T("dlg")) == -1) { return; }

	CComPtr<IDispatch> document;
	if (FAILED(m_pBrowserApp->get_Document(&document)) || !document) { return; }
	// A link to an anchor on the current page also fires DocumentComplete.
	if (m_Document.IsEqualObject(document)) { return; }
	if (m_Document)
	{
		CDocumentEvents::DispEventUnadvise(m_Document);
		m_Document.Release();
	}
	if (FAILED(document.QueryInterface(&m_Document))) { return; }
	if (FAILED(CDocumentEvents::DispEventAdvise(m_Document))) { m_Document.Release(); return; }
	DebugPrint(_T("OnDocumentComplete"));
	InitDialogComplete();
}

VARIANT_BOOL __stdcall CDHtmlDialogEx::OnClick(IHTMLEventObj* event)
{
	CComPtr<IHTMLElement> element;
	if (!event || !ClickCheck() || FAILED(event->get_srcElement(&element))) { return VARIANT_TRUE; }
	while (element)
	{
		CComBSTR id;
		if (SUCCEEDED(element->get_id(&id)) && id.Length() && OnHtmlClick(id, element) != DISP_E_MEMBERNOTFOUND) { break; }
		CComPtr<IHTMLElement> parent;
		element->get_parentElement(&parent);
		element = parent;
	}
	return VARIANT_TRUE;
}

HRESULT CDHtmlDialogEx::GetDHtmlDocument(IHTMLDocument2** document)
{
	return m_Document ? m_Document.CopyTo(document) : E_PENDING;
}

HRESULT CDHtmlDialogEx::GetElement(LPCTSTR id, IHTMLElement** element)
{
	CComQIPtr<IHTMLDocument3> doc(m_Document);
	return doc ? doc->getElementById(CComBSTR(id), element) : E_PENDING;
}

void CDHtmlDialogEx::DDX_DHtml_ElementInnerText(CDataExchange* pDX, LPCTSTR id, CString& text)
{
	CComPtr<IHTMLElement> element;
	if (FAILED(GetElement(id, &element)) || !element) { return; }
	CComBSTR value;
	if (!pDX->bSave) { element->put_innerText(CComBSTR(text)); }
	else if (SUCCEEDED(element->get_innerText(&value))) { text = value; }
}

void CDHtmlDialogEx::DDX_DHtml_ElementInnerHtml(CDataExchange* pDX, LPCTSTR id, CString& html)
{
	CComPtr<IHTMLElement> element;
	if (FAILED(GetElement(id, &element)) || !element) { return; }
	CComBSTR value;
	if (!pDX->bSave) { element->put_innerHTML(CComBSTR(html)); }
	else if (SUCCEEDED(element->get_innerHTML(&value))) { html = value; }
}

void CDHtmlDialogEx::DDX_DHtml_SelectValue(CDataExchange* pDX, LPCTSTR id, CString& text)
{
	CComPtr<IHTMLElement> element;
	GetElement(id, &element);
	CComQIPtr<IHTMLSelectElement> select(element);
	if (!select) { return; }
	CComBSTR value;
	if (!pDX->bSave) { select->put_value(CComBSTR(text)); }
	else if (SUCCEEDED(select->get_value(&value))) { text = value; }
}

void CDHtmlDialogEx::DDX_DHtml_SelectIndex(CDataExchange* pDX, LPCTSTR id, long& index)
{
	CComPtr<IHTMLElement> element;
	GetElement(id, &element);
	CComQIPtr<IHTMLSelectElement> select(element);
	if (!select) { return; }
	if (!pDX->bSave) { select->put_selectedIndex(index); }
	else { select->get_selectedIndex(&index); }
}

void CDHtmlDialogEx::InitDialogComplete()
{
	DebugPrint(_T("InitDialogComplete"));
	UpdateData(FALSE);
	m_bShowWindow = TRUE;
	ShowWindow(SW_SHOW);
	DebugPrint(_T("InitDialogComplete - once"));
}

double CDHtmlDialogEx::GetZoomRatio()
{
	return m_ZoomRatio;
}

#ifndef DOCHOSTUIFLAG_DPI_AWARE
#define DOCHOSTUIFLAG_DPI_AWARE 0x40000000
#endif

void CDHtmlDialogEx::EnableDpiAware()
{
	if(GetIeVersion() >= 800)
	{
		CComPtr<IAxWinAmbientDispatch> host;
		DWORD flags;
		if (m_pBrowserApp && SUCCEEDED(m_Browser.QueryHost(&host)) && SUCCEEDED(host->get_DocHostFlags(&flags)))
		{
			host->put_DocHostFlags(flags | DOCHOSTUIFLAG_DPI_AWARE);
		}
	}
}

DWORD CDHtmlDialogEx::ChangeZoomType(DWORD zoomType)
{
	if(GetIeVersion() < 800)
	{
		return (DWORD)-1;
	}

	DWORD current;
	VARIANT zoom;
	VariantInit(&zoom);
	zoom.vt	= VT_I4;
	m_pBrowserApp->ExecWB(OLECMDID_OPTICAL_ZOOM, OLECMDEXECOPT_DODEFAULT, NULL, &zoom);
	current = zoom.lVal;

	if(zoomType == ZoomTypeAuto)
	{
		if(current >= 200)
		{
			zoomType = ZoomType200;
		}
		else if(current >= 150)
		{
			zoomType = ZoomType150;
		}
		else if(current >= 125)
		{
			zoomType = ZoomType125;
		}
		else
		{
			zoomType = ZoomType100;
		}
	}

	// Force reset Zoom value
	zoom.lVal = 10;
	m_pBrowserApp->ExecWB(OLECMDID_OPTICAL_ZOOM, OLECMDEXECOPT_DODEFAULT, &zoom, NULL);
	zoom.lVal = zoomType;
	m_pBrowserApp->ExecWB(OLECMDID_OPTICAL_ZOOM, OLECMDEXECOPT_DODEFAULT, &zoom, NULL);

	m_ZoomRatio = zoomType / 100.0;

	VariantClear(&zoom);

	return zoomType;
}

void CDHtmlDialogEx::InitDialogEx(DWORD sizeX, DWORD sizeY, CString dialogPath)
{
	if (!m_pBrowserApp) { return; }

// ReSize Dialog
	SetClientRect((DWORD)(sizeX * m_ZoomRatio), (DWORD)(sizeY * m_ZoomRatio));
	CenterWindow();

// Navigate
	TCHAR url[MAX_PATH * 3];
	DWORD length = MAX_PATH * 3;
	CComVariant flags((long)navNoHistory);
	if (FAILED(UrlCreateFromPath(dialogPath, url, &length, NULL))
	|| FAILED(m_pBrowserApp->Navigate(CComBSTR(url), &flags, NULL, NULL, NULL)))
	{
		PostMessage(WM_CLOSE);
	}

//	DebugPrint(_T("SetTimer(TIMER_INIT_DHTML_DIALOG,"));
//	SetTimer(TIMER_INIT_DHTML_DIALOG, 100, 0);
}

// 2008/1/19 //
void CDHtmlDialogEx::SetClientRect(DWORD sizeX, DWORD sizeY, DWORD menuLine)
{
	RECT rc{};
	RECT clientRc;
	rc.left = 0;
	rc.top = 0;
	rc.right = sizeX;
	rc.bottom = sizeY;

	GetClientRect(&clientRc);
	if(clientRc.bottom - clientRc.top == sizeY && clientRc.right - clientRc.left == sizeX)
	{
		return;
	}

	WINDOWINFO wi = {0};
	wi.cbSize = sizeof(WINDOWINFO);
	::GetWindowInfo(m_hWnd, &wi);

// 0x94CE004C

	AdjustWindowRect(&rc, wi.dwStyle, TRUE);
	SetWindowPos(HWND_TOP, -1, -1,
		rc.right - rc.left,
		rc.bottom - rc.top + GetSystemMetrics(SM_CYMENU) * menuLine,
		SWP_NOMOVE);

	GetClientRect(&clientRc);
	if(clientRc.bottom - clientRc.top != sizeY)
	{
		SetWindowPos(HWND_TOP, -1, -1,
			rc.right - rc.left,
			rc.bottom - rc.top + GetSystemMetrics(SM_CYMENU) * menuLine + sizeY - (clientRc.bottom - clientRc.top), SWP_NOMOVE);	
	}
}

BOOL CDHtmlDialogEx::Create(UINT nIDTemplate, CWnd* pDlgWnd, UINT menuId, CWnd* pParentWnd)
{
	m_bModelessDlg = TRUE;
	m_ParentWnd = pParentWnd;
	m_DlgWnd = pDlgWnd;
	m_MenuId = menuId;

	if(m_MenuId != 0 && m_ParentWnd != NULL)
	{
		CMenu *menu = m_ParentWnd->GetMenu();
		menu->EnableMenuItem(m_MenuId, MF_GRAYED);
		m_ParentWnd->SetMenu(menu);
		m_ParentWnd->DrawMenuBar();
	}

	return CDialog::Create(nIDTemplate, pParentWnd);
}

void CDHtmlDialogEx::OnCancel() 
{
	if(m_bModelessDlg)
	{
		if(m_MenuId != 0 && m_ParentWnd != NULL)
		{
			CMenu *menu = m_ParentWnd->GetMenu();
			menu->EnableMenuItem(m_MenuId, MF_ENABLED);
			m_ParentWnd->SetMenu(menu);
			m_ParentWnd->DrawMenuBar();
		}
		CWnd::DestroyWindow();
	}
	else
	{
		CDialog::OnCancel();
	}
}

void CDHtmlDialogEx::PostNcDestroy()
{
	if(m_bModelessDlg)
	{
		m_DlgWnd = NULL;
		delete this;
	}
}

void CDHtmlDialogEx::OnOK()
{
}

void CDHtmlDialogEx::ShowWindowEx(int nCmdShow)
{
	m_bShowWindow = TRUE;
	ShowWindow(nCmdShow);
	SetForegroundWindow();
}

void CDHtmlDialogEx::SetElementPropertyEx(LPCTSTR szElementId, DISPID dispid, CString className)
{
	CComPtr<IHTMLElement> spdispElem;

	GetElement(szElementId, &spdispElem);
	CComVariant v(className);

	if(spdispElem)
	{
		DISPPARAMS dispparams = {NULL, NULL, 1, 1};
		dispparams.rgvarg = &v;
		DISPID dispidPut = DISPID_PROPERTYPUT;
		dispparams.rgdispidNamedArgs = &dispidPut;

		spdispElem->Invoke(dispid, IID_NULL,
				LOCALE_USER_DEFAULT, DISPATCH_PROPERTYPUT,
				&dispparams, NULL, NULL, NULL);
	}
}

void CDHtmlDialogEx::SetElementOuterHtmlEx(LPCTSTR szElementId, CString outerHtml)
{
	CComPtr<IHTMLElement> sphtmlElem;
	GetElement(szElementId, &sphtmlElem);
	if(sphtmlElem)
	{
		sphtmlElem->put_outerHTML(CComBSTR(outerHtml));
	}
}

void CDHtmlDialogEx::SetElementInnerHtmlEx(LPCTSTR szElementId, CString innerHtml)
{
	CComPtr<IHTMLElement> sphtmlElem;
	GetElement(szElementId, &sphtmlElem);
	if(sphtmlElem)
	{
		sphtmlElem->put_innerHTML(CComBSTR(innerHtml));
	}
}

INT CDHtmlDialogEx::CallScript(CString function, CString argument)
{
	CComPtr<IHTMLDocument2> pDocument;
	HRESULT hr = GetDHtmlDocument(&pDocument);
	if(FAILED(hr) || !pDocument) { return 0; }

	CComPtr<IDispatch> script;
	hr = pDocument->get_Script(&script);
	if(FAILED(hr) || !script) { return 0; }

	CComBSTR name = CComBSTR(function);

	DISPID dispid;
	hr = script->GetIDsOfNames(
			IID_NULL,
			&name,
			1,
			LOCALE_SYSTEM_DEFAULT,
			&dispid);
	if(FAILED(hr)) { DebugPrint(_T("CallScript - script->GetIDsOfNames")); return 0; }

	CComVariant arg1 = CComVariant(argument);
	DISPPARAMS params = {&arg1, NULL, 1, 0};

	VARIANT ret;
	VariantInit(&ret);

	hr = script->Invoke(
			dispid,
			IID_NULL,
			LOCALE_SYSTEM_DEFAULT,
			DISPATCH_METHOD,
			&params,
			&ret,
			NULL,
			NULL);
	if(hr != S_OK){DebugPrint(_T("CallScript - script->Invoke"));}

	INT result = 0;

	if(ret.vt == VT_I4)
	{
		result = ret.intVal;
	}
	VariantClear(&ret);

	return result;
}

CString CDHtmlDialogEx::i18n(CString section, CString key, BOOL inEnglish)
{
	TCHAR str[256];
	CString cstr;

	if(inEnglish)
	{
		GetPrivateProfileStringFx(section, key, _T(""), str, 256, m_DefaultLangPath);
		cstr = str;
	}
	else
	{
		GetPrivateProfileStringFx(section, key, _T(""), str, 256, m_CurrentLangPath);
		cstr = str;
		if(cstr.IsEmpty())
		{
			GetPrivateProfileStringFx(section, key, _T(""), str, 256, m_DefaultLangPath);
			cstr = str;
		}
	}

	return cstr;
}

void CDHtmlDialogEx::SetLabel(CString& label, CString element, CString title)
{
	label = title;
	SetElementPropertyEx(element, DISPID_IHTMLELEMENT_TITLE, title);
}

// 2012/5/6
// http://msdn.microsoft.com/ja-jp/magazine/cc163834(en-us).aspx
void CDHtmlDialogEx::OpenUrl(CString url)
{
	INT_PTR result = 0;
	result = (INT_PTR)ShellExecute(NULL, _T("open"), url, NULL, NULL, SW_SHOWNORMAL);
	if(result <= 32)
	{
		result = (INT_PTR)ShellExecuteW(NULL, _T("open"), _T("iexplore.exe"), url, NULL, SW_SHOWNORMAL);
		if(result <= 32)
		{
			CString args;
			args.Format(_T("url.dll,FileProtocolHandler %s"), url.GetString());
			ShellExecuteW(NULL, _T("open"), _T("rundll32.exe"), args, NULL, SW_SHOWNORMAL);
		}
	}
}

// 2012/10/12 Workaround for Duplicate Click Message

BOOL CDHtmlDialogEx::ClickCheck()
{
	static ULONGLONG preTime = 0;
	ULONGLONG currentTime = GetTickCountFx();

	// CString cstr;
	// cstr.Format(_T("Cur=%d Pre=%d Sabun=%d"), currentTime, preTime, currentTime - preTime);
	// AfxMessageBox(cstr);

	if(currentTime >= preTime + 100)
	{
		preTime = currentTime;
		return TRUE;
	}
	return FALSE;
}

void CDHtmlDialogEx::OnTimer(UINT_PTR nIDEvent)
{
	if(nIDEvent == TIMER_INIT_DHTML_DIALOG)
	{
		if(IsLoadHtmlCompleted())
		{
			DebugPrint(_T("KillTimer(TIMER_INIT_DHTML_DIALOG)"));
			KillTimer(TIMER_INIT_DHTML_DIALOG);
			InitDialogComplete();
		}
	}
}

BOOL CDHtmlDialogEx::IsLoadHtmlCompleted()
{
	CComPtr<IHTMLElement> sphtmlElem = NULL;
	GetElement(_T("complete"), &sphtmlElem);
	if(sphtmlElem)
	{
		DebugPrint(_T("IsLoadHtmlCompleted - TRUE"));
		return TRUE;
	}
	else
	{
	//	DebugPrint(_T("IsLoadHtmlCompleted - FALSE"));
		return FALSE;
	}
}

void CDHtmlDialogEx::HideControl(int nIDDlgItem)
{
	::ShowWindow(GetDlgItem(nIDDlgItem), SW_HIDE);
}