/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "resource.h"
#include "DialogLayout.h"

/////////////////////////////////////////////////////////////////////////////
// CEventList list view

class CEventList : public CListCtrl
{
public:
    void Init();
    void ApplyColors();
    void SizeColumns();

protected:
    virtual BOOL OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult);
};

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

class CMainDlg : public CDialog
{
public:
    CMainDlg(CWnd* pParent = NULL);

    enum { IDD = IDD_MAIN };
    CSftTree m_Tree;
    CEventList m_Events;

protected:
    HICON m_hIcon;
    CDialogLayout m_Layout;
    HICON m_hIcons[3];                  // one for each kind of item
    CEdit m_Edit;                       // while a name is edited
    BOOL m_fEditing;
    int m_editIndex;
    CString m_strLastEvent;             // the last event logged, so repeated events are collapsed
    BOOL m_fLastEventDup;

    int GetKind(int index);
    void AddEvent(LPCTSTR lpszTitle, LPCTSTR lpszData);
    void ClearEvents();
    CString ItemName(int index);
    void LogNotification(int code, LPCTSTR lpszResult);
    void SetItemIcons();
    void StartEdit(int index);
    BOOL IsNameValid();
    void EndEdit(BOOL fSave);
    int DropFolder(LPSFTTREE_DRAGINFO lpInfo);
    void Drag();
    void EndDrag();
    void MoveToFolder(int from, int folder);
    void ToggleShared(int index);
    LPCTSTR Refusal(int code);
    void OnTreeNotify(int code);
    int OnTreeKey(UINT vk);
    void InitTree();

    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
    virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);

    afx_msg void OnClear();
    afx_msg int OnVKeyToItem(UINT vk, CListBox* pTree, UINT index);
    afx_msg void OnDestroy();
    afx_msg void OnSize(UINT type, int cx, int cy);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* lpInfo);
    afx_msg LRESULT OnDpiChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAppLayout(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////
