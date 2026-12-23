/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/
/* SftTree/DLL 8.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0-reference.txt - see AGENTS.md. */

#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>

#include "SftTree.h"                    /* SftTree/DLL Header File */

#define SFTDARKMODE_IMPLEMENTATION
#include "SftDarkMode.h"                /* Dark mode support */

#include "resource.h"                   // application resources

#define WM_APP_LAYOUT   (WM_APP + 1)

HINSTANCE g_hInst;                      // App Instance Handle

/**********************************************************************/
/*                               Data                                 */
/**********************************************************************/

enum { COL_TASK, COL_OWNER, COL_DUE, COL_STATUS, COL_PROGRESS, COLUMNS };
enum { STATUS_NOTSTARTED, STATUS_ACTIVE, STATUS_LATE, STATUS_DONE };

typedef struct tagTask {
    int level;
    LPCTSTR lpszTask;
    LPCTSTR lpszOwner;
    int due;                            // days from today; parent items show the latest date of their tasks
    int progress;                       // percent; parent items show the average of their tasks
} TASK, * LPTASK;

static TASK g_tasks[] = {
    { 0, TEXT("Contoso Website"), TEXT("Anna Berg") },
    { 1, TEXT("Planning"), TEXT("Anna Berg") },
    { 2, TEXT("Collect requirements"), TEXT("Anna Berg"), -41, 100 },
    { 2, TEXT("Interview customers"), TEXT("Marco Silva"), -34, 100 },
    { 2, TEXT("Approve budget"), TEXT("Joan Keller"), -30, 100 },
    { 1, TEXT("Design"), TEXT("Priya Nair") },
    { 2, TEXT("Page layouts"), TEXT("Priya Nair"), -12, 100 },
    { 2, TEXT("Icons and photos"), TEXT("Priya Nair"), -3, 70 },
    { 2, TEXT("Accessibility review"), TEXT("Tom Becker"), 6, 25 },
    { 1, TEXT("Development"), TEXT("Marco Silva") },
    { 2, TEXT("Product catalog"), TEXT("Marco Silva"), 9, 60 },
    { 2, TEXT("Shopping cart"), TEXT("Li Wei"), 16, 35 },
    { 2, TEXT("Payment service"), TEXT("Li Wei"), 23, 0 },
    { 0, TEXT("Fabrikam Annual Report"), TEXT("Joan Keller") },
    { 1, TEXT("Financial statements"), TEXT("Joan Keller") },
    { 2, TEXT("Income statement"), TEXT("Joan Keller"), -5, 100 },
    { 2, TEXT("Balance sheet"), TEXT("Joan Keller"), -2, 85 },
    { 2, TEXT("Notes and disclosures"), TEXT("Omar Haddad"), 4, 40 },
    { 1, TEXT("Letter to shareholders"), TEXT("Omar Haddad"), 8, 10 },
    { 1, TEXT("Print and distribute"), TEXT("Tom Becker"), 28, 0 },
    { 0, TEXT("Northwind Warehouse Move"), TEXT("Tom Becker") },
    { 1, TEXT("Inventory"), TEXT("Li Wei") },
    { 2, TEXT("Count stock"), TEXT("Li Wei"), -8, 100 },
    { 2, TEXT("Label shelves"), TEXT("Omar Haddad"), 2, 50 },
    { 1, TEXT("Moving company"), TEXT("Tom Becker") },
    { 2, TEXT("Compare quotes"), TEXT("Tom Becker"), -15, 100 },
    { 2, TEXT("Sign contract"), TEXT("Tom Becker"), -1, 0 },
    { 1, TEXT("Moving day"), TEXT("Tom Becker"), 35, 0 },
};
#define TASKS   ((int) (sizeof(g_tasks) / sizeof(g_tasks[0])))

static const struct {
    LPCTSTR lpszName;
    COLORREF color;                     // color sample in the Status column
    COLORREF barLight, barDark;         // progress bar, dimmed so the text on it stays readable
} g_status[] = {
    { TEXT("Not started"), RGB(138, 138, 138), RGB(225, 225, 225), RGB(70, 70, 70) },
    { TEXT("In progress"), RGB(40, 130, 220), RGB(185, 217, 249), RGB(24, 78, 130) },
    { TEXT("Late"), RGB(215, 65, 65), RGB(250, 205, 205), RGB(125, 40, 40) },
    { TEXT("Done"), RGB(50, 150, 70), RGB(195, 232, 203), RGB(28, 92, 44) },
};

static int TaskStatus(LPTASK lpTask)
{
    if (lpTask->progress >= 100)
        return STATUS_DONE;
    if (lpTask->due < 0)
        return STATUS_LATE;
    return lpTask->progress > 0 ? STATUS_ACTIVE : STATUS_NOTSTARTED;
}

static LPTASK GetTask(HWND hwndTree, int index)
{
    return (LPTASK) SftTree_GetItemData(hwndTree, index);
}

static void FormatDue(int days, LPTSTR lpszText, int cchMax)
{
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
    if (!GetDateFormat(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &st, NULL, lpszText, cchMax))
        lpszText[0] = 0;
}

/**********************************************************************/
/*                       Pictures and Fonts                           */
/**********************************************************************/

static HICON g_hIcons[3];               // expandable, expanded and leaf items
static HFONT g_hBoldFont;               // parent items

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

static int Scale(HWND hwndTree, int pixels)
{
    return MulDiv(pixels, SftTree_GetDPI(hwndTree), 96);
}

// Loads the pictures and the bold font for the monitor that shows the tree control.
static void LoadResources(HWND hwndTree)
{
    static const SHSTOCKICONID ids[3] = { SIID_FOLDER, SIID_FOLDEROPEN, SIID_DOCNOASSOC };
    int size = Scale(hwndTree, 16);
    LOGFONT lf;
    int i;

    for (i = 0; i < 3; ++i)
        g_hIcons[i] = LoadStockIcon(ids[i], size);

    GetObject((HFONT) SendMessage(hwndTree, WM_GETFONT, 0, 0), sizeof(lf), &lf);
    lf.lfWeight = FW_BOLD;
    g_hBoldFont = CreateFontIndirect(&lf);
}

static void FreeResources(HICON hIcons[3], HFONT hBoldFont)
{
    int i;
    for (i = 0; i < 3; ++i)
        if (hIcons[i])
            DestroyIcon(hIcons[i]);
    if (hBoldFont)
        DeleteObject(hBoldFont);
}

/**********************************************************************/
/*                              Items                                 */
/**********************************************************************/

// Shows a task's data in its item.
static void ShowTask(HWND hwndDlg, int index)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    LPTASK lpTask = GetTask(hwndTree, index);
    BOOL fParent = SftTree_GetDependentCount(hwndTree, index, FALSE) > 0;
    BOOL fBold = fParent && IsDlgButtonChecked(hwndDlg, IDC_BOLDPARENTS) == BST_CHECKED;
    int status = TaskStatus(lpTask);
    TCHAR szText[80];
    SFT_PICTURE picture;
    int col;

    FormatDue(lpTask->due, szText, 80);
    SftTree_SetTextCol(hwndTree, index, COL_DUE, szText);
    SftTree_SetTextCol(hwndTree, index, COL_STATUS, g_status[status].lpszName);
    wsprintf(szText, TEXT("%d%%"), lpTask->progress);
    SftTree_SetTextCol(hwndTree, index, COL_PROGRESS, szText);

    for (col = 0; col < COLUMNS; ++col) {
        SFTTREE_CELLINFOPARM info;
        memset(&info, 0, sizeof(info));
        info.index = index;
        info.iCol = col;
        SftTree_GetCellInfo(hwndTree, &info);
        info.Cell.hFont = fBold ? g_hBoldFont : NULL;
        if (col == COL_STATUS) {
            if (IsDlgButtonChecked(hwndDlg, IDC_STATUSCOLORS) == BST_CHECKED) {
                int size = Scale(hwndTree, 9);
                Sft_SetPictureColorSample(&info.Cell.CellPicture1, size, size, g_status[status].color, g_status[status].color);
            } else
                Sft_ClearPicture(&info.Cell.CellPicture1);
        } else if (col == COL_PROGRESS) {
            COLORREF color = SftTree_IsDarkModeActive(hwndTree) ? g_status[status].barDark : g_status[status].barLight;
            // high contrast uses system colors, which can leave the text on the bar hard to read
            BOOL fShow = IsDlgButtonChecked(hwndDlg, IDC_PROGRESS) == BST_CHECKED;
            info.Cell.progressVal = lpTask->progress;
            info.Cell.progressMax = fShow ? 100 : 0;
            info.Cell.colorProgress = info.Cell.colorProgressEnd = color;
        }
        SftTree_SetCellInfo(hwndTree, &info);
    }

    if (IsDlgButtonChecked(hwndDlg, IDC_CHECKBOXES) == BST_CHECKED) {
        int size = Scale(hwndTree, 14);
        Sft_InitPicture(&picture);
        if (fParent && lpTask->progress > 0 && lpTask->progress < 100)
            Sft_SetPictureCheckBox3(&picture, -1, size, size, TRUE);
        else
            Sft_SetPictureCheckBox(&picture, lpTask->progress >= 100, size, size, TRUE);
        SftTree_SetItemLabelPicture(hwndTree, index, &picture);
    }
}

// Calculates the parent items from their tasks, from the last item to the first, so children come before their parents.
static void UpdateItems(HWND hwndDlg)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    int index, tasks = 0, done = 0, total = 0;
    TCHAR szText[80];

    SendMessage(hwndTree, WM_SETREDRAW, FALSE, 0);
    for (index = SftTree_GetCount(hwndTree) - 1; index >= 0; --index) {
        int child = SftTree_GetDependent(hwndTree, index, SFTTREE_DEPENDENT_FIRST);
        LPTASK lpTask = GetTask(hwndTree, index);
        if (child >= 0) {
            int count = 0, progress = 0, due = INT_MIN;
            for ( ; child >= 0; child = SftTree_GetSibling(hwndTree, child, SFTTREE_SIBLING_NEXT)) {
                LPTASK lpChild = GetTask(hwndTree, child);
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
        ShowTask(hwndDlg, index);
    }
    wsprintf(szText, TEXT("%d tasks"), tasks);
    SftTree_SetFooterCol(hwndTree, COL_TASK, szText);
    wsprintf(szText, TEXT("%d done"), done);
    SftTree_SetFooterCol(hwndTree, COL_STATUS, szText);
    wsprintf(szText, TEXT("%d%%"), total / tasks);
    SftTree_SetFooterCol(hwndTree, COL_PROGRESS, szText);
    SendMessage(hwndTree, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwndTree, NULL, TRUE);
}

// A check box marks a task, or all tasks of a parent item, as done or not started.
static void ToggleDone(HWND hwndDlg, int index)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    int last, i;
    int progress;

    if (index < 0)
        return;
    progress = GetTask(hwndTree, index)->progress >= 100 ? 0 : 100;
    last = index + SftTree_GetDependentCount(hwndTree, index, TRUE);
    for (i = index; i <= last; ++i)
        GetTask(hwndTree, i)->progress = progress;
    UpdateItems(hwndDlg);
}

static void ShowSelection(HWND hwndDlg)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    TCHAR szText[300];
    int index = SftTree_GetCurSel(hwndTree);

    if (index >= 0) {
        LPTASK lpTask = GetTask(hwndTree, index);
        TCHAR szDue[80];
        FormatDue(lpTask->due, szDue, 80);
        wsprintf(szText, TEXT("Selected: %s, %s, due %s, %s, %d%%"), lpTask->lpszTask, lpTask->lpszOwner, szDue,
            g_status[TaskStatus(lpTask)].lpszName, lpTask->progress);
    } else
        lstrcpy(szText, TEXT("Selected: (none)"));
    SetDlgItemText(hwndDlg, IDC_SELECTION, szText);
}

/**********************************************************************/
/*                            Sort Order                              */
/**********************************************************************/

static int g_sortCol, g_sortStyle;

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
    return g_sortStyle == SFTTREE_SORT_DESC ? -diff : diff;
}

// SortColDependentsEx sorts one level, so it is called for every parent item.
static void SortTasks(HWND hwndTree, int parent)
{
    int child;

    SftTree_SortColDependentsEx(hwndTree, parent, g_sortCol, CompareTasks);
    child = parent < 0 ? 0 : SftTree_GetDependent(hwndTree, parent, SFTTREE_DEPENDENT_FIRST);
    for ( ; child >= 0; child = SftTree_GetSibling(hwndTree, child, SFTTREE_SIBLING_NEXT))
        if (SftTree_GetDependentCount(hwndTree, child, FALSE) > 0)
            SortTasks(hwndTree, child);
}

static void OnHeaderClicked(HWND hwndTree)
{
    SFTTREE_DWORD_PTR selected;
    int index = SftTree_GetCurSel(hwndTree);

    SftTree_SetHeaderButton(hwndTree, -1);  // the button isn't pressed any more
    if (!SftTree_GetSortColumn1(hwndTree, &g_sortCol, &g_sortStyle) || g_sortStyle == SFTTREE_SORT_NONE)
        return;

    // sorting drops the selection, so the same task is selected again afterwards
    selected = index >= 0 ? SftTree_GetItemData(hwndTree, index) : 0;
    SendMessage(hwndTree, WM_SETREDRAW, FALSE, 0);
    SortTasks(hwndTree, -1);
    for (index = 0; selected && index < SftTree_GetCount(hwndTree); ++index)
        if (SftTree_GetItemData(hwndTree, index) == selected) {
            SftTree_SetCurSel(hwndTree, index);
            SftTree_MakeRowVisible(hwndTree, index);
            break;
        }
    SendMessage(hwndTree, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwndTree, NULL, TRUE);
}

/**********************************************************************/
/*                             Options                                */
/**********************************************************************/

static LPCTSTR g_modes[] = { TEXT("Off"), TEXT("On"), TEXT("Auto") };
static LPCTSTR g_treeLines[] = { TEXT("Automatic"), TEXT("None"), TEXT("Solid"), TEXT("Dotted"), TEXT("Dotted, all levels") };
static const int g_treeLineStyles[] = {
    SFTTREE_TREELINE_AUTOMATIC0, SFTTREE_TREELINE_NONE, SFTTREE_TREELINE_SOLID, SFTTREE_TREELINE_DOT, SFTTREE_TREELINE_DOT0,
};
static LPCTSTR g_buttons[] = { TEXT("Windows Explorer"), TEXT("Windows theme"), TEXT("Simple"), TEXT("Standard"), TEXT("Large"), TEXT("None") };
static LPCTSTR g_grids[] = { TEXT("None"), TEXT("Horizontal"), TEXT("Vertical"), TEXT("Both"), TEXT("Horizontal, dotted"), TEXT("Both, dotted") };
static const int g_gridStyles[] = { -1, SFTTREE_GRID_HORZ, SFTTREE_GRID_VERT, SFTTREE_GRID_BOTH, SFTTREE_GRID_HORZ_DOT, SFTTREE_GRID_BOTH_DOT };
static LPCTSTR g_selections[] = {
    TEXT("All cells, outlined"), TEXT("First cell, outlined"), TEXT("Entire item"), TEXT("All cells"), TEXT("First cell"),
};
static const int g_selectionStyles[] = {
    SFTTREE_SELECTION_CELLS | SFTTREE_SELECTION_OUTLINE, SFTTREE_SELECTION_CELL1 | SFTTREE_SELECTION_OUTLINE,
    SFTTREE_SELECTION_ALL, SFTTREE_SELECTION_CELLS, SFTTREE_SELECTION_CELL1,
};
static LPCTSTR g_noFocus[] = { TEXT("Selection"), TEXT("Frame"), TEXT("Nothing") };
static LPCTSTR g_highlights[] = { TEXT("None"), TEXT("First column"), TEXT("All columns") };
static LPCTSTR g_rowHeaders[] = { TEXT("None"), TEXT("Numbers"), TEXT("Numbers, buttons") };
static const int g_rowHeaderStyles[] = { SFTTREE_ROWSTYLE_NONE, SFTTREE_ROWSTYLE_TITLECOUNT1, SFTTREE_ROWSTYLE_BUTTONCOUNT1 };

static void FillCombo(HWND hwndDlg, int id, LPCTSTR* lpszItems, int count, int sel)
{
    HWND hwndCombo = GetDlgItem(hwndDlg, id);
    int i;
    for (i = 0; i < count; ++i)
        ComboBox_AddString(hwndCombo, lpszItems[i]);
    ComboBox_SetCurSel(hwndCombo, sel);
}

static BOOL IsChecked(HWND hwndDlg, int id)
{
    return IsDlgButtonChecked(hwndDlg, id) == BST_CHECKED;
}

static void SetItemPictures(HWND hwndTree, BOOL fShow)
{
    SFT_PICTURE pictures[3];
    int i;

    for (i = 0; i < 3; ++i) {
        Sft_InitPicture(&pictures[i]);
        Sft_SetPictureIcon(&pictures[i], g_hIcons[i]);
    }
    SftTree_SetPictures(hwndTree, fShow ? pictures : NULL);
}

// The size of check boxes and cell pictures is registered before they are used.
static void RegisterPictureSizes(HWND hwndDlg)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    SFTTREE_CELLINFOPARM info;
    SFT_PICTURE picture;
    int size = Scale(hwndTree, 14);

    Sft_InitPicture(&picture);
    Sft_SetPictureCheckBox(&picture, 0, size, size, TRUE);
    SftTree_SetItemLabelPicture(hwndTree, -1, IsChecked(hwndDlg, IDC_CHECKBOXES) ? &picture : NULL);

    memset(&info, 0, sizeof(info));
    info.index = -1;
    size = Scale(hwndTree, 9);
    Sft_SetPictureColorSample(&info.Cell.CellPicture1, size, size, 0, 0);
    SftTree_SetCellInfo(hwndTree, &info);
}

// Colors set by the application are used as given in dark mode too, so there is one for each mode.
static void SetAlternateColor(HWND hwndTree, BOOL fOn)
{
    SFTTREE_COLORS colors;
    SftTree_GetCtlColors(hwndTree, &colors);
    colors.colorOddBg = !fOn ? SFTTREE_NOCOLOR : SftTree_IsDarkModeActive(hwndTree) ? RGB(41, 41, 41) : RGB(244, 247, 250);
    SftTree_SetCtlColors(hwndTree, &colors);
}

static void SetColumnTooltips(HWND hwndTree, BOOL fOn)
{
    LPSFTTREE_COLUMN_EX lpCols;
    int count = SftTree_GetColumnsEx(hwndTree, &lpCols);
    int col;

    for (col = 0; col < count; ++col) {
        if (fOn)
            lpCols[col].style |= SFTTREE_TOOLTIP;
        else
            lpCols[col].style &= ~SFTTREE_TOOLTIP;
    }
    SftTree_SetColumnsEx(hwndTree, count, lpCols);
    SftTree_SetScrollTips(hwndTree, fOn);
}

static void FitColumns(HWND hwndTree)
{
    SftTree_MakeColumnOptimal(hwndTree, -1);
    SftTree_MakeRowHeaderOptimal(hwndTree);
    SftTree_RecalcHorizontalExtent(hwndTree);
}

static void ApplyOption(HWND hwndDlg, int id)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    int sel = max(0, ComboBox_GetCurSel(GetDlgItem(hwndDlg, id)));
    BOOL fChecked = IsChecked(hwndDlg, id);

    switch (id) {
    case IDC_DARKMODE:
        SftTree_SetDarkMode(hwndTree, sel);
        SetAlternateColor(hwndTree, IsChecked(hwndDlg, IDC_ALTERNATE));
        UpdateItems(hwndDlg);
        break;
    case IDC_HIGHCONTRAST:
        SftTree_SetHighContrastMode(hwndTree, sel);
        UpdateItems(hwndDlg);
        break;
    case IDC_TREELINES:
        SftTree_SetTreeLineStyle(hwndTree, g_treeLineStyles[sel]);
        break;
    case IDC_BUTTONS: {
        HBITMAP buttons[] = { SFTTREE_BUTTON_AUTOMATIC3, SFTTREE_BUTTON_AUTOMATIC2, SFTTREE_BUTTON_SIMPLE, SFTTREE_BUTTON_STANDARD, SFTTREE_BUTTON_LARGE };
        BOOL fShow = sel < (int) (sizeof(buttons) / sizeof(buttons[0]));
        if (fShow)
            SftTree_SetButtons(hwndTree, buttons[sel]);
        SftTree_SetShowButtons(hwndTree, fShow);
        SftTree_SetShowButton0(hwndTree, fShow);
        break;
     }
    case IDC_GRID:
        SftTree_SetShowGrid(hwndTree, g_gridStyles[sel] >= 0);
        if (g_gridStyles[sel] >= 0)
            SftTree_SetGridStyle(hwndTree, g_gridStyles[sel]);
        break;
    case IDC_SELSTYLE:
        SftTree_SetSelectionStyle(hwndTree, g_selectionStyles[sel]);
        break;
    case IDC_NOFOCUS:
        SftTree_SetNoFocusStyle(hwndTree, sel);
        break;
    case IDC_HIGHLIGHT: {
        SFTTREE_CONTROL control;
        control.cbSize = sizeof(control);
        SftTree_GetControlInfo(hwndTree, &control);
        control.iFlybyStyle = sel;
        SftTree_SetControlInfo(hwndTree, &control);
        break;
     }
    case IDC_ROWHEADERS:
        SftTree_SetShowRowHeader(hwndTree, g_rowHeaderStyles[sel]);
        SftTree_MakeRowHeaderOptimal(hwndTree);
        break;
    case IDC_HEADERS:
        SftTree_SetShowHeader(hwndTree, fChecked);
        break;
    case IDC_FOOTERS:
        SftTree_SetShowFooter(hwndTree, fChecked);
        break;
    case IDC_PICTURES:
        SetItemPictures(hwndTree, fChecked);
        break;
    case IDC_CHECKBOXES:
        RegisterPictureSizes(hwndDlg);
        UpdateItems(hwndDlg);
        break;
    case IDC_STATUSCOLORS:
    case IDC_PROGRESS:
    case IDC_BOLDPARENTS:
        UpdateItems(hwndDlg);
        break;
    case IDC_ALTERNATE:
        SetAlternateColor(hwndTree, fChecked);
        break;
    case IDC_REORDER:
        SftTree_SetReorderColumns(hwndTree, fChecked);
        break;
    case IDC_SORT:
        SftTree_ResetSortIndicators(hwndTree);
        SftTree_EnableSortIndicators(hwndTree, fChecked, fChecked);
        break;
    case IDC_TOOLTIPS:
        SetColumnTooltips(hwndTree, fChecked);
        break;
    case IDC_THEMES:
        SftTree_SetUseThemes(hwndTree, fChecked);
        break;
    }
}

/**********************************************************************/
/*                          Initialization                            */
/**********************************************************************/

static void InitTree(HWND hwndDlg)
{
    static SFTTREE_COLUMN columns[COLUMNS] = {
        { 125, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Task") },
        { 82, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Owner") },
        { 78, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Due") },
        { 90, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Status") },
        { 70, ES_RIGHT, ES_RIGHT | SFTTREE_HEADER_UP, TEXT("Progress") },
    };
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    LPSFTTREE_COLUMN_EX lpCols;
    SFTTREE_CONTROL control;
    int i, count;

    // Pixel values, such as column widths, are for 96 DPI; the pictures are loaded in the size needed
    SftTree_SetPixelScaling(hwndTree, SFTTREE_PIXELSCALING_STRETCH);
    SftTree_SetAccessibleName(hwndTree, TEXT("Projects"));
    LoadResources(hwndTree);

    SftTree_SetColumns(hwndTree, COLUMNS, columns);
    count = SftTree_GetColumnsEx(hwndTree, &lpCols);
    for (i = 0; i < count; ++i)
        lpCols[i].minWidth = 30;
    lpCols[COL_PROGRESS].styleFooterTitle = ES_RIGHT | SFTTREE_HEADER_UP;
    lpCols[COL_STATUS].flag = SFTTREE_BMP_LEFT;
    SftTree_SetColumnsEx(hwndTree, count, lpCols);
    for (i = 0; i < COLUMNS; ++i)
        SftTree_SetHeaderCol(hwndTree, i, columns[i].lpszTitle);
    SftTree_SetOpenEnded(hwndTree, FALSE);
    SftTree_SetShowHeaderButtons(hwndTree, TRUE);
    SftTree_SetShowTruncated(hwndTree, TRUE);
    SftTree_SetSelectionArea(hwndTree, SFTTREE_SELECTIONAREA_ALL);
    SftTree_SetUpdateCaretExpandCollapse(hwndTree, FALSE);
    SftTree_SetCharSearchMode(hwndTree, SFTTREE_CHARSEARCH_ALLCHARSWRAP2, -1);

    // the expand buttons stay visible while the options have the focus
    control.cbSize = sizeof(control);
    SftTree_GetControlInfo(hwndTree, &control);
    control.iMouseOverTransitionEffect = SFTTREE_TRANSITION_NONE;
    SftTree_SetControlInfo(hwndTree, &control);

    for (i = 0; i < TASKS; ++i) {
        int index = SftTree_AddString(hwndTree, g_tasks[i].lpszTask);
        SftTree_SetItemLevel(hwndTree, index, g_tasks[i].level);
        SftTree_SetTextCol(hwndTree, index, COL_OWNER, g_tasks[i].lpszOwner);
        SftTree_SetItemData(hwndTree, index, (SFTTREE_DWORD_PTR) &g_tasks[i]);
    }
}

static void InitOptions(HWND hwndDlg)
{
    static const int checked[] = {
        IDC_HEADERS, IDC_FOOTERS, IDC_PICTURES, IDC_CHECKBOXES, IDC_STATUSCOLORS, IDC_PROGRESS, IDC_BOLDPARENTS, IDC_REORDER, IDC_SORT,
        IDC_TOOLTIPS, IDC_THEMES,
    };
    int id, i;

    FillCombo(hwndDlg, IDC_DARKMODE, g_modes, 3, SFTTREE_DARKMODE_AUTO);
    FillCombo(hwndDlg, IDC_HIGHCONTRAST, g_modes, 3, SFTTREE_HIGHCONTRAST_AUTO);
    FillCombo(hwndDlg, IDC_TREELINES, g_treeLines, 5, 0);
    FillCombo(hwndDlg, IDC_BUTTONS, g_buttons, 6, 0);
    FillCombo(hwndDlg, IDC_GRID, g_grids, 6, 1);
    FillCombo(hwndDlg, IDC_SELSTYLE, g_selections, 5, 0);
    FillCombo(hwndDlg, IDC_NOFOCUS, g_noFocus, 3, SFTTREE_NOFOCUS_KEEPSEL);
    FillCombo(hwndDlg, IDC_HIGHLIGHT, g_highlights, 3, SFTTREE_FLYBY_ALLCOLUMNS);
    FillCombo(hwndDlg, IDC_ROWHEADERS, g_rowHeaders, 3, 0);
    for (i = 0; i < (int) (sizeof(checked) / sizeof(checked[0])); ++i)
        CheckDlgButton(hwndDlg, checked[i], BST_CHECKED);

    for (id = IDC_DARKMODE; id <= IDC_ROWHEADERS; ++id)
        ApplyOption(hwndDlg, id);
    for (id = IDC_HEADERS; id <= IDC_THEMES; ++id)
        ApplyOption(hwndDlg, id);

    SetDlgItemText(hwndDlg, IDC_HELPTEXT,
        TEXT("Click a column header to sort by it, and drag headers to move or resize columns. A click on a check box or the ")
        TEXT("Space key marks a task, or all tasks of a parent item, as done. Double-click the edge of a header to fit its column."));
}

/**********************************************************************/
/*                              Layout                                */
/**********************************************************************/

// How far the edges of the controls move when the dialog grows, in percent of its additional width and height
static const struct { int id, left, top, right, bottom; } g_anchors[] = {
    { IDC_TREE, 0, 0, 100, 100 },
    { IDC_SELECTION, 0, 100, 100, 100 },
    { IDC_HELPTEXT, 0, 100, 100, 100 },
    { IDCANCEL, 100, 100, 100, 100 },
    { 0, 100, 0, 100, 0 },              // all others
};

static struct {
    int dpi;
    SIZE window, client;                // the dialog's initial size, which is also its smallest
    int count;
    struct { HWND hwnd; RECT rect; } controls[50];
} g_layout;

static int LayoutScale(HWND hwndDlg, int pixels)
{
    return MulDiv(pixels, SftTree_GetDPI(GetDlgItem(hwndDlg, IDC_TREE)), g_layout.dpi);
}

static void InitLayout(HWND hwndDlg)
{
    HWND hwndChild;
    RECT rect;

    g_layout.dpi = SftTree_GetDPI(GetDlgItem(hwndDlg, IDC_TREE));
    GetWindowRect(hwndDlg, &rect);
    g_layout.window.cx = rect.right - rect.left;
    g_layout.window.cy = rect.bottom - rect.top;
    GetClientRect(hwndDlg, &rect);
    g_layout.client.cx = rect.right;
    g_layout.client.cy = rect.bottom;
    for (hwndChild = GetWindow(hwndDlg, GW_CHILD); hwndChild && g_layout.count < 50; hwndChild = GetWindow(hwndChild, GW_HWNDNEXT)) {
        GetWindowRect(hwndChild, &rect);
        MapWindowPoints(HWND_DESKTOP, hwndDlg, (LPPOINT) &rect, 2);
        g_layout.controls[g_layout.count].hwnd = hwndChild;
        g_layout.controls[g_layout.count].rect = rect;
        ++g_layout.count;
    }
}

static void Layout(HWND hwndDlg)
{
    RECT client;
    int dx, dy, i, a;

    GetClientRect(hwndDlg, &client);
    if (g_layout.count == 0 || IsIconic(hwndDlg))
        return;
    dx = max(0, client.right - LayoutScale(hwndDlg, g_layout.client.cx));
    dy = max(0, client.bottom - LayoutScale(hwndDlg, g_layout.client.cy));

    for (i = 0; i < g_layout.count; ++i) {
        RECT rect = g_layout.controls[i].rect;
        for (a = 0; g_anchors[a].id && g_anchors[a].id != GetDlgCtrlID(g_layout.controls[i].hwnd); ++a)
            ;
        rect.left = LayoutScale(hwndDlg, rect.left) + dx * g_anchors[a].left / 100;
        rect.top = LayoutScale(hwndDlg, rect.top) + dy * g_anchors[a].top / 100;
        rect.right = LayoutScale(hwndDlg, rect.right) + dx * g_anchors[a].right / 100;
        rect.bottom = LayoutScale(hwndDlg, rect.bottom) + dy * g_anchors[a].bottom / 100;
        SetWindowPos(g_layout.controls[i].hwnd, NULL, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
            SWP_NOZORDER | SWP_NOACTIVATE);
    }
    RedrawWindow(hwndDlg, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

static void CenterWindow(HWND hwnd)
{
    MONITORINFO mi = { sizeof(mi) };
    RECT rc;

    GetWindowRect(hwnd, &rc);
    GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    SetWindowPos(hwnd, NULL, (mi.rcWork.left + mi.rcWork.right - (rc.right - rc.left)) / 2,
        (mi.rcWork.top + mi.rcWork.bottom - (rc.bottom - rc.top)) / 2, 0, 0, SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER);
}

/**********************************************************************/
/*                           Tree Events                              */
/**********************************************************************/

static void OnTreeNotify(HWND hwndDlg, HWND hwndTree, int code)
{
    switch (code) {
    case SFTTREEN_SELCHANGE:
    case SFTTREEN_CARETCHANGE:
        ShowSelection(hwndDlg);
        break;

    // The application decides what a click on an expand/collapse button does
    case SFTTREEN_LBUTTONDOWN_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_TEXT: {
        int index = SftTree_GetExpandCollapseIndex(hwndTree);
        if (SftTree_GetItemExpand(hwndTree, index))
            SftTree_Collapse(hwndTree, index, TRUE);
        else
            SftTree_Expand(hwndTree, index, TRUE, GetKeyState(VK_CONTROL) < 0);
        break;
     }
    case SFTTREEN_EXPANDALL:
        SftTree_Expand(hwndTree, SftTree_GetExpandCollapseIndex(hwndTree), TRUE, TRUE);
        break;

    case SFTTREEN_LBUTTONDOWN_LABEL:
    case SFTTREEN_LBUTTONDBLCLK_LABEL:
        ToggleDone(hwndDlg, SftTree_GetCaretIndex(hwndTree));
        ShowSelection(hwndDlg);
        break;

    case SFTTREEN_LBUTTONDOWN_COLUMN_HEADER:
    case SFTTREEN_LBUTTONDBLCLK_COLUMN_HEADER:
        OnHeaderClicked(hwndTree);
        break;
    case SFTTREEN_LBUTTONDOWN_COLUMN_FOOTER:
    case SFTTREEN_LBUTTONDBLCLK_COLUMN_FOOTER:
        SftTree_SetFooterButton(hwndTree, -1);
        break;
    case SFTTREEN_LBUTTONDBLCLK_COLUMNRES: {
        int col = SftTree_GetResizeColumn(hwndTree);
        if (col >= 0) {
            SftTree_MakeColumnOptimal(hwndTree, col);
            SftTree_RecalcHorizontalExtent(hwndTree);
        }
        break;
     }

    case SFTTREEN_DARKMODE_CHANGED:
    case SFTTREEN_HIGHCONTRAST_CHANGED:
        SetAlternateColor(hwndTree, IsChecked(hwndDlg, IDC_ALTERNATE));
        UpdateItems(hwndDlg);
        break;
    case SFTTREEN_DPI_CHANGED: {
        HICON hIcons[3] = { g_hIcons[0], g_hIcons[1], g_hIcons[2] };
        HFONT hBoldFont = g_hBoldFont;
        LoadResources(hwndTree);
        SetItemPictures(hwndTree, IsChecked(hwndDlg, IDC_PICTURES));
        RegisterPictureSizes(hwndDlg);
        UpdateItems(hwndDlg);
        FreeResources(hIcons, hBoldFont);
        break;
     }
    }
}

/**********************************************************************/
/*                           Dialog Proc                              */
/**********************************************************************/

INT_PTR CALLBACK MainDialogProc(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG:
        SendMessage(hwndDlg, WM_SETICON, ICON_BIG, (LPARAM) LoadIcon(g_hInst, MAKEINTRESOURCE(IDI_APP)));
        InitTree(hwndDlg);
        InitOptions(hwndDlg);
        SftTree_SetCurSel(GetDlgItem(hwndDlg, IDC_TREE), 0);
        ShowSelection(hwndDlg);
        SftDarkMode_ApplyToDialog(hwndDlg);
        InitLayout(hwndDlg);
        CenterWindow(hwndDlg);
        return TRUE;

    case WM_DESTROY:
        FreeResources(g_hIcons, g_hBoldFont);
        break;

    case WM_SIZE:
    case WM_APP_LAYOUT:
        Layout(hwndDlg);
        return TRUE;
    case WM_DPICHANGED:
        PostMessage(hwndDlg, WM_APP_LAYOUT, 0, 0);  // after Windows has moved the controls
        break;

    case WM_GETMINMAXINFO: {
        LPMINMAXINFO lpInfo = (LPMINMAXINFO) lParam;
        if (g_layout.count > 0) {
            lpInfo->ptMinTrackSize.x = LayoutScale(hwndDlg, g_layout.window.cx);
            lpInfo->ptMinTrackSize.y = LayoutScale(hwndDlg, g_layout.window.cy);
        }
        return TRUE;
     }

    case WM_VKEYTOITEM:
        if (LOWORD(wParam) == VK_SPACE && IsChecked(hwndDlg, IDC_CHECKBOXES)) {
            ToggleDone(hwndDlg, SftTree_GetCaretIndex((HWND) lParam));
            ShowSelection(hwndDlg);
            return -2;                  // handled
        }
        return -1;                      // default action

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
        switch (id) {
        case IDC_TREE:
            OnTreeNotify(hwndDlg, hwndTree, code);
            return TRUE;
        case IDC_EXPANDALL:
            SftTree_Expand(hwndTree, -1, TRUE, TRUE);
            return TRUE;
        case IDC_COLLAPSEALL:
            SftTree_Collapse(hwndTree, -1, TRUE);
            return TRUE;
        case IDC_FITCOLUMNS:
            FitColumns(hwndTree);
            return TRUE;
        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return TRUE;
        }
        if ((code == CBN_SELCHANGE && id >= IDC_DARKMODE && id <= IDC_ROWHEADERS) ||
                (code == BN_CLICKED && id >= IDC_HEADERS && id <= IDC_THEMES)) {
            ApplyOption(hwndDlg, id);
            return TRUE;
        }
        break;
     }
    }

    {
        INT_PTR dmResult;
        if (SftDarkMode_HandleDialogMessage(hwndDlg, msg, wParam, lParam, &dmResult))
            return dmResult;
    }

    return FALSE;
}

/**********************************************************************/
/*                              WinMain                               */
/**********************************************************************/

int PASCAL WinMain(HINSTANCE hinst, HINSTANCE hinstPrev, LPSTR lpszCmdLine, int cmdShow)
{
    g_hInst = hinst;

    SftDarkMode_Init();                 /* Dark mode support */
    SftTree_RegisterApp(hinst);         /* Register with SftTree/DLL */

    DialogBox(g_hInst, MAKEINTRESOURCE(IDD_MAIN), NULL, MainDialogProc);

    SftTree_UnregisterApp(hinst);       /* Unregister from SftTree/DLL */

    return 0;
}
