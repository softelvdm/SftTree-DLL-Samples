/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/
/* SftTree/DLL 8.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0-reference.txt - see AGENTS.md. */

#include "stdafx.h"
#include "Explorer.h"

#include "MainFrm.h"
#include "ExplorerDoc.h"
#include "SftTreeView.h"
#include "FileView.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CExplorerApp

BEGIN_MESSAGE_MAP(CExplorerApp, CWinApp)
    ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
    ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// The one and only CExplorerApp object

CExplorerApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CExplorerApp initialization

BOOL CExplorerApp::InitInstance()
{
    CWinApp::InitInstance();
    if (!AfxOleInit())                   /* Drag and drop and the clipboard */
        return FALSE;
    SftDarkMode_Init();                  /* Dark mode support */
    CSftTree::RegisterApp();             /* Register with SftTree/DLL */

    AddDocTemplate(new CSingleDocTemplate(IDR_MAINFRAME, RUNTIME_CLASS(CExplorerDoc), RUNTIME_CLASS(CMainFrame), RUNTIME_CLASS(CFileView)));

    // a folder on the command line is opened like a document
    CCommandLineInfo cmdInfo;
    ParseCommandLine(cmdInfo);
    if (!ProcessShellCommand(cmdInfo))
        return FALSE;
    m_pMainWnd->ShowWindow(m_nCmdShow);
    m_pMainWnd->UpdateWindow();
    return TRUE;
}

int CExplorerApp::ExitInstance()
{
    CSftTree::UnregisterApp();           /* Unregister from SftTree/DLL */

    return CWinApp::ExitInstance();
}

void CExplorerApp::OnFileOpen()
{
    CFolderPickerDialog dlg(NULL, 0, m_pMainWnd);
    if (dlg.DoModal() == IDOK)
        OpenDocumentFile(dlg.GetPathName());
}
