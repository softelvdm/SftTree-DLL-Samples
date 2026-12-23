/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#pragma once

#include "resource.h"
#include "Room.h"

// The windows shown in the cells of the tree control.

/////////////////////////////////////////////////////////////////////////////
// CChartWnd window, the temperatures of a room

class CChartWnd : public CStatic
{
public:
    CRoom* m_pRoom = NULL;
    static BOOL m_fHighContrast;

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC) { return TRUE; }
    DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////
// CCellDialog dialog, the base class of the dialogs in cells

class CCellDialog : public CDialog
{
public:
    CRoom* m_pRoom = NULL;

protected:
    virtual BOOL PreTranslateMessage(MSG* pMsg) { return FALSE; }   // the main dialog handles the keyboard
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
    virtual void OnOK() { }
    virtual void OnCancel() { }

    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT ctlColor);
    DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////
// CTargetDlg dialog, the slider for the target temperature

class CTargetDlg : public CCellDialog
{
protected:
    void ShowTarget();

    virtual BOOL OnInitDialog();
    afx_msg void OnHScroll(UINT code, UINT pos, CScrollBar* pScrollBar);
    DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////
// CSettingsDlg dialog, the other settings of a room and a larger chart

class CSettingsDlg : public CCellDialog
{
public:
    CChartWnd m_Chart;

    void ShowBoost();

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnNight();
    afx_msg void OnHours();
    afx_msg void OnNotes();
    afx_msg void OnBoost();
    DECLARE_MESSAGE_MAP()
};
