//{{AFX_INCLUDES()
//}}AFX_INCLUDES
#if !defined(AFX_WMPDIALOG_H__7DC6A7D3_6DD9_4CCB_A301_F5B5C77EFC59__INCLUDED_)
#define AFX_WMPDIALOG_H__7DC6A7D3_6DD9_4CCB_A301_F5B5C77EFC59__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// WMPDialog.h : header file
//

#define IDTIMER 100

/////////////////////////////////////////////////////////////////////////////
// CWMPDialog dialog

class CWMPDialog : public CDialog
{
// Construction
public:
    CWMPDialog(CWnd* pParent = NULL);   // standard constructor

    IWMPPlayer4Ptr m_pCtlWMP1;

    BOOL HaveWMP() { return m_pCtlWMP1 != NULL; }

// Dialog Data
    //{{AFX_DATA(CWMPDialog)
    enum { IDD = IDD_WMP_DIALOG };
    CWnd    m_CtlWMP1;
    //}}AFX_DATA


// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CWMPDialog)
    protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:

    // Generated message map functions
    //{{AFX_MSG(CWMPDialog)
    virtual BOOL OnInitDialog();
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_WMPDIALOG_H__7DC6A7D3_6DD9_4CCB_A301_F5B5C77EFC59__INCLUDED_)
