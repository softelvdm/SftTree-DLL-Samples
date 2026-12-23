/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#ifndef __AFXWIN_H__
    #error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"       // main symbols

/////////////////////////////////////////////////////////////////////////////
// CExplorerApp

class CExplorerApp : public CWinApp
{
public:
    virtual BOOL InitInstance();
    virtual int ExitInstance();

protected:
    afx_msg void OnFileOpen();
    DECLARE_MESSAGE_MAP()
};
