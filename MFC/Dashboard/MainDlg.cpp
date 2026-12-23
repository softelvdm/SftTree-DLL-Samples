/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/
/* SftTree/DLL 8.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0-reference.txt - see AGENTS.md. */

#include "stdafx.h"
#include "MainDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

#define WM_APP_LAYOUT   (WM_APP + 1)

/////////////////////////////////////////////////////////////////////////////
// Data

enum { COL_ROOM, COL_NOW, COL_STATUS, COL_CHART, COL_TARGET, COL_MODE, COLUMNS };
enum { LEVEL_FLOOR, LEVEL_ROOM, LEVEL_SETTINGS };

static const struct {
    LPCTSTR lpszFloor;                  // the first room of a floor
    LPCTSTR lpszName;
    int target;
    int mode;
    double temperature;
} g_rooms[ROOMS] = {
    { _T("Ground Floor"), _T("Lobby"), 68, MODE_AUTO, 64 },
    { NULL, _T("Cafeteria"), 70, MODE_AUTO, 71 },
    { NULL, _T("Server Room"), 64, MODE_COOL, 72 },
    { _T("Second Floor"), _T("Conference Room"), 71, MODE_AUTO, 66 },
    { NULL, _T("Open Office"), 70, MODE_HEAT, 69 },
    { NULL, _T("Library"), 67, MODE_AUTO, 71 },
    { _T("Basement"), _T("Workshop"), 62, MODE_HEAT, 60 },
    { NULL, _T("Storage"), 60, MODE_OFF, 58 },
};

static LPCTSTR g_modes[MODES] = { _T("Auto"), _T("Heat"), _T("Cool"), _T("Off") };

static const struct {
    LPCTSTR lpszName;
    COLORREF color;
} g_status[] = {
    { _T("OK"), RGB(46, 160, 67) },
    { _T("Heating"), RGB(224, 108, 24) },
    { _T("Cooling"), RGB(38, 132, 222) },
    { _T("Off"), RGB(138, 138, 138) },
};

/////////////////////////////////////////////////////////////////////////////
// Windows in cells

// A window in a cell belongs to the tree control, which moves, shows and hides it. The application creates and destroys it.
void CMainDlg::SetCellWindow(int index, int col, CWnd* pWnd, short flags)
{
    SFTTREE_CELLINFOPARM info;
    memset(&info, 0, sizeof(info));
    info.index = index;
    info.iCol = col;
    m_Tree.GetCellInfo(&info);
    info.Cell.hwndCell = pWnd ? pWnd->m_hWnd : NULL;
    info.Cell.flag2 = flags;
    m_Tree.SetCellInfo(&info);
}

// Creates the windows in a room's cells, or new ones when the DPI or the colors have changed.
void CMainDlg::CreateRoomWindows(int index)
{
    ROOM* pRoom = GetRoom(index);
    CRect rect(0, 0, 100, 300);         // the combo box's height includes its list

    if (pRoom->chart.m_hWnd) {
        SetCellWindow(index, COL_CHART, NULL, 0);
        SetCellWindow(index, COL_TARGET, NULL, 0);
        SetCellWindow(index, COL_MODE, NULL, 0);
        pRoom->chart.DestroyWindow();
        pRoom->targetDlg.DestroyWindow();
        pRoom->modeCombo.DestroyWindow();
    }

    pRoom->modeCombo.Create(WS_CHILD | WS_VSCROLL | WS_TABSTOP | CBS_DROPDOWNLIST, rect, &m_Tree, IDC_MODE + (int) (pRoom - m_rooms));
    pRoom->modeCombo.SetFont(m_Tree.GetFont());
    for (int i = 0; i < MODES; ++i)
        pRoom->modeCombo.AddString(g_modes[i]);
    pRoom->modeCombo.SetCurSel(pRoom->m_mode);
    SftDarkMode_ApplyToComboBox(pRoom->modeCombo);
    SetCellWindow(index, COL_MODE, &pRoom->modeCombo, 0);

    // the dialog keeps its size, which makes the item as high as the dialog
    pRoom->targetDlg.m_pRoom = pRoom;
    pRoom->targetDlg.Create(IDD_TARGET, &m_Tree);
    SetCellWindow(index, COL_TARGET, &pRoom->targetDlg, SFTTREECELL_CONTENT_KEEPSIZE);

    CChartWnd::m_fHighContrast = m_Tree.IsHighContrastActive();
    pRoom->chart.m_pRoom = pRoom;
    pRoom->chart.Create(CString(_T("Temperature, ")) + pRoom->m_lpszName, WS_CHILD, rect, &m_Tree);
    SetCellWindow(index, COL_CHART, &pRoom->chart, 0);
}

void CMainDlg::CreateSettings(int index)
{
    ROOM* pRoom = GetRoom(index);
    if (pRoom->settingsDlg.m_hWnd) {
        SetCellWindow(index, COL_NOW, NULL, 0);
        pRoom->settingsDlg.DestroyWindow();
    }
    pRoom->settingsDlg.m_pRoom = pRoom;
    pRoom->settingsDlg.Create(IDD_SETTINGS, &m_Tree);
    SetCellWindow(index, COL_NOW, &pRoom->settingsDlg, SFTTREECELL_CONTENT_KEEPSIZE);
}

// The settings of a room are a dialog that exists only while the room is expanded.
void CMainDlg::ExpandRoom(int index)
{
    m_Tree.SetRedraw(FALSE);
    m_Tree.Expand(index, TRUE, FALSE);
    int settings = m_Tree.InsertString(index + 1, _T("Settings"));
    m_Tree.SetItemLevel(settings, LEVEL_SETTINGS);
    m_Tree.SetItemData(settings, m_Tree.GetItemData(index));
    CreateSettings(settings);
    m_Tree.MakeRowVisible(settings);
    m_Tree.SetRedraw(TRUE);
    m_Tree.Invalidate();
}

void CMainDlg::CollapseRoom(int index)
{
    m_Tree.SetItemExpandable(index, FALSE);     // deletes the settings item
    m_Tree.SetItemExpandable(index, TRUE);
    GetRoom(index)->settingsDlg.DestroyWindow();
}

/////////////////////////////////////////////////////////////////////////////
// CMainDlg

static const CDialogLayout::ANCHOR g_anchors[] = {
    { IDC_TREE, 0, 0, 100, 100 },
    { IDC_HELPTEXT, 0, 100, 100, 100 },
    { IDCANCEL, 100, 100, 100, 100 },
    { 0, 0, 0, 0, 0 },
};

BEGIN_MESSAGE_MAP(CMainDlg, CDialog)
    ON_CONTROL_RANGE(CBN_SELCHANGE, IDC_MODE, IDC_MODE + ROOMS - 1, OnModeChanged)
    ON_SFTTREEN_LBUTTONDOWN_BUTTON(IDC_TREE, OnButtonClicked)
    ON_SFTTREEN_LBUTTONDBLCLK_BUTTON(IDC_TREE, OnButtonClicked)
    ON_SFTTREEN_LBUTTONDBLCLK_TEXT(IDC_TREE, OnButtonClicked)
    ON_SFTTREEN_EXPANDALL(IDC_TREE, OnButtonClicked)
    ON_SFTTREEN_KEYINTERCEPTED(IDC_TREE, OnKeyInCell)
    ON_CONTROL(SFTTREEN_COLUMNSIZEENDED, IDC_TREE, OnColumnSized)
    ON_CONTROL(SFTTREEN_DARKMODE_CHANGED, IDC_TREE, OnTreeChanged)
    ON_CONTROL(SFTTREEN_HIGHCONTRAST_CHANGED, IDC_TREE, OnTreeChanged)
    ON_CONTROL(SFTTREEN_DPI_CHANGED, IDC_TREE, OnTreeChanged)
    ON_WM_TIMER()
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_MESSAGE(WM_DPICHANGED, OnDpiChanged)
    ON_MESSAGE(WM_APP_LAYOUT, OnAppLayout)
END_MESSAGE_MAP()

CMainDlg::CMainDlg(CWnd* pParent) : CDialog(CMainDlg::IDD, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    for (int i = 0; i < ROOMS; ++i)
        m_rooms[i].Init(g_rooms[i].lpszName, g_rooms[i].target, g_rooms[i].mode, g_rooms[i].temperature);
}

void CMainDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_TREE, m_Tree);
}

LRESULT CMainDlg::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    // SftDarkMode handles WM_CTLCOLOR*, WM_ERASEBKGND and other messages in dark mode
    INT_PTR dmResult;
    if (SftDarkMode_HandleDialogMessage(m_hWnd, message, wParam, lParam, &dmResult))
        return dmResult;
    return CDialog::WindowProc(message, wParam, lParam);
}

// The size of cell pictures is registered before they are used.
void CMainDlg::RegisterPictureSize()
{
    SFTTREE_CELLINFOPARM info;
    int size = MulDiv(9, m_Tree.GetDPI(), 96);

    memset(&info, 0, sizeof(info));
    info.index = -1;
    Sft_SetPictureColorSample(&info.Cell.CellPicture1, size, size, 0, 0);
    m_Tree.SetCellInfo(&info);
}

void CMainDlg::InitTree()
{
    static SFTTREE_COLUMN columns[COLUMNS] = {
        { 130, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Room") },
        { 60, ES_RIGHT, ES_RIGHT | SFTTREE_HEADER_UP, _T("Now") },
        { 80, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Status") },
        { 200, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Last Two Minutes") },
        { 170, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Target") },
        { 80, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Mode") },
    };
    LPSFTTREE_COLUMN_EX lpCols;
    SFTTREE_CONTROL control;
    BYTE keys[256] = { 0 };

    m_Tree.SetPixelScaling(SFTTREE_PIXELSCALING_STRETCH);
    m_Tree.SetAccessibleName(_T("Rooms"));
    m_Tree.SetForwardChildMsgs(TRUE);           // notifications of the combo boxes come to this dialog
    m_Tree.SetColumns(COLUMNS, columns);
    int count = m_Tree.GetColumns(&lpCols);
    for (int i = 0; i < count; ++i) {
        lpCols[i].minWidth = 40;
        lpCols[i].colFlag = SFTTREE_COL_KEEPPOS;
        if (i >= COL_NOW)                       // the settings use the space of the empty cells next to them
            lpCols[i].colFlag |= SFTTREE_COL_MERGE | SFTTREE_COL_MERGEINTO;
    }
    lpCols[COL_STATUS].flag = SFTTREE_BMP_LEFT;
    m_Tree.SetColumns(count, lpCols);
    for (int i = 0; i < COLUMNS; ++i)
        m_Tree.SetHeader(i, columns[i].lpszTitle);

    m_Tree.SetShowHeader(TRUE);
    m_Tree.SetShowHeaderButtons(TRUE);
    m_Tree.SetTreeLineStyle(SFTTREE_TREELINE_AUTOMATIC0);
    m_Tree.SetButtons(SFTTREE_BUTTON_AUTOMATIC3);
    m_Tree.SetShowButtons(TRUE);
    m_Tree.SetShowButton0(TRUE);
    m_Tree.SetShowGrid(TRUE);
    m_Tree.SetGridStyle(SFTTREE_GRID_HORZ);
    m_Tree.SetShowTruncated(TRUE);
    m_Tree.SetOpenEnded(FALSE);
    m_Tree.SetSelectionStyle(SFTTREE_SELECTION_CELL1 | SFTTREE_SELECTION_OUTLINE);
    m_Tree.SetSelectionArea(SFTTREE_SELECTIONAREA_ALL);
    m_Tree.SetUpdateCaretExpandCollapse(FALSE);
    m_Tree.SetDarkMode(SFTTREE_DARKMODE_AUTO);
    m_Tree.SetHighContrastMode(SFTTREE_HIGHCONTRAST_AUTO);
    RegisterPictureSize();

    // the expand buttons stay visible while the controls in the cells have the focus
    control.cbSize = sizeof(control);
    m_Tree.GetControlInfo(&control);
    control.iMouseOverTransitionEffect = SFTTREE_TRANSITION_NONE;
    m_Tree.SetControlInfo(&control);

    keys[VK_TAB] = SFTTREE_HANDLEPURE | SFTTREE_HANDLESHIFT;
    keys[VK_ESCAPE] = SFTTREE_HANDLEPURE;
    m_Tree.SetKeyHandling(keys);

    for (int i = 0; i < ROOMS; ++i) {
        if (g_rooms[i].lpszFloor)
            m_Tree.AddString(g_rooms[i].lpszFloor);
        int index = m_Tree.AddString(m_rooms[i].m_lpszName);
        m_Tree.SetItemLevel(index, LEVEL_ROOM);
        m_Tree.SetItemData(index, (SFTTREE_DWORD_PTR) &m_rooms[i]);
        m_Tree.SetItemExpandable(index, TRUE);
        CreateRoomWindows(index);
    }
    ShowRooms();
    for (int index = m_Tree.GetCount() - 1; index >= 0; --index)
        if (m_Tree.GetItemLevel(index) == LEVEL_FLOOR)
            m_Tree.Expand(index, TRUE, FALSE);
}

BOOL CMainDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    SetIcon(m_hIcon, TRUE);

    InitTree();
    m_Tree.SetCurSel(1);
    m_Tree.SetCaretIndex(1);
    ExpandRoom(1);
    SftDarkMode_ApplyToDialog(m_hWnd);
    m_Layout.Init(this, g_anchors, m_Tree.GetDPI());
    FillWindow();
    CenterWindow();
    SetTimer(1, 1000, NULL);
    m_Tree.SetFocus();
    return FALSE;                       // the focus is set
}

void CMainDlg::OnOK()
{
    // the Enter key doesn't close the dialog
}

// Shows the temperature and the status of each room, and the average and the busy rooms of each floor.
void CMainDlg::ShowRooms()
{
    SFTTREE_CELLINFOPARM info;
    CString strText;
    double sum = 0;
    int rooms = 0, busy = 0;

    for (int index = m_Tree.GetCount() - 1; index >= 0; --index) {
        int level = m_Tree.GetItemLevel(index);
        if (level == LEVEL_ROOM) {
            ROOM* pRoom = GetRoom(index);
            strText.Format(_T("%.1f \xb0\x46"), pRoom->m_temperature);
            m_Tree.SetText(index, COL_NOW, strText);
            m_Tree.SetText(index, COL_STATUS, pRoom->m_boost > 0 ? _T("Boost") : g_status[pRoom->m_status].lpszName);
            memset(&info, 0, sizeof(info));
            info.index = index;
            info.iCol = COL_STATUS;
            m_Tree.GetCellInfo(&info);
            int size = MulDiv(9, m_Tree.GetDPI(), 96);
            Sft_SetPictureColorSample(&info.Cell.CellPicture1, size, size, g_status[pRoom->m_status].color, g_status[pRoom->m_status].color);
            m_Tree.SetCellInfo(&info);
            sum += pRoom->m_temperature;
            ++rooms;
            if (pRoom->m_status == STATUS_HEATING || pRoom->m_status == STATUS_COOLING)
                ++busy;
        } else if (level == LEVEL_FLOOR) {
            strText.Format(_T("%.1f \xb0\x46"), sum / rooms);
            m_Tree.SetText(index, COL_NOW, strText);
            strText.Format(_T("%d of %d active"), busy, rooms);
            m_Tree.SetText(index, COL_STATUS, strText);
            sum = 0;
            rooms = busy = 0;
        }
    }
}

void CMainDlg::OnTimer(UINT_PTR id)
{
    for (int i = 0; i < ROOMS; ++i) {
        m_rooms[i].NextSecond();
        m_rooms[i].chart.Invalidate();
        if (m_rooms[i].settingsDlg.m_hWnd) {
            m_rooms[i].settingsDlg.m_Chart.Invalidate();
            m_rooms[i].settingsDlg.ShowBoost();
        }
    }
    ShowRooms();
}

void CMainDlg::OnModeChanged(UINT id)
{
    ROOM* pRoom = &m_rooms[id - IDC_MODE];
    pRoom->m_mode = pRoom->modeCombo.GetCurSel();
}

/////////////////////////////////////////////////////////////////////////////
// Keyboard

// Moves the focus from the tree control through the controls in the cells of its current item to the Close button.
// Windows would skip the tree control and go through the controls of all items.
void CMainDlg::MoveFocus(BOOL fBack)
{
    CArray<HWND> controls;
    HWND hwndFocus = ::GetFocus();
    INT_PTR next = 0;

    controls.Add(m_Tree);
    for (int col = 0; col < COLUMNS; ++col) {
        SFTTREE_CELLINFOPARM info;
        memset(&info, 0, sizeof(info));
        info.index = m_Tree.GetCaretIndex();
        info.iCol = col;
        m_Tree.GetCellInfo(&info);
        HWND hwndCell = info.Cell.hwndCell;
        if (hwndCell && (GetWindowLong(hwndCell, GWL_STYLE) & WS_TABSTOP))
            controls.Add(hwndCell);
        for (HWND hwnd = hwndCell ? ::GetWindow(hwndCell, GW_CHILD) : NULL; hwnd; hwnd = ::GetWindow(hwnd, GW_HWNDNEXT))
            if ((GetWindowLong(hwnd, GWL_STYLE) & WS_TABSTOP) && ::IsWindowEnabled(hwnd))
                controls.Add(hwnd);
    }
    controls.Add(*GetDlgItem(IDCANCEL));
    for (INT_PTR i = 0; i < controls.GetCount(); ++i)
        if (controls[i] == hwndFocus)
            next = (fBack ? i + controls.GetCount() - 1 : i + 1) % controls.GetCount();
    SendMessage(WM_NEXTDLGCTL, (WPARAM) controls[next], TRUE);
    if (controls[next] != *GetDlgItem(IDCANCEL))    // otherwise it still looks like the default button
        ((CButton*) GetDlgItem(IDCANCEL))->SetButtonStyle(BS_PUSHBUTTON);
}

// The tree control handles Tab and Esc in its child windows, for cell editing. InitTree has asked for these keys.
void CMainDlg::OnKeyInCell()
{
    TCHAR key;
    BYTE mask;
    m_Tree.GetKeyHandling(NULL, &key, &mask);
    if (key == VK_TAB)
        MoveFocus(mask == SFTTREE_HANDLESHIFT);
    else if (::SendMessage(::GetFocus(), CB_GETDROPPEDSTATE, 0, 0))
        ::SendMessage(::GetFocus(), CB_SHOWDROPDOWN, FALSE, 0);
    else
        m_Tree.SetFocus();
}

BOOL CMainDlg::PreTranslateMessage(MSG* pMsg)
{
    // a click on a control in a cell makes its item the current one
    if (pMsg->message == WM_LBUTTONDOWN && ::IsChild(m_Tree, pMsg->hwnd)) {
        CPoint pt = pMsg->pt;
        m_Tree.ScreenToClient(&pt);
        int index = m_Tree.CalcIndexFromPointEx(&pt);
        if (index >= 0 && index < m_Tree.GetCount()) {
            m_Tree.SetCurSel(index);
            m_Tree.SetCaretIndex(index);
        }
    }
    if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_TAB) {
        MoveFocus(GetKeyState(VK_SHIFT) < 0);
        return TRUE;
    }
    return CDialog::PreTranslateMessage(pMsg);
}

/////////////////////////////////////////////////////////////////////////////
// Notifications of the tree control

void CMainDlg::OnButtonClicked()
{
    int index = m_Tree.GetExpandCollapseIndex();
    BOOL fExpanded = m_Tree.GetItemExpand(index);

    if (m_Tree.GetItemLevel(index) == LEVEL_ROOM)
        fExpanded ? CollapseRoom(index) : ExpandRoom(index);
    else if (m_Tree.GetItemLevel(index) == LEVEL_FLOOR)
        fExpanded ? m_Tree.Collapse(index, TRUE) : m_Tree.Expand(index, TRUE, FALSE);
}

void CMainDlg::OnColumnSized()
{
    m_Tree.RecalcHorizontalExtent();
}

// Creates all windows in cells again, for the new DPI or colors.
void CMainDlg::OnTreeChanged()
{
    RegisterPictureSize();
    for (int index = 0; index < m_Tree.GetCount(); ++index)
        if (m_Tree.GetItemLevel(index) == LEVEL_ROOM)
            CreateRoomWindows(index);
        else if (m_Tree.GetItemLevel(index) == LEVEL_SETTINGS)
            CreateSettings(index);
    ShowRooms();
}

/////////////////////////////////////////////////////////////////////////////
// Layout

// The chart column gets the width the other columns leave. The control's pixel values are for 96 DPI,
// so one pixel is left for rounding.
void CMainDlg::FillWindow()
{
    LPSFTTREE_COLUMN_EX lpCols;
    CRect rect;

    int count = m_Tree.GetColumns(&lpCols);
    m_Tree.GetClientRect(&rect);
    m_Tree.RecalcHorizontalExtent();
    int extra = rect.Width() * 96 / m_Tree.GetDPI() - 1 - m_Tree.GetHorizontalExtent();
    if (extra != 0) {
        lpCols[COL_CHART].width = max(100, lpCols[COL_CHART].width + extra);
        m_Tree.SetColumns(count, lpCols);
        m_Tree.RecalcHorizontalExtent();
    }
}

void CMainDlg::OnSize(UINT type, int cx, int cy)
{
    CDialog::OnSize(type, cx, cy);
    if (m_Tree.m_hWnd)
        OnAppLayout(0, 0);
}

void CMainDlg::OnGetMinMaxInfo(MINMAXINFO* lpInfo)
{
    CDialog::OnGetMinMaxInfo(lpInfo);
    if (m_Tree.m_hWnd)
        m_Layout.GetMinSize(m_Tree.GetDPI(), lpInfo->ptMinTrackSize);
}

LRESULT CMainDlg::OnDpiChanged(WPARAM wParam, LPARAM lParam)
{
    PostMessage(WM_APP_LAYOUT);         // after Windows has moved the controls
    return Default();
}

LRESULT CMainDlg::OnAppLayout(WPARAM wParam, LPARAM lParam)
{
    m_Layout.Apply(m_Tree.GetDPI());
    if (m_Tree.GetCount() > 0)
        FillWindow();
    return 0;
}
