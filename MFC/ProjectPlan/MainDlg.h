/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "resource.h"
#include "DialogLayout.h"

// The name of a task is the text of its item, everything else is here. The tree control's items point to their tasks.
struct TASK {
    int owner;                          // index in g_owners
    int start;                          // date, in days since December 30, 1899
    int days;                           // parent items get start and days from their subtasks
};

struct DROPPLACE {
    int item;                           // item below the mouse pointer
    BOOL fInto;                         // drop into this item, otherwise in front of it
};

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

class CMainDlg : public CDialog
{
public:
    CMainDlg(CWnd* pParent = NULL);

    enum { IDD = IDD_MAIN };
    CSftTree m_Tree;

protected:
    HICON m_hIcon;
    CDialogLayout m_Layout;
    HICON m_hIcons[3];                  // expandable, expanded and leaf items
    CFont m_BoldFont;                   // parent items
    int m_firstDay, m_lastDay;          // shown by the timeline

    CEdit m_Edit;                       // while a cell is edited
    CComboBox m_Owners;                 // while an owner is edited
    CWnd* m_pEdit;                      // the one in use, or NULL
    int m_editIndex, m_editCol;

    TASK* GetTask(int index);
    int FindTask(TASK* lpTask);
    BOOL IsParentItem(int index);
    int LastOfBranch(int index);
    int Scale(int pixels);
    void LoadResources();
    void ShowTask(int index);
    void UpdatePlan();
    int MoveBranch(int from, int to, int level);
    void SelectOnly(int index);
    void GetSelectedBranches(CArray<TASK*>& tasks);
    BOOL IsEditable(int index, int col);
    void StartEdit(int index, int col);
    BOOL SaveEdit();
    void EditNextCell(int step);
    void EditNextRow(int step);
    void InsertTask(int current, BOOL fSubtask);
    void DuplicateBranch(int index);
    void DeleteSelection();
    BOOL GetMoveTarget(UINT id, int index, int& to, int& level);
    BOOL GetDropPlace(DROPPLACE& place);
    int DayToX(LPCRECT lpRect, int day);
    static BOOL CALLBACK OwnerDraw(HWND hwndTree, LPSFTTREE_OWNERDRAW lpDraw, SFTTREE_DWORD_PTR userData);
    void InitTree();
    void DrawTimeline(LPSFTTREE_OWNERDRAW lpDraw);
    void DrawTimelineHeader(LPSFTTREE_OWNERDRAW lpDraw);

    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);

    afx_msg void OnContextMenu(CWnd* pWnd, CPoint pt);
    afx_msg int OnVKeyToItem(UINT vk, CListBox* pTree, UINT index);
    afx_msg void OnTaskCommand(UINT id);
    afx_msg void OnTreeButton();
    afx_msg void OnTreeExpandAll();
    afx_msg void OnTreeAutoExpand();
    afx_msg void OnTreeResizeDoubleClick();
    afx_msg void OnTreeDoubleClick();
    afx_msg void OnTreeClickAgain();
    afx_msg void OnTreeValidateEdit();
    afx_msg void OnTreeQuitEdit();
    afx_msg void OnTreeEditKey();
    afx_msg void OnTreeDragging();
    afx_msg void OnTreeEndDrag();
    afx_msg void OnTreeCancelDrag();
    afx_msg void OnTreeDpiChanged();
    afx_msg void OnDestroy();
    afx_msg void OnSize(UINT type, int cx, int cy);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* lpInfo);
    afx_msg LRESULT OnDpiChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAppLayout(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////
