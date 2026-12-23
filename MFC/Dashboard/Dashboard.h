/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#ifndef __AFXWIN_H__
    #error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"       // main symbols

/////////////////////////////////////////////////////////////////////////////
// CSampleApp:
//

class CSampleApp : public CWinApp
{
public:
    CSampleApp();

// Overrides
    virtual BOOL InitInstance();
    virtual int ExitInstance();
    ULONG_PTR m_gdiplusToken;


    DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////
