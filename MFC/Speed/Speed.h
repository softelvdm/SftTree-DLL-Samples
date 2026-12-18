/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#if !defined(AFX_SPEED_H__99287004_983B_11D3_8C0B_0040332EC366__INCLUDED_)
#define AFX_SPEED_H__99287004_983B_11D3_8C0B_0040332EC366__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
    #error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"       // main symbols

/////////////////////////////////////////////////////////////////////////////
// CSpeedApp:
// See Speed.cpp for the implementation of this class
//

class CSpeedApp : public CWinApp
{
public:
    CSpeedApp();

// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CSpeedApp)
    public:
    virtual BOOL InitInstance();
    virtual int ExitInstance( );
    //}}AFX_VIRTUAL

// Implementation

    //{{AFX_MSG(CSpeedApp)
        // NOTE - the ClassWizard will add and remove member functions here.
        //    DO NOT EDIT what you see in these blocks of generated code !
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SPEED_H__99287004_983B_11D3_8C0B_0040332EC366__INCLUDED_)
