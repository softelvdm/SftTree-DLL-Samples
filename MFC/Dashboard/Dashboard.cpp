/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/
/* SftTree/DLL 8.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0-reference.txt - see AGENTS.md. */

#include "stdafx.h"
#include "Dashboard.h"

#include "MainDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSampleApp

BEGIN_MESSAGE_MAP(CSampleApp, CWinApp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// The one and only CSampleApp object

CSampleApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CSampleApp initialization

CSampleApp::CSampleApp()
{
}

BOOL CSampleApp::InitInstance()
{
    SftDarkMode_Init();                  /* Dark mode support */
    CSftTree::RegisterApp();             /* Register with SftTree/DLL */

    Gdiplus::GdiplusStartupInput input; /* The charts are drawn with GDI+ */
    Gdiplus::GdiplusStartup(&m_gdiplusToken, &input, NULL);

    CMainDlg dlg;
    m_pMainWnd = &dlg;
    dlg.DoModal();

    // Since the dialog has been closed, return FALSE so that we exit the
    //  application, rather than start the application's message pump.
    return FALSE;
}

/////////////////////////////////////////////////////////////////////////////
// CSampleApp termination

int CSampleApp::ExitInstance()
{
    Gdiplus::GdiplusShutdown(m_gdiplusToken);
    CSftTree::UnregisterApp();           /* Unregister from SftTree/DLL */

    return CWinApp::ExitInstance();
}
