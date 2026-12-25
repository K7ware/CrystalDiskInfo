/*---------------------------------------------------------------------------*/
//       Author : hiyohiyo
//         Mail : hiyohiyo@crystalmark.info
//          Web : https://crystalmark.info/
//      License : MIT License
/*---------------------------------------------------------------------------*/

#pragma once

#include <atlcom.h>
#include <exdisp.h>
#include <exdispid.h>
#include <mshtml.h>
#include <mshtmdid.h>

class CDHtmlDialogEx;
typedef IDispEventSimpleImpl<1, CDHtmlDialogEx, &DIID_DWebBrowserEvents2> CBrowserEvents;
typedef IDispEventSimpleImpl<2, CDHtmlDialogEx, &DIID_HTMLDocumentEvents2> CDocumentEvents;

#define DECLARE_DHTML_EVENT_MAP() virtual HRESULT OnHtmlClick(LPCWSTR id, IHTMLElement* element);
#define BEGIN_DHTML_EVENT_MAP(type) HRESULT type::OnHtmlClick(LPCWSTR id, IHTMLElement* element) {
#define DHTML_EVENT_ONCLICK(name, fn) if (lstrcmpW(id, name) == 0) { return fn(element); }
#define END_DHTML_EVENT_MAP() return DISP_E_MEMBERNOTFOUND; }

class CDHtmlDialogEx : public CDialog, public CBrowserEvents, public CDocumentEvents
{
public:
	CDHtmlDialogEx(UINT dlgResouce, UINT dlgHtml, CWnd* pParent = NULL);
	virtual ~CDHtmlDialogEx();

	void InitDialogEx(DWORD sizeX, DWORD sizeY, CString dlgPath);
	void SetClientRect(DWORD sizeX, DWORD sizeY, DWORD menuLine = 0);
	void ShowWindowEx(int nCmdShow);

	virtual BOOL Create(UINT nIDTemplate, CWnd* dlgWnd, UINT menuId, CWnd* pParentWnd = NULL);

	CString m_CurrentLangPath;
	CString m_DefaultLangPath;

	enum ZOOM_TYPE
	{
		ZoomTypeAuto = 0,
		ZoomType100 = 100,
		ZoomType125 = 125,
		ZoomType150 = 150,
		ZoomType200 = 200,
	};

	afx_msg void OnTimer(UINT_PTR nIDEvent);

	static const int TIMER_INIT_DHTML_DIALOG = 0x1000;

protected:
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	virtual void OnCancel();

	HACCEL m_hAccelerator;
	BOOL m_bShowWindow;
	CWnd* m_ParentWnd;
	CWnd* m_DlgWnd;
	UINT m_MenuId;
	TCHAR m_Ini[MAX_PATH];

	double m_ZoomRatio;
	DWORD m_ZoomType;

	void SetClassName(LPCTSTR szElementId, CString className);
	void SetTitle(LPCTSTR szElementId, CString title);

	void SetElementPropertyEx(LPCTSTR szElementId, DISPID dispid, CString className);
	void SetElementOuterHtmlEx(LPCTSTR szElementId, CString outerHtml);
	void SetElementInnerHtmlEx(LPCTSTR szElementId, CString innerHtml);
	INT CallScript(CString funcition, CString argument);
	void EnableDpiAware();
	DWORD ChangeZoomType(DWORD zoomType);
	double GetZoomRatio();
	CString i18n(CString section, CString key, BOOL inEnglish = FALSE);
	void SetLabel(CString &label, CString element, CString title);
	void OpenUrl(CString url);
	BOOL ClickCheck();
	BOOL IsLoadHtmlCompleted();

	void HideControl(int nIDDlgItem);

	virtual BOOL PreTranslateMessage(MSG* pMsg);
	virtual void PostNcDestroy();
	virtual void InitDialogComplete();
	void OnSize(UINT nType, int cx, int cy);
	HRESULT GetDHtmlDocument(IHTMLDocument2** document);
	HRESULT GetElement(LPCTSTR id, IHTMLElement** element);
	void DDX_DHtml_ElementInnerText(CDataExchange* pDX, LPCTSTR id, CString& text);
	void DDX_DHtml_ElementInnerHtml(CDataExchange* pDX, LPCTSTR id, CString& html);
	void DDX_DHtml_SelectValue(CDataExchange* pDX, LPCTSTR id, CString& value);
	void DDX_DHtml_SelectIndex(CDataExchange* pDX, LPCTSTR id, long& index);

	DECLARE_MESSAGE_MAP()

	DECLARE_DHTML_EVENT_MAP()

private:
	CAxWindow m_Browser;
	CComPtr<IWebBrowser2> m_pBrowserApp;
	CComPtr<IHTMLDocument2> m_Document;
	void __stdcall OnDocumentComplete(IDispatch* disp, VARIANT* url);
	VARIANT_BOOL __stdcall OnClick(IHTMLEventObj* event);
	static _ATL_FUNC_INFO m_DocumentCompleteInfo;
	static _ATL_FUNC_INFO m_ClickInfo;

public:
	BEGIN_SINK_MAP(CDHtmlDialogEx)
		SINK_ENTRY_INFO(1, DIID_DWebBrowserEvents2, DISPID_DOCUMENTCOMPLETE, &CDHtmlDialogEx::OnDocumentComplete, &m_DocumentCompleteInfo)
		SINK_ENTRY_INFO(2, DIID_HTMLDocumentEvents2, DISPID_HTMLDOCUMENTEVENTS2_ONCLICK, &CDHtmlDialogEx::OnClick, &m_ClickInfo)
	END_SINK_MAP()
};
