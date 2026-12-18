/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#if !defined(AFX_SPEEDDLG_H__99287006_983B_11D3_8C0B_0040332EC366__INCLUDED_)
#define AFX_SPEEDDLG_H__99287006_983B_11D3_8C0B_0040332EC366__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/////////////////////////////////////////////////////////////////////////////
// CSpeedDlg dialog

class CSpeedDlg : public CDialog
{
// Construction
public:
    CSpeedDlg(CWnd* pParent = NULL);    // standard constructor
    ~CSpeedDlg();

    CBitmap m_aThreeItemBitmaps[3];      /* Three default item pictures, see SetPictures in online help */
    Gdiplus::Image* m_FolderClosed;           // folder item image
    Gdiplus::Image* m_FolderOpen;
    Gdiplus::Image* m_FolderLeaf;

// Dialog Data
    //{{AFX_DATA(CSpeedDlg)
    enum { IDD = IDD_SPEED_DIALOG };
    CStatic m_CtlTotal;
    CSftTree m_Tree;
    //}}AFX_DATA

    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CSpeedDlg)
    protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:
    HICON m_hIcon;

    long m_ItemTotal;
    void AddItems(long count);
    void UpdateTotal();

    afx_msg void OnLButtonExpandCollapse();
    afx_msg void OnExpandAll();
    afx_msg void OnAutoExpand();

    // Generated message map functions
    //{{AFX_MSG(CSpeedDlg)
    virtual BOOL OnInitDialog();
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    afx_msg void OnAdd100();
    afx_msg void OnAdd1000();
    afx_msg void OnAdd10000();
    afx_msg void OnAdd20000();
    afx_msg void OnAdd5000();
    afx_msg void OnClear();
    //}}AFX_MSG
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnSettingChange(UINT uFlags, LPCTSTR lpszSection);
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SPEEDDLG_H__99287006_983B_11D3_8C0B_0040332EC366__INCLUDED_)
