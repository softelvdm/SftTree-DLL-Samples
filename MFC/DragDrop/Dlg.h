/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

class CSampleDlg : public CDialog
{
// Construction
public:
    CSampleDlg(CWnd* pParent = NULL);   // standard constructor

    CSftTree m_LeftTree;                 /* Tree control */
    CSftTree m_RightTree;                /* Tree control */
    CBitmap m_BgBitmap;                  /* Background bitmap */
    CBitmap m_aThreeItemBitmaps[3];      /* Three default item bitmaps, see SetBitmaps in online help */
    CSftTree* m_lastDropTarget;          /* Remembered drop target */

// Dialog Data
    //{{AFX_DATA(CSampleDlg)
    enum { IDD = IDD_DRAGDROP_DIALOG };
        // NOTE: the ClassWizard will add data members here
    //}}AFX_DATA

    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CSampleDlg)
    protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:
    HICON m_hIcon;


    // Function names are fixed in the Tree Design Wizard, so they have to
    // be renamed manually, because we need to distinct names for the two trees.
    afx_msg void OnLButtonExpandCollapseLeft();
    afx_msg void OnExpandAllLeft();
    afx_msg void OnAutoExpandLeft();
    afx_msg void OnEndDragLeft();
    afx_msg void OnDraggingLeft();
    afx_msg void OnLButtonExpandCollapseRight();
    afx_msg void OnExpandAllRight();
    afx_msg void OnAutoExpandRight();
    afx_msg void OnEndDragRight();
    afx_msg void OnDraggingRight();

    afx_msg void OnCancelDrag();

    // Generated message map functions
    //{{AFX_MSG(CSampleDlg)
    virtual BOOL OnInitDialog();
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    //}}AFX_MSG
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnSettingChange(UINT uFlags, LPCTSTR lpszSection);
    DECLARE_MESSAGE_MAP()
};
