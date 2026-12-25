/*---------------------------------------------------------------------------*/
//       Author : hiyohiyo
//         Mail : hiyohiyo@crystalmark.info
//          Web : https://crystalmark.info/
//      License : MIT License
/*---------------------------------------------------------------------------*/

#pragma once
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "Shcore.lib")

class CImageToast : public CWindowImpl<CImageToast>
{
public:
    DECLARE_WND_CLASS_EX(NULL, 0, -1)
    BEGIN_MSG_MAP(CImageToast)
        if (uMsg == WM_TIMER) { OnTimer(wParam); return TRUE; }
        if (uMsg == WM_ERASEBKGND) { lResult = TRUE; return TRUE; }
        if (uMsg == WM_LBUTTONDOWN) { OnLButtonDown((UINT)wParam, CPoint(lParam)); return TRUE; }
        if (uMsg == WM_RBUTTONDOWN || uMsg == WM_KEYDOWN) { BeginClose(); return TRUE; }
        if (uMsg == WM_SETCURSOR) { ::SetCursor(::LoadCursor(NULL, IDC_HAND)); lResult = TRUE; return TRUE; }
    END_MSG_MAP()
    CImageToast();
    virtual ~CImageToast();

    BOOL Show(LPCWSTR pngPath, UINT showMillis = 30000,
              BOOL enableFade = TRUE, BYTE maxAlpha = 255,
              int margin = 16, int fadeInMs = 200, int fadeOutMs = 250,
              LPCWSTR urlToOpen = nullptr);

    void SetLink(LPCWSTR urlToOpen);

    void CloseNow();

protected:
    void OnTimer(UINT_PTR nIDEvent);
    void OnLButtonDown(UINT nFlags, CPoint point);

    BOOL EnsureWindowCreated();
    BOOL LoadPngToDIB(LPCWSTR path);
    void UpdateLayered();
    void BeginClose(BOOL force = FALSE);
    void StartFadeTimer(BOOL fadeIn);

    void OpenUrlIfAny();

private:
    CString m_pngPath;
    UINT  m_showMillis{ 30000 };
    BOOL  m_enableFade{ TRUE };
    BYTE  m_maxAlpha{ 255 };
    int   m_margin{ 16 };
    int   m_fadeInMs{ 200 };
    int   m_fadeOutMs{ 250 };
    CString m_url;

    HBITMAP m_hDib{ nullptr };
    SIZE    m_bmpSize{ 0,0 };
    BYTE    m_curAlpha{ 0 };
    BOOL    m_closing{ FALSE };
    BOOL    m_opened{ FALSE };
};
