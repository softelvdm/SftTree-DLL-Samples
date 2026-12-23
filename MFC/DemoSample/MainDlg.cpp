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

enum { COL_TASK, COL_OWNER, COL_DUE, COL_STATUS, COL_PROGRESS, COLUMNS };
enum { STATUS_NOTSTARTED, STATUS_ACTIVE, STATUS_LATE, STATUS_DONE };

static TASK g_tasks[] = {
    { 0, _T("Contoso Website"), _T("Anna Berg") },
    { 1, _T("Planning"), _T("Anna Berg") },
    { 2, _T("Collect requirements"), _T("Anna Berg"), -41, 100 },
    { 2, _T("Interview customers"), _T("Marco Silva"), -34, 100 },
    { 2, _T("Approve budget"), _T("Joan Keller"), -30, 100 },
    { 1, _T("Design"), _T("Priya Nair") },
    { 2, _T("Page layouts"), _T("Priya Nair"), -12, 100 },
    { 2, _T("Icons and photos"), _T("Priya Nair"), -3, 70 },
    { 2, _T("Accessibility review"), _T("Tom Becker"), 6, 25 },
    { 1, _T("Development"), _T("Marco Silva") },
    { 2, _T("Product catalog"), _T("Marco Silva"), 9, 60 },
    { 2, _T("Shopping cart"), _T("Li Wei"), 16, 35 },
    { 2, _T("Payment service"), _T("Li Wei"), 23, 0 },
    { 0, _T("Fabrikam Annual Report"), _T("Joan Keller") },
    { 1, _T("Financial statements"), _T("Joan Keller") },
    { 2, _T("Income statement"), _T("Joan Keller"), -5, 100 },
    { 2, _T("Balance sheet"), _T("Joan Keller"), -2, 85 },
    { 2, _T("Notes and disclosures"), _T("Omar Haddad"), 4, 40 },
    { 1, _T("Letter to shareholders"), _T("Omar Haddad"), 8, 10 },
    { 1, _T("Print and distribute"), _T("Tom Becker"), 28, 0 },
    { 0, _T("Northwind Warehouse Move"), _T("Tom Becker") },
    { 1, _T("Inventory"), _T("Li Wei") },
    { 2, _T("Count stock"), _T("Li Wei"), -8, 100 },
    { 2, _T("Label shelves"), _T("Omar Haddad"), 2, 50 },
    { 1, _T("Moving company"), _T("Tom Becker") },
    { 2, _T("Compare quotes"), _T("Tom Becker"), -15, 100 },
    { 2, _T("Sign contract"), _T("Tom Becker"), -1, 0 },
    { 1, _T("Moving day"), _T("Tom Becker"), 35, 0 },
};
#define TASKS   _countof(g_tasks)

static const struct {
    LPCTSTR lpszName;
    COLORREF color;                     // color sample in the Status column
    COLORREF barLight, barDark;         // progress bar, dimmed so the text on it stays readable
} g_status[] = {
    { _T("Not started"), RGB(138, 138, 138), RGB(225, 225, 225), RGB(70, 70, 70) },
    { _T("In progress"), RGB(40, 130, 220), RGB(185, 217, 249), RGB(24, 78, 130) },
    { _T("Late"), RGB(215, 65, 65), RGB(250, 205, 205), RGB(125, 40, 40) },
    { _T("Done"), RGB(50, 150, 70), RGB(195, 232, 203), RGB(28, 92, 44) },
};

static int TaskStatus(LPTASK lpTask)
{
    if (lpTask->progress >= 100)
        return STATUS_DONE;
    if (lpTask->due < 0)
        return STATUS_LATE;
    return lpTask->progress > 0 ? STATUS_ACTIVE : STATUS_NOTSTARTED;
}

LPTASK CMainDlg::GetTask(int index)
{
    return (LPTASK) m_Tree.GetItemData(index);
}

static CString FormatDue(int days)
{
    TCHAR szText[80] = { 0 };
    FILETIME ft;
    ULARGE_INTEGER t;
    SYSTEMTIME st;

    GetLocalTime(&st);
    SystemTimeToFileTime(&st, &ft);
    t.LowPart = ft.dwLowDateTime;
    t.HighPart = ft.dwHighDateTime;
    t.QuadPart += (LONGLONG) days * 24 * 60 * 60 * 10000000;
    ft.dwLowDateTime = t.LowPart;
    ft.dwHighDateTime = t.HighPart;
    FileTimeToSystemTime(&ft, &st);
    GetDateFormat(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &st, NULL, szText, 80);
    return szText;
}

/////////////////////////////////////////////////////////////////////////////
// Pictures and Fonts

// Windows' own icons are available in every size, so they are sharp at any DPI.
static HICON LoadStockIcon(SHSTOCKICONID id, int size)
{
    SHSTOCKICONINFO info;
    HICON hIcon = NULL;

    memset(&info, 0, sizeof(info));
    info.cbSize = sizeof(info);
    if (SUCCEEDED(SHGetStockIconInfo(id, SHGSI_ICONLOCATION, &info)))
        SHDefExtractIconW(info.szPath, info.iIcon, 0, &hIcon, NULL, (UINT) size);
    return hIcon;
}

int CMainDlg::Scale(int pixels)
{
    return MulDiv(pixels, m_Tree.GetDPI(), 96);
}

// Loads the pictures and the bold font for the monitor that shows the tree control.
void CMainDlg::LoadResources()
{
    static const SHSTOCKICONID ids[3] = { SIID_FOLDER, SIID_FOLDEROPEN, SIID_DOCNOASSOC };
    int size = Scale(16);
    LOGFONT lf;

    for (int i = 0; i < 3; ++i)
        m_hIcons[i] = LoadStockIcon(ids[i], size);

    m_Tree.GetFont()->GetLogFont(&lf);
    lf.lfWeight = FW_BOLD;
    m_hBoldFont = CreateFontIndirect(&lf);
}

static void FreeResources(HICON hIcons[3], HFONT hBoldFont)
{
    for (int i = 0; i < 3; ++i)
        if (hIcons[i])
            DestroyIcon(hIcons[i]);
    if (hBoldFont)
        DeleteObject(hBoldFont);
}

/////////////////////////////////////////////////////////////////////////////
// Items

// Shows a task's data in its item.
void CMainDlg::ShowTask(int index)
{
    LPTASK lpTask = GetTask(index);
    BOOL fParent = m_Tree.GetDependentCount(index, FALSE) > 0;
    BOOL fBold = fParent && IsDlgButtonChecked(IDC_BOLDPARENTS) == BST_CHECKED;
    int status = TaskStatus(lpTask);
    CString strText;
    SFT_PICTURE picture;

    m_Tree.SetText(index, COL_DUE, FormatDue(lpTask->due));
    m_Tree.SetText(index, COL_STATUS, g_status[status].lpszName);
    strText.Format(_T("%d%%"), lpTask->progress);
    m_Tree.SetText(index, COL_PROGRESS, strText);

    for (int col = 0; col < COLUMNS; ++col) {
        SFTTREE_CELLINFOPARM info;
        memset(&info, 0, sizeof(info));
        info.index = index;
        info.iCol = col;
        m_Tree.GetCellInfo(&info);
        info.Cell.hFont = fBold ? m_hBoldFont : NULL;
        if (col == COL_STATUS) {
            if (IsDlgButtonChecked(IDC_STATUSCOLORS) == BST_CHECKED) {
                int size = Scale(9);
                Sft_SetPictureColorSample(&info.Cell.CellPicture1, size, size, g_status[status].color, g_status[status].color);
            } else
                Sft_ClearPicture(&info.Cell.CellPicture1);
        } else if (col == COL_PROGRESS) {
            COLORREF color = m_Tree.IsDarkModeActive() ? g_status[status].barDark : g_status[status].barLight;
            // high contrast uses system colors, which can leave the text on the bar hard to read
            BOOL fShow = IsDlgButtonChecked(IDC_PROGRESS) == BST_CHECKED;
            info.Cell.progressVal = lpTask->progress;
            info.Cell.progressMax = fShow ? 100 : 0;
            info.Cell.colorProgress = info.Cell.colorProgressEnd = color;
        }
        m_Tree.SetCellInfo(&info);
    }

    if (IsDlgButtonChecked(IDC_CHECKBOXES) == BST_CHECKED) {
        int size = Scale(14);
        Sft_InitPicture(&picture);
        if (fParent && lpTask->progress > 0 && lpTask->progress < 100)
            Sft_SetPictureCheckBox3(&picture, -1, size, size, TRUE);
        else
            Sft_SetPictureCheckBox(&picture, lpTask->progress >= 100, size, size, TRUE);
        m_Tree.SetItemLabelPicture(index, &picture);
    }
}

// Calculates the parent items from their tasks, from the last item to the first, so children come before their parents.
void CMainDlg::UpdateItems()
{
    int index, tasks = 0, done = 0, total = 0;
    CString strText;

    m_Tree.SetRedraw(FALSE);
    for (index = m_Tree.GetCount() - 1; index >= 0; --index) {
        int child = m_Tree.GetDependent(index, SFTTREE_DEPENDENT_FIRST);
        LPTASK lpTask = GetTask(index);
        if (child >= 0) {
            int count = 0, progress = 0, due = INT_MIN;
            for ( ; child >= 0; child = m_Tree.GetSibling(child, SFTTREE_SIBLING_NEXT)) {
                LPTASK lpChild = GetTask(child);
                progress += lpChild->progress;
                due = max(due, lpChild->due);
                ++count;
            }
            lpTask->progress = progress / count;
            lpTask->due = due;
        } else {
            ++tasks;
            total += lpTask->progress;
            if (lpTask->progress >= 100)
                ++done;
        }
        ShowTask(index);
    }
    strText.Format(_T("%d tasks"), tasks);
    m_Tree.SetFooter(COL_TASK, strText);
    strText.Format(_T("%d done"), done);
    m_Tree.SetFooter(COL_STATUS, strText);
    strText.Format(_T("%d%%"), total / tasks);
    m_Tree.SetFooter(COL_PROGRESS, strText);
    m_Tree.SetRedraw(TRUE);
    m_Tree.Invalidate();
}

// A check box marks a task, or all tasks of a parent item, as done or not started.
void CMainDlg::ToggleDone(int index)
{
    int last;
    int progress;

    if (index < 0)
        return;
    progress = GetTask(index)->progress >= 100 ? 0 : 100;
    last = index + m_Tree.GetDependentCount(index, TRUE);
    for (int i = index; i <= last; ++i)
        GetTask(i)->progress = progress;
    UpdateItems();
}

void CMainDlg::ShowSelection()
{
    CString strText;
    int index = m_Tree.GetCurSel();

    if (index >= 0) {
        LPTASK lpTask = GetTask(index);
        strText.Format(_T("Selected: %s, %s, due %s, %s, %d%%"), lpTask->lpszTask, lpTask->lpszOwner, FormatDue(lpTask->due),
            g_status[TaskStatus(lpTask)].lpszName, lpTask->progress);
    } else
        strText = _T("Selected: (none)");
    SetDlgItemText(IDC_SELECTION, strText);
}

/////////////////////////////////////////////////////////////////////////////
// Sort Order

static int g_sortCol;
static BOOL g_fAscending;

static int CALLBACK CompareTasks(HWND hwndTree, LPCTSTR lpszText1, LPCTSTR lpszText2, SFTTREE_DWORD_PTR data1, SFTTREE_DWORD_PTR data2)
{
    LPTASK lpTask1 = (LPTASK) data1, lpTask2 = (LPTASK) data2;
    int diff;

    switch (g_sortCol) {
    case COL_DUE: diff = lpTask1->due - lpTask2->due; break;
    case COL_STATUS: diff = TaskStatus(lpTask1) - TaskStatus(lpTask2); break;
    case COL_PROGRESS: diff = lpTask1->progress - lpTask2->progress; break;
    default: diff = lstrcmpi(lpszText1, lpszText2); break;
    }
    return g_fAscending ? diff : -diff;
}

// SortDependents sorts one level, so it is called for every parent item.
void CMainDlg::SortTasks(int parent)
{
    int child;

    m_Tree.SortDependents(parent, g_sortCol, CompareTasks);
    child = parent < 0 ? 0 : m_Tree.GetDependent(parent, SFTTREE_DEPENDENT_FIRST);
    for ( ; child >= 0; child = m_Tree.GetSibling(child, SFTTREE_SIBLING_NEXT))
        if (m_Tree.GetDependentCount(child, FALSE) > 0)
            SortTasks(child);
}

void CMainDlg::OnHeaderClicked()
{
    SFTTREE_DWORD_PTR selected;
    int index = m_Tree.GetCurSel();

    m_Tree.SetHeaderButton(-1);  // the button isn't pressed any more
    if (!m_Tree.GetSortColumn1(g_sortCol, g_fAscending))
        return;

    // sorting drops the selection, so the same task is selected again afterwards
    selected = index >= 0 ? m_Tree.GetItemData(index) : 0;
    m_Tree.SetRedraw(FALSE);
    SortTasks(-1);
    for (index = 0; selected && index < m_Tree.GetCount(); ++index)
        if (m_Tree.GetItemData(index) == selected) {
            m_Tree.SetCurSel(index);
            m_Tree.MakeRowVisible(index);
            break;
        }
    m_Tree.SetRedraw(TRUE);
    m_Tree.Invalidate();
}

/////////////////////////////////////////////////////////////////////////////
// Options

static LPCTSTR g_modes[] = { _T("Off"), _T("On"), _T("Auto") };
static LPCTSTR g_treeLines[] = { _T("Automatic"), _T("None"), _T("Solid"), _T("Dotted"), _T("Dotted, all levels") };
static const int g_treeLineStyles[] = {
    SFTTREE_TREELINE_AUTOMATIC0, SFTTREE_TREELINE_NONE, SFTTREE_TREELINE_SOLID, SFTTREE_TREELINE_DOT, SFTTREE_TREELINE_DOT0,
};
static LPCTSTR g_buttons[] = { _T("Windows Explorer"), _T("Windows theme"), _T("Simple"), _T("Standard"), _T("Large"), _T("None") };
static LPCTSTR g_grids[] = { _T("None"), _T("Horizontal"), _T("Vertical"), _T("Both"), _T("Horizontal, dotted"), _T("Both, dotted") };
static const int g_gridStyles[] = { -1, SFTTREE_GRID_HORZ, SFTTREE_GRID_VERT, SFTTREE_GRID_BOTH, SFTTREE_GRID_HORZ_DOT, SFTTREE_GRID_BOTH_DOT };
static LPCTSTR g_selections[] = {
    _T("All cells, outlined"), _T("First cell, outlined"), _T("Entire item"), _T("All cells"), _T("First cell"),
};
static const int g_selectionStyles[] = {
    SFTTREE_SELECTION_CELLS | SFTTREE_SELECTION_OUTLINE, SFTTREE_SELECTION_CELL1 | SFTTREE_SELECTION_OUTLINE,
    SFTTREE_SELECTION_ALL, SFTTREE_SELECTION_CELLS, SFTTREE_SELECTION_CELL1,
};
static LPCTSTR g_noFocus[] = { _T("Selection"), _T("Frame"), _T("Nothing") };
static LPCTSTR g_highlights[] = { _T("None"), _T("First column"), _T("All columns") };
static LPCTSTR g_rowHeaders[] = { _T("None"), _T("Numbers"), _T("Numbers, buttons") };
static const int g_rowHeaderStyles[] = { SFTTREE_ROWSTYLE_NONE, SFTTREE_ROWSTYLE_TITLECOUNT1, SFTTREE_ROWSTYLE_BUTTONCOUNT1 };

void CMainDlg::SetItemPictures(BOOL fShow)
{
    SFT_PICTURE pictures[3];

    for (int i = 0; i < 3; ++i) {
        Sft_InitPicture(&pictures[i]);
        Sft_SetPictureIcon(&pictures[i], m_hIcons[i]);
    }
    m_Tree.SetPictures(fShow ? pictures : NULL);
}

// The size of check boxes and cell pictures is registered before they are used.
void CMainDlg::RegisterPictureSizes()
{
    SFTTREE_CELLINFOPARM info;
    SFT_PICTURE picture;
    int size = Scale(14);

    Sft_InitPicture(&picture);
    Sft_SetPictureCheckBox(&picture, 0, size, size, TRUE);
    m_Tree.SetItemLabelPicture(-1, IsDlgButtonChecked(IDC_CHECKBOXES) ? &picture : NULL);

    memset(&info, 0, sizeof(info));
    info.index = -1;
    size = Scale(9);
    Sft_SetPictureColorSample(&info.Cell.CellPicture1, size, size, 0, 0);
    m_Tree.SetCellInfo(&info);
}

// Colors set by the application are used as given in dark mode too, so there is one for each mode.
void CMainDlg::SetAlternateColor(BOOL fOn)
{
    SFTTREE_COLORS colors;
    m_Tree.GetCtlColors(&colors);
    colors.colorOddBg = !fOn ? SFTTREE_NOCOLOR : m_Tree.IsDarkModeActive() ? RGB(41, 41, 41) : RGB(244, 247, 250);
    m_Tree.SetCtlColors(&colors);
}

void CMainDlg::SetColumnTooltips(BOOL fOn)
{
    LPSFTTREE_COLUMN_EX lpCols;
    int count = m_Tree.GetColumns(&lpCols);

    for (int col = 0; col < count; ++col) {
        if (fOn)
            lpCols[col].style |= SFTTREE_TOOLTIP;
        else
            lpCols[col].style &= ~SFTTREE_TOOLTIP;
    }
    m_Tree.SetColumns(count, lpCols);
    m_Tree.SetScrollTips(fOn);
}

void CMainDlg::OnOption(UINT id)
{
    int sel = max(0, ((CComboBox*) GetDlgItem(id))->GetCurSel());
    BOOL fChecked = IsDlgButtonChecked(id);

    switch (id) {
    case IDC_DARKMODE:
        m_Tree.SetDarkMode(sel);
        SetAlternateColor(IsDlgButtonChecked(IDC_ALTERNATE));
        UpdateItems();
        break;
    case IDC_HIGHCONTRAST:
        m_Tree.SetHighContrastMode(sel);
        UpdateItems();
        break;
    case IDC_TREELINES:
        m_Tree.SetTreeLineStyle(g_treeLineStyles[sel]);
        break;
    case IDC_BUTTONS: {
        HBITMAP buttons[] = { SFTTREE_BUTTON_AUTOMATIC3, SFTTREE_BUTTON_AUTOMATIC2, SFTTREE_BUTTON_SIMPLE, SFTTREE_BUTTON_STANDARD, SFTTREE_BUTTON_LARGE };
        BOOL fShow = sel < _countof(buttons);
        if (fShow)
            m_Tree.SetButtons(buttons[sel]);
        m_Tree.SetShowButtons(fShow);
        m_Tree.SetShowButton0(fShow);
        break;
     }
    case IDC_GRID:
        m_Tree.SetShowGrid(g_gridStyles[sel] >= 0);
        if (g_gridStyles[sel] >= 0)
            m_Tree.SetGridStyle(g_gridStyles[sel]);
        break;
    case IDC_SELSTYLE:
        m_Tree.SetSelectionStyle(g_selectionStyles[sel]);
        break;
    case IDC_NOFOCUS:
        m_Tree.SetNoFocusStyle(sel);
        break;
    case IDC_HIGHLIGHT: {
        SFTTREE_CONTROL control;
        control.cbSize = sizeof(control);
        m_Tree.GetControlInfo(&control);
        control.iFlybyStyle = sel;
        m_Tree.SetControlInfo(&control);
        break;
     }
    case IDC_ROWHEADERS:
        m_Tree.SetShowRowHeader(g_rowHeaderStyles[sel]);
        m_Tree.MakeRowHeaderOptimal();
        break;
    case IDC_HEADERS:
        m_Tree.SetShowHeader(fChecked);
        break;
    case IDC_FOOTERS:
        m_Tree.SetShowFooter(fChecked);
        break;
    case IDC_PICTURES:
        SetItemPictures(fChecked);
        break;
    case IDC_CHECKBOXES:
        RegisterPictureSizes();
        UpdateItems();
        break;
    case IDC_STATUSCOLORS:
    case IDC_PROGRESS:
    case IDC_BOLDPARENTS:
        UpdateItems();
        break;
    case IDC_ALTERNATE:
        SetAlternateColor(fChecked);
        break;
    case IDC_REORDER:
        m_Tree.SetReorderColumns(fChecked);
        break;
    case IDC_SORT:
        m_Tree.ResetSortIndicators();
        m_Tree.EnableSortIndicators(fChecked, fChecked);
        break;
    case IDC_TOOLTIPS:
        SetColumnTooltips(fChecked);
        break;
    case IDC_THEMES:
        m_Tree.SetUseThemes(fChecked);
        break;
    }
}

/////////////////////////////////////////////////////////////////////////////
// Initialization

void CMainDlg::InitTree()
{
    static SFTTREE_COLUMN columns[COLUMNS] = {
        { 125, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Task") },
        { 82, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Owner") },
        { 78, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Due") },
        { 90, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Status") },
        { 70, ES_RIGHT, ES_RIGHT | SFTTREE_HEADER_UP, _T("Progress") },
    };
    LPSFTTREE_COLUMN_EX lpCols;
    SFTTREE_CONTROL control;
    int count;

    // Pixel values, such as column widths, are for 96 DPI; the pictures are loaded in the size needed
    m_Tree.SetPixelScaling(SFTTREE_PIXELSCALING_STRETCH);
    m_Tree.SetAccessibleName(_T("Projects"));
    LoadResources();

    m_Tree.SetColumns(COLUMNS, columns);
    count = m_Tree.GetColumns(&lpCols);
    for (int i = 0; i < count; ++i)
        lpCols[i].minWidth = 30;
    lpCols[COL_PROGRESS].styleFooterTitle = ES_RIGHT | SFTTREE_HEADER_UP;
    lpCols[COL_STATUS].flag = SFTTREE_BMP_LEFT;
    m_Tree.SetColumns(count, lpCols);
    for (int i = 0; i < COLUMNS; ++i)
        m_Tree.SetHeader(i, columns[i].lpszTitle);
    m_Tree.SetOpenEnded(FALSE);
    m_Tree.SetShowHeaderButtons(TRUE);
    m_Tree.SetShowTruncated(TRUE);
    m_Tree.SetSelectionArea(SFTTREE_SELECTIONAREA_ALL);
    m_Tree.SetUpdateCaretExpandCollapse(FALSE);
    m_Tree.SetCharSearchMode(SFTTREE_CHARSEARCH_ALLCHARSWRAP2, -1);

    // the expand buttons stay visible while the options have the focus
    control.cbSize = sizeof(control);
    m_Tree.GetControlInfo(&control);
    control.iMouseOverTransitionEffect = SFTTREE_TRANSITION_NONE;
    m_Tree.SetControlInfo(&control);

    for (int i = 0; i < TASKS; ++i) {
        int index = m_Tree.AddString(g_tasks[i].lpszTask);
        m_Tree.SetItemLevel(index, g_tasks[i].level);
        m_Tree.SetText(index, COL_OWNER, g_tasks[i].lpszOwner);
        m_Tree.SetItemData(index, (SFTTREE_DWORD_PTR) &g_tasks[i]);
    }
}

void CMainDlg::InitOptions()
{
    static const int checked[] = {
        IDC_HEADERS, IDC_FOOTERS, IDC_PICTURES, IDC_CHECKBOXES, IDC_STATUSCOLORS, IDC_PROGRESS, IDC_BOLDPARENTS, IDC_REORDER, IDC_SORT,
        IDC_TOOLTIPS, IDC_THEMES,
    };
    int id;

    FillCombo(IDC_DARKMODE, g_modes, 3, SFTTREE_DARKMODE_AUTO);
    FillCombo(IDC_HIGHCONTRAST, g_modes, 3, SFTTREE_HIGHCONTRAST_AUTO);
    FillCombo(IDC_TREELINES, g_treeLines, 5, 0);
    FillCombo(IDC_BUTTONS, g_buttons, 6, 0);
    FillCombo(IDC_GRID, g_grids, 6, 1);
    FillCombo(IDC_SELSTYLE, g_selections, 5, 0);
    FillCombo(IDC_NOFOCUS, g_noFocus, 3, SFTTREE_NOFOCUS_KEEPSEL);
    FillCombo(IDC_HIGHLIGHT, g_highlights, 3, SFTTREE_FLYBY_ALLCOLUMNS);
    FillCombo(IDC_ROWHEADERS, g_rowHeaders, 3, 0);
    for (int i = 0; i < _countof(checked); ++i)
        CheckDlgButton(checked[i], BST_CHECKED);

    for (id = IDC_DARKMODE; id <= IDC_ROWHEADERS; ++id)
        OnOption(id);
    for (id = IDC_HEADERS; id <= IDC_THEMES; ++id)
        OnOption(id);

    SetDlgItemText(IDC_HELPTEXT,
        _T("Click a column header to sort by it, and drag headers to move or resize columns. A click on a check box or the ")
        _T("Space key marks a task, or all tasks of a parent item, as done. Double-click the edge of a header to fit its column."));
}

/////////////////////////////////////////////////////////////////////////////
// Layout

// How far the edges of the controls move when the dialog grows, in percent of its additional width and height
static const CDialogLayout::ANCHOR g_anchors[] = {
    { IDC_TREE, 0, 0, 100, 100 },
    { IDC_SELECTION, 0, 100, 100, 100 },
    { IDC_HELPTEXT, 0, 100, 100, 100 },
    { IDCANCEL, 100, 100, 100, 100 },
    { 0, 100, 0, 100, 0 },              // all others
};

/////////////////////////////////////////////////////////////////////////////
// Tree Events

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

BEGIN_MESSAGE_MAP(CMainDlg, CDialog)
    ON_CONTROL_RANGE(CBN_SELCHANGE, IDC_DARKMODE, IDC_ROWHEADERS, OnOption)
    ON_CONTROL_RANGE(BN_CLICKED, IDC_HEADERS, IDC_THEMES, OnOption)
    ON_BN_CLICKED(IDC_EXPANDALL, OnExpandAll)
    ON_BN_CLICKED(IDC_COLLAPSEALL, OnCollapseAll)
    ON_BN_CLICKED(IDC_FITCOLUMNS, OnFitColumns)
    ON_SFTTREEN_SELCHANGE(IDC_TREE, OnSelectionChanged)
    ON_SFTTREEN_CARETCHANGE(IDC_TREE, OnSelectionChanged)
    ON_SFTTREEN_LBUTTONDOWN_BUTTON(IDC_TREE, OnButtonClicked)
    ON_SFTTREEN_LBUTTONDBLCLK_BUTTON(IDC_TREE, OnButtonClicked)
    ON_SFTTREEN_LBUTTONDBLCLK_TEXT(IDC_TREE, OnButtonClicked)
    ON_SFTTREEN_EXPANDALL(IDC_TREE, OnExpandDependents)
    ON_SFTTREEN_LBUTTONDOWN_LABEL(IDC_TREE, OnLabelClicked)
    ON_SFTTREEN_LBUTTONDBLCLK_LABEL(IDC_TREE, OnLabelClicked)
    ON_SFTTREEN_LBUTTONDOWN_COLUMN_HEADER(IDC_TREE, OnHeaderClicked)
    ON_SFTTREEN_LBUTTONDBLCLK_COLUMN_HEADER(IDC_TREE, OnHeaderClicked)
    ON_SFTTREEN_LBUTTONDOWN_COLUMN_FOOTER(IDC_TREE, OnFooterClicked)
    ON_SFTTREEN_LBUTTONDBLCLK_COLUMN_FOOTER(IDC_TREE, OnFooterClicked)
    ON_SFTTREEN_LBUTTONDBLCLK_COLUMNRES(IDC_TREE, OnColumnEdgeDblClk)
    ON_CONTROL(SFTTREEN_DARKMODE_CHANGED, IDC_TREE, OnColorsChanged)
    ON_CONTROL(SFTTREEN_HIGHCONTRAST_CHANGED, IDC_TREE, OnColorsChanged)
    ON_CONTROL(SFTTREEN_DPI_CHANGED, IDC_TREE, OnTreeDpiChanged)
    ON_WM_VKEYTOITEM()
    ON_WM_DESTROY()
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_MESSAGE(WM_DPICHANGED, OnDpiChanged)
    ON_MESSAGE(WM_APP_LAYOUT, OnAppLayout)
END_MESSAGE_MAP()

CMainDlg::CMainDlg(CWnd* pParent) : CDialog(CMainDlg::IDD, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    memset(m_hIcons, 0, sizeof(m_hIcons));
    m_hBoldFont = NULL;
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

BOOL CMainDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    SetIcon(m_hIcon, TRUE);

    InitTree();
    InitOptions();
    m_Tree.SetCurSel(0);
    ShowSelection();
    SftDarkMode_ApplyToDialog(m_hWnd);
    m_Layout.Init(this, g_anchors, m_Tree.GetDPI());
    CenterWindow();
    return TRUE;
}

void CMainDlg::OnOK()
{
    // the Enter key doesn't close the dialog
}

void CMainDlg::OnDestroy()
{
    FreeResources(m_hIcons, m_hBoldFont);
    CDialog::OnDestroy();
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
    return 0;
}

void CMainDlg::FillCombo(int id, LPCTSTR* lpszItems, int count, int sel)
{
    CComboBox* pCombo = (CComboBox*) GetDlgItem(id);
    for (int i = 0; i < count; ++i)
        pCombo->AddString(lpszItems[i]);
    pCombo->SetCurSel(sel);
}

void CMainDlg::OnExpandAll()
{
    m_Tree.Expand(-1, TRUE, TRUE);
}

void CMainDlg::OnCollapseAll()
{
    m_Tree.Collapse(-1);
}

void CMainDlg::OnFitColumns()
{
    m_Tree.MakeColumnOptimal();
    m_Tree.MakeRowHeaderOptimal();
    m_Tree.RecalcHorizontalExtent();
}

/////////////////////////////////////////////////////////////////////////////
// Notifications of the tree control

void CMainDlg::OnSelectionChanged()
{
    ShowSelection();
}

// The application decides what a click on an expand/collapse button does.
void CMainDlg::OnButtonClicked()
{
    int index = m_Tree.GetExpandCollapseIndex();
    if (m_Tree.GetItemExpand(index))
        m_Tree.Collapse(index);
    else
        m_Tree.Expand(index, TRUE, GetKeyState(VK_CONTROL) < 0);
}

void CMainDlg::OnExpandDependents()
{
    m_Tree.Expand(m_Tree.GetExpandCollapseIndex(), TRUE, TRUE);
}

void CMainDlg::OnLabelClicked()
{
    ToggleDone(m_Tree.GetCaretIndex());
    ShowSelection();
}

void CMainDlg::OnFooterClicked()
{
    m_Tree.SetFooterButton(-1);         // the button isn't pressed any more
}

void CMainDlg::OnColumnEdgeDblClk()
{
    int col = m_Tree.GetResizeColumn();
    if (col >= 0) {
        m_Tree.MakeColumnOptimal(col);
        m_Tree.RecalcHorizontalExtent();
    }
}

void CMainDlg::OnColorsChanged()
{
    SetAlternateColor(IsDlgButtonChecked(IDC_ALTERNATE));
    UpdateItems();
}

void CMainDlg::OnTreeDpiChanged()
{
    HICON hIcons[3] = { m_hIcons[0], m_hIcons[1], m_hIcons[2] };
    HFONT hBoldFont = m_hBoldFont;
    LoadResources();
    SetItemPictures(IsDlgButtonChecked(IDC_PICTURES));
    RegisterPictureSizes();
    UpdateItems();
    FreeResources(hIcons, hBoldFont);
}

int CMainDlg::OnVKeyToItem(UINT vk, CListBox* pTree, UINT index)
{
    if (vk == VK_SPACE && IsDlgButtonChecked(IDC_CHECKBOXES)) {
        ToggleDone(m_Tree.GetCaretIndex());
        ShowSelection();
        return -2;                      // handled
    }
    return -1;                          // default action
}
