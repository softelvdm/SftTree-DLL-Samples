/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "stdafx.h"
#include "Virtual.h"

#include "mainfrm.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CMainFrame

IMPLEMENT_DYNCREATE(CMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
    //{{AFX_MSG_MAP(CMainFrame)
    ON_WM_CREATE()
    ON_COMMAND(IDM_EXIT, OnExit)
    //}}AFX_MSG_MAP
    ON_WM_SETTINGCHANGE()
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CMainFrame construction/destruction

CMainFrame::CMainFrame()
{
    // TODO: add member initialization code here
}

CMainFrame::~CMainFrame()
{
}

/////////////////////////////////////////////////////////////////////////////
// CMainFrame diagnostics

#ifdef _DEBUG
void CMainFrame::AssertValid() const
{
    CFrameWnd::AssertValid();
}

void CMainFrame::Dump(CDumpContext& dc) const
{
    CFrameWnd::Dump(dc);
}

#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CMainFrame message handlers

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    SftDarkMode_Init();

    if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
        return -1;

    SetIcon( LoadIcon(AfxGetApp()->m_hInstance, MAKEINTRESOURCE(IDI_ICON1)), TRUE);
    SftDarkMode_ApplyToWindow(m_hWnd);

    return 0;
}

LRESULT CMainFrame::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    LRESULT dmResult;
    if (SftDarkMode_HandleMenuMessage(m_hWnd, message, wParam, lParam, &dmResult))
        return dmResult;
    if (SftDarkMode_HandleWindowMessage(m_hWnd, message, wParam, lParam, &dmResult))
        return dmResult;
    return CFrameWnd::WindowProc(message, wParam, lParam);
}

void CMainFrame::OnSettingChange(UINT uFlags, LPCTSTR lpszSection)
{
    CFrameWnd::OnSettingChange(uFlags, lpszSection);
    if (lpszSection && lstrcmpW(lpszSection, L"ImmersiveColorSet") == 0) {
        SftDarkMode_ApplyToWindow(m_hWnd);
        // Forward to all children
        CWnd* pChild = GetWindow(GW_CHILD);
        while (pChild) {
            pChild->SendMessage(WM_SETTINGCHANGE, uFlags, (LPARAM)lpszSection);
            pChild = pChild->GetWindow(GW_HWNDNEXT);
        }
    }
}

void CMainFrame::OnExit()
{
    SendMessage(WM_CLOSE);
}
