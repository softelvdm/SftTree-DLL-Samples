/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "stdafx.h"
#include "MainFrm.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CMainFrame

IMPLEMENT_DYNCREATE(CMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
    ON_WM_CREATE()
    ON_WM_SETTINGCHANGE()
    ON_MESSAGE(WM_DPICHANGED, OnDpiChanged)
END_MESSAGE_MAP()

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    SftDarkMode_ApplyToWindow(m_hWnd);

    int dpi = SftTree_GetDPI(GetDescendantWindow(AFX_IDW_PANE_FIRST)->m_hWnd);
    SetWindowPos(NULL, 0, 0, MulDiv(860, dpi, 96), MulDiv(560, dpi, 96), SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
    return 0;
}

LRESULT CMainFrame::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    LRESULT result;
    if (SftDarkMode_HandleMenuMessage(m_hWnd, message, wParam, lParam, &result))
        return result;                  // the menu bar was drawn in dark mode
    return CFrameWnd::WindowProc(message, wParam, lParam);
}

// Uses the size and position Windows suggests for the new monitor.
LRESULT CMainFrame::OnDpiChanged(WPARAM wParam, LPARAM lParam)
{
    CRect rect((LPCRECT) lParam);
    SetWindowPos(NULL, rect.left, rect.top, rect.Width(), rect.Height(), SWP_NOACTIVATE | SWP_NOZORDER);
    return 0;
}

// Windows sends this to top-level windows only. The tree control needs it to follow the dark mode setting.
void CMainFrame::OnSettingChange(UINT flags, LPCTSTR lpszSection)
{
    CFrameWnd::OnSettingChange(flags, lpszSection);
    SftDarkMode_ApplyToWindow(m_hWnd);
    if (GetActiveView())
        GetActiveView()->SendMessage(WM_SETTINGCHANGE, flags, (LPARAM) lpszSection);
}
