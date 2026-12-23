/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// CExplorerDoc document, the folder that is shown

class CExplorerDoc : public CDocument
{
    DECLARE_DYNCREATE(CExplorerDoc)

public:
    CString m_strFolder;                // empty for this PC

    virtual BOOL OnNewDocument();
    virtual BOOL OnOpenDocument(LPCTSTR lpszPathName);
    virtual void SetPathName(LPCTSTR lpszPathName, BOOL fAddToMRU);
};
