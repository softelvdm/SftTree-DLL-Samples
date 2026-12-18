/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

class CMainFrame : public CFrameWnd
{
protected: // create from serialization only
    CMainFrame();
    DECLARE_DYNCREATE(CMainFrame)

// Attributes
public:

// Operations
public:

// Implementation
public:
    virtual ~CMainFrame();
#ifdef _DEBUG
    virtual void AssertValid() const;
    virtual void Dump(CDumpContext& dc) const;
#endif

    virtual BOOL PreCreateWindow(CREATESTRUCT& cs)
    {
        // Extract class info
        WNDCLASS cls;
        // Allow MFC to register its frame class
        if( !CFrameWnd::PreCreateWindow(cs) )
            return FALSE;
        VERIFY(GetClassInfo(AfxGetInstanceHandle(), cs.lpszClass, &cls));
        // Turn CS_VREDRAW and CS_HREDRAW off to avoid flicker when resizing the window
        cls.style &= ~(CS_VREDRAW|CS_HREDRAW);
        // Use our own class name to register replacement class
        cs.lpszClass = cls.lpszClassName = _T("SoftelMainFrame");
        cs.dwExStyle &= ~WS_EX_CLIENTEDGE; // turn off border
        cs.style &= ~WS_BORDER; // turn off border
        return AfxRegisterClass(&cls);
    }

    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);

// Generated message map functions
protected:
    //{{AFX_MSG(CMainFrame)
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnExit();
    //}}AFX_MSG
    afx_msg void OnSettingChange(UINT uFlags, LPCTSTR lpszSection);
    DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////
