/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "stdafx.h"
#include "ExplorerDoc.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CExplorerDoc

IMPLEMENT_DYNCREATE(CExplorerDoc, CDocument)

BOOL CExplorerDoc::OnNewDocument()
{
    m_strFolder.Empty();
    SetTitle(_T("This PC"));
    return TRUE;
}

BOOL CExplorerDoc::OnOpenDocument(LPCTSTR lpszPathName)
{
    if (!PathIsDirectory(lpszPathName)) {
        AfxMessageBox(CString(lpszPathName) + _T(" isn't a folder."), MB_OK | MB_ICONEXCLAMATION);
        return FALSE;
    }
    m_strFolder = lpszPathName;
    return TRUE;
}

void CExplorerDoc::SetPathName(LPCTSTR lpszPathName, BOOL fAddToMRU)
{
    m_strPathName = lpszPathName;
    SetTitle(lpszPathName);
}
