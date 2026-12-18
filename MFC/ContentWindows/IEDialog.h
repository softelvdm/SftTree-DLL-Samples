//{{AFX_INCLUDES()
//}}AFX_INCLUDES
#if !defined(AFX_IEDIALOG_H__546546DA_FC98_4CBA_938A_9F1E10E24CAC__INCLUDED_)
#define AFX_IEDIALOG_H__546546DA_FC98_4CBA_938A_9F1E10E24CAC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// IEDialog.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CIEDialog dialog

class CIEDialog : public CDialog
{
// Construction
public:
    CIEDialog(CWnd* pParent = NULL);   // standard constructor

    WebBrowserNameSpace::IWebBrowser2Ptr m_pWebBrowser;

    BOOL HaveWebBrowser() { return m_pWebBrowser != NULL; }

// Dialog Data
    //{{AFX_DATA(CIEDialog)
    enum { IDD = IDD_IE_DIALOG };
    CWnd    m_WebBrowser;
    //}}AFX_DATA


// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CIEDialog)
    protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:

    // Generated message map functions
    //{{AFX_MSG(CIEDialog)
    virtual BOOL OnInitDialog();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnEraseBkgnd( CDC * );
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_IEDIALOG_H__546546DA_FC98_4CBA_938A_9F1E10E24CAC__INCLUDED_)
