/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "resource.h"
#include "DialogLayout.h"
#include "CellWindows.h"

#define ROOMS   8

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

class CMainDlg : public CDialog
{
public:
    CMainDlg(CWnd* pParent = NULL);

    enum { IDD = IDD_MAIN };
    CSftTree m_Tree;

protected:
    // A room and the windows in its cells
    struct ROOM : CRoom {
        CChartWnd chart;
        CTargetDlg targetDlg;
        CComboBox modeCombo;
        CSettingsDlg settingsDlg;       // exists while the room is expanded
    };

    HICON m_hIcon;
    CDialogLayout m_Layout;
    ROOM m_rooms[ROOMS];

    ROOM* GetRoom(int index) { return (ROOM*) m_Tree.GetItemData(index); }
    void InitTree();
    void RegisterPictureSize();
    void SetCellWindow(int index, int col, CWnd* pWnd, short flags);
    void CreateRoomWindows(int index);
    void CreateSettings(int index);
    void ExpandRoom(int index);
    void CollapseRoom(int index);
    void ShowRooms();
    void FillWindow();
    void MoveFocus(BOOL fBack);

    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    virtual void OnOK();
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);

    afx_msg void OnTimer(UINT_PTR id);
    afx_msg void OnModeChanged(UINT id);
    afx_msg void OnButtonClicked();
    afx_msg void OnKeyInCell();
    afx_msg void OnColumnSized();
    afx_msg void OnTreeChanged();
    afx_msg void OnSize(UINT type, int cx, int cy);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* lpInfo);
    afx_msg LRESULT OnDpiChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAppLayout(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()
};
