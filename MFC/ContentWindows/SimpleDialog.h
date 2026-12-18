#if !defined(AFX_SIMPLEDIALOG_H__A3300834_40C8_4625_939D_5F57F4A0359B__INCLUDED_)
#define AFX_SIMPLEDIALOG_H__A3300834_40C8_4625_939D_5F57F4A0359B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// SimpleDialog.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CSimpleDialog dialog

class CSimpleDialog : public CDialog
{
// Construction
public:
    CSimpleDialog(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
    //{{AFX_DATA(CSimpleDialog)
    enum { IDD = IDD_SIMPLEDIALOG };
    CEdit   m_CtlEdit;
    //}}AFX_DATA


// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CSimpleDialog)
    protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:

    virtual void OnOK() { }  // don't allow base class to handle this
    virtual void OnCancel() { }  // don't allow base class to handle this

    // Generated message map functions
    //{{AFX_MSG(CSimpleDialog)
    afx_msg void OnCloseButtonClicked();
    virtual BOOL OnInitDialog();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SIMPLEDIALOG_H__A3300834_40C8_4625_939D_5F57F4A0359B__INCLUDED_)
