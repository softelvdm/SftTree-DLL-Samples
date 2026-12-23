/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/
/* SftTree/DLL 8.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0-reference.txt - see AGENTS.md. */

#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <stdlib.h>

#include "SftTree.h"                    /* SftTree/DLL Header File */

#define SFTDARKMODE_IMPLEMENTATION
#include "SftDarkMode.h"                /* Dark mode support */

#include "resource.h"                   // application resources

#pragma comment(lib, "shlwapi.lib")

#define WM_APP_LAYOUT   (WM_APP + 1)

HINSTANCE g_hInst;                      // App Instance Handle

/**********************************************************************/
/*                            Log Records                             */
/**********************************************************************/

// The records are made up when they are needed, always the same for the same number. An application would read them from a file or a database.

#define FIRSTRECORDS    1000000         // records when the application starts
#define RECORDTIME      250             // milliseconds from one record to the next

enum { LEVEL_DEBUG, LEVEL_INFO, LEVEL_WARNING, LEVEL_ERROR, LEVELS };
static const LPCTSTR g_levels[LEVELS] = { TEXT("Debug"), TEXT("Info"), TEXT("Warning"), TEXT("Error") };

enum { SOURCE_CACHE, SOURCE_DATABASE, SOURCE_MAIL, SOURCE_PAYMENTS, SOURCE_SCHEDULER, SOURCE_WEB, SOURCES };
static const LPCTSTR g_sources[SOURCES] = { TEXT("Cache"), TEXT("Database"), TEXT("Mail"), TEXT("Payments"), TEXT("Scheduler"), TEXT("Web") };

static const struct {
    int level, source;
    LPCTSTR lpszText;
} g_messages[] = {
    { LEVEL_DEBUG, SOURCE_CACHE, TEXT("Session %d was found") },
    { LEVEL_DEBUG, SOURCE_CACHE, TEXT("Product %d was added") },
    { LEVEL_DEBUG, SOURCE_DATABASE, TEXT("Query returned %d rows") },
    { LEVEL_DEBUG, SOURCE_SCHEDULER, TEXT("Job %d isn't due yet") },
    { LEVEL_INFO, SOURCE_WEB, TEXT("GET /products/%d") },
    { LEVEL_INFO, SOURCE_WEB, TEXT("GET /orders/%d") },
    { LEVEL_INFO, SOURCE_WEB, TEXT("POST /cart/%d") },
    { LEVEL_INFO, SOURCE_MAIL, TEXT("Message %d was sent") },
    { LEVEL_INFO, SOURCE_PAYMENTS, TEXT("Payment %d was approved") },
    { LEVEL_INFO, SOURCE_SCHEDULER, TEXT("Job %d is finished") },
    { LEVEL_WARNING, SOURCE_WEB, TEXT("GET /products/%d was answered with 404, the product doesn't exist") },
    { LEVEL_WARNING, SOURCE_DATABASE, TEXT("Query %d took longer than expected") },
    { LEVEL_WARNING, SOURCE_MAIL, TEXT("Message %d couldn't be delivered and will be sent again") },
    { LEVEL_WARNING, SOURCE_CACHE, TEXT("Product %d was removed because memory is low") },
    { LEVEL_ERROR, SOURCE_DATABASE, TEXT("Transaction %d was rolled back because of a deadlock") },
    { LEVEL_ERROR, SOURCE_WEB, TEXT("POST /cart/%d was answered with 500, the server failed") },
    { LEVEL_ERROR, SOURCE_PAYMENTS, TEXT("Payment %d failed, the bank doesn't answer") },
};
#define MESSAGES        ((int) (sizeof(g_messages) / sizeof(g_messages[0])))
#define FIRST_WARNING   10              // index in g_messages
#define FIRST_ERROR     14

typedef struct tagRecord {
    int message;                        // index in g_messages
    int number;                         // number shown in the message
    int duration;                       // milliseconds
} RECORD, * LPRECORD;

static ULONGLONG g_startTime;           // time of the first record, in milliseconds
static int g_records;

static void GetRecord(int record, LPRECORD lpRecord)
{
    UINT hash = ((UINT) record + 1) * 2654435761u;
    int percent;

    hash = (hash ^ (hash >> 15)) * 2246822519u;
    hash ^= hash >> 13;
    percent = hash % 1000;
    hash /= 1000;
    if (percent < 6)
        lpRecord->message = FIRST_ERROR + hash % (MESSAGES - FIRST_ERROR);
    else if (percent < 60)
        lpRecord->message = FIRST_WARNING + hash % (FIRST_ERROR - FIRST_WARNING);
    else
        lpRecord->message = hash % FIRST_WARNING;
    lpRecord->number = 1000 + hash % 8999;
    lpRecord->duration = percent < 60 ? 900 + hash % 4000 : 2 + hash % 180;
}

static ULONGLONG LocalTimeInMilliseconds(void)
{
    SYSTEMTIME st;
    FILETIME ft;
    ULARGE_INTEGER t;
    GetLocalTime(&st);
    SystemTimeToFileTime(&st, &ft);
    t.LowPart = ft.dwLowDateTime;
    t.HighPart = ft.dwHighDateTime;
    return t.QuadPart / 10000;
}

static void FormatTime(int record, LPTSTR lpszText)
{
    SYSTEMTIME st;
    FILETIME ft;
    ULARGE_INTEGER t;
    t.QuadPart = (g_startTime + (ULONGLONG) record * RECORDTIME) * 10000;
    ft.dwLowDateTime = t.LowPart;
    ft.dwHighDateTime = t.HighPart;
    FileTimeToSystemTime(&ft, &st);
    wsprintf(lpszText, TEXT("%04d-%02d-%02d %02d:%02d:%02d.%03d"), st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
}

static void FormatNumber(int number, LPTSTR lpszText, int cchMax)
{
    TCHAR szNumber[20], szDecimal[8], szThousand[8];
    NUMBERFMT format = { 0, 0, 3, szDecimal, szThousand, 1 };

    GetLocaleInfo(LOCALE_USER_DEFAULT, LOCALE_SDECIMAL, szDecimal, 8);
    GetLocaleInfo(LOCALE_USER_DEFAULT, LOCALE_STHOUSAND, szThousand, 8);
    wsprintf(szNumber, TEXT("%d"), number);
    if (!GetNumberFormat(LOCALE_USER_DEFAULT, 0, szNumber, &format, lpszText, cchMax))
        lstrcpyn(lpszText, szNumber, cchMax);
}

/**********************************************************************/
/*                              Filter                                */
/**********************************************************************/

#define ALL_LEVELS      ((1 << LEVELS) - 1)
#define ALL_SOURCES     ((1 << SOURCES) - 1)

static int g_levelFilter = ALL_LEVELS, g_sourceFilter = ALL_SOURCES;    // one bit for each level and source
static int* g_lpShown;                  // record numbers of the items while a filter is active, otherwise NULL
static int g_shown, g_shownMax;         // items, and how many fit in g_lpShown
static int g_filtered;                  // records the filter has seen

static int RecordOfItem(int index)
{
    return g_lpShown ? g_lpShown[index] : index;
}

// Returns the item of a record or, if the filter hides it, of the first one shown after it.
static int ItemOfRecord(int record)
{
    int low = 0, high = g_shown;

    if (!g_lpShown)
        return min(record, g_shown - 1);
    while (low < high) {
        int middle = (low + high) / 2;
        if (g_lpShown[middle] < record)
            low = middle + 1;
        else
            high = middle;
    }
    return min(low, g_shown - 1);
}

// Filters the records that were added since the last call.
static void FilterRecords(void)
{
    if (!g_lpShown) {
        g_shown = g_records;
        return;
    }
    for ( ; g_filtered < g_records; ++g_filtered) {
        RECORD record;
        GetRecord(g_filtered, &record);
        if (!(g_levelFilter & (1 << g_messages[record.message].level)) || !(g_sourceFilter & (1 << g_messages[record.message].source)))
            continue;
        if (g_shown >= g_shownMax) {
            int* lpShown = (int*) realloc(g_lpShown, (g_shownMax + 100000) * sizeof(int));
            if (!lpShown)
                return;
            g_lpShown = lpShown;
            g_shownMax += 100000;
        }
        g_lpShown[g_shown++] = g_filtered;
    }
}

/**********************************************************************/
/*                       Virtual Data Source                          */
/**********************************************************************/

enum { COL_RECORD, COL_TIME, COL_LEVEL, COL_SOURCE, COL_DURATION, COL_MESSAGE, COLUMNS };

static HICON g_hIcons[LEVELS];

// The tree control calls this for every item it needs. What it gets has to stay valid until it calls ReleaseItem.
static void CALLBACK GetItem(HWND hwndTree, SFTTREE_DWORD_PTR userData, int totCols, LONG index, LPSFTTREE_ITEM* lplpItem)
{
    static SFTTREE_ITEM item;
    static SFTTREE_CELL cells[COLUMNS];
    static TCHAR szText[COLUMNS][200];
    static LPTSTR lpszText[COLUMNS] = { szText[0], szText[1], szText[2], szText[3], szText[4], szText[5] };
    int number = RecordOfItem(index), level, col;
    RECORD record;

    GetRecord(number, &record);
    level = g_messages[record.message].level;

    FormatNumber(number + 1, szText[COL_RECORD], 200);
    FormatTime(number, szText[COL_TIME]);
    lstrcpy(szText[COL_LEVEL], g_levels[level]);
    lstrcpy(szText[COL_SOURCE], g_sources[g_messages[record.message].source]);
    wsprintf(szText[COL_DURATION], TEXT("%d ms"), record.duration);
    wsprintf(szText[COL_MESSAGE], g_messages[record.message].lpszText, record.number);

    memset(&item, 0, sizeof(item));
    item.fShown = item.fEnabled = TRUE;
    item.alpszString = lpszText;
    item.aCells = cells;
    memset(cells, 0, sizeof(cells));
    for (col = 0; col < COLUMNS; ++col) {
        cells[col].colorBg = cells[col].colorFg = cells[col].colorBgSel = cells[col].colorFgSel = SFTTREE_NOCOLOR;
        cells[col].colorBgEnd = cells[col].colorBgSelEnd = SFTTREE_NOCOLOR;
        if (level == LEVEL_ERROR && !SftTreeSplit_IsHighContrastActive(hwndTree))
            cells[col].colorBg = SftDarkMode_IsActive() ? RGB(78, 34, 34) : RGB(255, 230, 230);
    }
    if (g_hIcons[level])
        Sft_SetPictureIcon(&cells[COL_LEVEL].CellPicture1, g_hIcons[level]);
    *lplpItem = &item;
}

static void CALLBACK ReleaseItem(HWND hwndTree, SFTTREE_DWORD_PTR userData, int totCols, LONG index, LPSFTTREE_ITEM lpItem)
{
    // the items of GetItem are static, so there is nothing to release
}

// While the scroll bar is dragged, a tooltip shows the time of the first record displayed.
static void CALLBACK ToolTip(HWND hwndTree, LPTSTR lpszText, int type, int index, int col, SFTTREE_DWORD_PTR userData, BOOL* lpfInPlace)
{
    if (type == SFTTREE_TOOLTIP_VSCROLL)
        FormatTime(RecordOfItem(index), lpszText);
}

/**********************************************************************/
/*                              Display                               */
/**********************************************************************/

static void ShowDetails(HWND hwndDlg)
{
    int index = SftTreeSplit_GetCurSel(GetDlgItem(hwndDlg, IDC_TREE));
    TCHAR szText[600], szNumber[40], szTime[40], szMessage[200];
    RECORD record;

    szText[0] = 0;
    if (index >= 0 && index < g_shown) {
        int number = RecordOfItem(index);
        GetRecord(number, &record);
        FormatNumber(number + 1, szNumber, 40);
        FormatTime(number, szTime);
        wsprintf(szMessage, g_messages[record.message].lpszText, record.number);
        wsprintf(szText, TEXT("%s\r\n\r\nRecord %s, %s\r\n%s from %s, %d ms"), szMessage, szNumber, szTime,
            g_levels[g_messages[record.message].level], g_sources[g_messages[record.message].source], record.duration);
    }
    SetDlgItemText(hwndDlg, IDC_DETAILS, szText);
}

static void ShowStatus(HWND hwndDlg)
{
    TCHAR szText[100], szRecords[40], szShown[40];

    FormatNumber(g_records, szRecords, 40);
    FormatNumber(g_shown, szShown, 40);
    if (g_lpShown)
        wsprintf(szText, TEXT("%s of %s records"), szShown, szRecords);
    else
        wsprintf(szText, TEXT("%s records"), szRecords);
    SetDlgItemText(hwndDlg, IDC_STATUS, szText);
}

static void SelectItem(HWND hwndDlg, int index)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    if (index >= 0) {
        SftTreeSplit_SetCurSel(hwndTree, index);
        SftTreeSplit_SetCaretIndex(hwndTree, index);
        SftTreeSplit_MakeRowVisible(hwndTree, index);
    }
    ShowDetails(hwndDlg);
}

// Tells the tree control how many items there are now. It forgets the selection, so the application selects an item again.
static void UpdateCount(HWND hwndDlg, int record)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);

    SendMessage(hwndTree, WM_SETREDRAW, FALSE, 0);
    SftTreeSplit_VirtualCount(hwndTree, g_shown, g_shown, 0);
    SelectItem(hwndDlg, ItemOfRecord(record));
    SendMessage(hwndTree, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwndTree, NULL, TRUE);
    ShowStatus(hwndDlg);
}

// Scrolls back when a larger window has room for more records than there are below the first one displayed.
static void FillWindow(HWND hwndTree)
{
    int top = max(0, g_shown - SftTreeSplit_GetItemsShownComplete(hwndTree));
    if (SftTreeSplit_GetTopIndex(hwndTree) > top)
        SftTreeSplit_SetTopIndex(hwndTree, top);
}

static int CountBits(int bits)
{
    int count = 0;
    for ( ; bits; bits &= bits - 1)
        ++count;
    return count;
}

static void SetFilter(HWND hwndDlg, int levels, int sources)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    int index = SftTreeSplit_GetCurSel(hwndTree);
    int record = index >= 0 && index < g_shown ? RecordOfItem(index) : 0;
    TCHAR szText[80];

    g_levelFilter = levels ? levels : ALL_LEVELS;
    g_sourceFilter = sources ? sources : ALL_SOURCES;

    free(g_lpShown);
    g_lpShown = NULL;
    g_shown = g_shownMax = g_filtered = 0;
    if (g_levelFilter != ALL_LEVELS || g_sourceFilter != ALL_SOURCES) {
        g_shownMax = 100000;
        g_lpShown = (int*) malloc(g_shownMax * sizeof(int));
    }
    FilterRecords();

    lstrcpy(szText, TEXT("Level"));
    if (g_levelFilter != ALL_LEVELS)
        wsprintf(szText, TEXT("Level (%d of %d)"), CountBits(g_levelFilter), LEVELS);
    SftTreeSplit_SetHeaderCol(hwndTree, COL_LEVEL, szText);
    lstrcpy(szText, TEXT("Source"));
    if (g_sourceFilter != ALL_SOURCES)
        wsprintf(szText, TEXT("Source (%d of %d)"), CountBits(g_sourceFilter), SOURCES);
    SftTreeSplit_SetHeaderCol(hwndTree, COL_SOURCE, szText);
    UpdateCount(hwndDlg, record);
}

static void FindNext(HWND hwndDlg)
{
    TCHAR szFind[100], szText[200];
    int index = SftTreeSplit_GetCurSel(GetDlgItem(hwndDlg, IDC_TREE)), i;
    HCURSOR hCursor;

    if (!GetDlgItemText(hwndDlg, IDC_FIND, szFind, 100) || g_shown == 0) {
        SetFocus(GetDlgItem(hwndDlg, IDC_FIND));
        return;
    }
    CheckDlgButton(hwndDlg, IDC_FOLLOW, BST_UNCHECKED);
    hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
    for (i = 1; i <= g_shown; ++i) {    // continues with the first record after the last one
        RECORD record;
        int found = (index + i) % g_shown;
        GetRecord(RecordOfItem(found), &record);
        wsprintf(szText, g_messages[record.message].lpszText, record.number);
        if (StrStrI(szText, szFind)) {
            SelectItem(hwndDlg, found);
            break;
        }
    }
    SetCursor(hCursor);
    if (i > g_shown)
        SetDlgItemText(hwndDlg, IDC_DETAILS, TEXT("The text was not found in the records shown."));
}

// Adds the records of the time that has passed, and shows the last one.
static void OnTimer(HWND hwndDlg)
{
    int records = (int) ((LocalTimeInMilliseconds() - g_startTime) / RECORDTIME);

    if (IsDlgButtonChecked(hwndDlg, IDC_FOLLOW) != BST_CHECKED || records <= g_records)
        return;
    g_records = records;
    FilterRecords();
    UpdateCount(hwndDlg, g_records);
}

/**********************************************************************/
/*                               Menus                                */
/**********************************************************************/

static HMENU CreateFilterMenu(const LPCTSTR* lpszNames, int count, int filter, UINT idFirst)
{
    HMENU hMenu = CreatePopupMenu();
    int i;
    for (i = 0; i < count; ++i)
        AppendMenu(hMenu, MF_STRING | (filter & (1 << i) ? MF_CHECKED : MF_UNCHECKED), idFirst + i, lpszNames[i]);
    return hMenu;
}

// The filter buttons in the headers of the Level and Source columns open these menus.
static void ShowFilterMenu(HWND hwndDlg, HWND hwndTree, int col)
{
    HMENU hMenu;
    RECT rect;

    if (!SftTreeSplit_GetDisplayHeaderDropDownRect(hwndTree, col, &rect))
        return;
    MapWindowPoints(hwndTree, HWND_DESKTOP, (LPPOINT) &rect, 2);
    if (col == COL_LEVEL)
        hMenu = CreateFilterMenu(g_levels, LEVELS, g_levelFilter, ID_LEVELS);
    else
        hMenu = CreateFilterMenu(g_sources, SOURCES, g_sourceFilter, ID_SOURCES);
    TrackPopupMenu(hMenu, TPM_RIGHTALIGN, rect.right, rect.bottom, 0, hwndDlg, NULL);
    DestroyMenu(hMenu);
}

// The context menu has the filters too, so they can be used without a mouse.
static void ShowContextMenu(HWND hwndDlg, HWND hwndTree, LPARAM lParam)
{
    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    int index = SftTreeSplit_GetCurSel(hwndTree);
    HMENU hMenu = CreatePopupMenu();
    TCHAR szText[80];
    RECT rect;

    if (pt.x == -1 && pt.y == -1) {
        pt.x = pt.y = 0;
        if (index >= 0) {
            SftTreeSplit_MakeRowVisible(hwndTree, index);
            if (SftTreeSplit_GetDisplayCellRect(hwndTree, index, COL_TIME, TRUE, &rect, NULL)) {
                pt.x = rect.left;
                pt.y = rect.bottom;
            }
        }
        ClientToScreen(hwndTree, &pt);
    } else {
        POINT ptTree = pt;
        ScreenToClient(hwndTree, &ptTree);
        index = SftTreeSplit_CalcIndexFromPointEx(hwndTree, &ptTree);
        if (index >= 0 && index < g_shown) {
            CheckDlgButton(hwndDlg, IDC_FOLLOW, BST_UNCHECKED);
            SelectItem(hwndDlg, index);
        }
        index = SftTreeSplit_GetCurSel(hwndTree);
    }

    if (index >= 0 && index < g_shown) {
        RECORD record;
        GetRecord(RecordOfItem(index), &record);
        wsprintf(szText, TEXT("Only \"%s\" &Records"), g_levels[g_messages[record.message].level]);
        AppendMenu(hMenu, MF_STRING, ID_ONLYLEVEL, szText);
        wsprintf(szText, TEXT("Only Records &from \"%s\""), g_sources[g_messages[record.message].source]);
        AppendMenu(hMenu, MF_STRING, ID_ONLYSOURCE, szText);
        AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
    }
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR) CreateFilterMenu(g_levels, LEVELS, g_levelFilter, ID_LEVELS), TEXT("&Level"));
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR) CreateFilterMenu(g_sources, SOURCES, g_sourceFilter, ID_SOURCES), TEXT("&Source"));
    AppendMenu(hMenu, MF_STRING | (g_lpShown ? MF_ENABLED : MF_GRAYED), ID_SHOWALL, TEXT("Show &All Records"));
    TrackPopupMenu(hMenu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwndDlg, NULL);
    DestroyMenu(hMenu);                 // and its submenus
}

static BOOL OnMenuCommand(HWND hwndDlg, int id)
{
    int index = SftTreeSplit_GetCurSel(GetDlgItem(hwndDlg, IDC_TREE));
    RECORD record;

    if (index >= 0 && index < g_shown)
        GetRecord(RecordOfItem(index), &record);
    else
        index = -1;
    if (id == ID_ONLYLEVEL && index >= 0)
        SetFilter(hwndDlg, 1 << g_messages[record.message].level, g_sourceFilter);
    else if (id == ID_ONLYSOURCE && index >= 0)
        SetFilter(hwndDlg, g_levelFilter, 1 << g_messages[record.message].source);
    else if (id == ID_SHOWALL)
        SetFilter(hwndDlg, ALL_LEVELS, ALL_SOURCES);
    else if (id >= ID_LEVELS && id < ID_LEVELS + LEVELS)
        SetFilter(hwndDlg, g_levelFilter ^ (1 << (id - ID_LEVELS)), g_sourceFilter);
    else if (id >= ID_SOURCES && id < ID_SOURCES + SOURCES)
        SetFilter(hwndDlg, g_levelFilter, g_sourceFilter ^ (1 << (id - ID_SOURCES)));
    else
        return FALSE;
    return TRUE;
}

/**********************************************************************/
/*                          Initialization                            */
/**********************************************************************/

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

static void FreeIcons(void)
{
    int i;
    for (i = 0; i < LEVELS; ++i)
        if (g_hIcons[i])
            DestroyIcon(g_hIcons[i]);
}

// Loads the icons for the DPI of the monitor that shows the tree control. Debug records have none.
static void LoadIcons(HWND hwndTree)
{
    int size = MulDiv(16, SftTreeSplit_GetDPI(hwndTree), 96);
    SFTTREE_CELLINFOPARM info;

    FreeIcons();
    g_hIcons[LEVEL_INFO] = LoadStockIcon(SIID_INFO, size);
    g_hIcons[LEVEL_WARNING] = LoadStockIcon(SIID_WARNING, size);
    g_hIcons[LEVEL_ERROR] = LoadStockIcon(SIID_ERROR, size);

    memset(&info, 0, sizeof(info));
    info.index = -1;                    // registers the size of cell pictures
    Sft_SetPictureIcon(&info.Cell.CellPicture1, g_hIcons[LEVEL_INFO]);
    SftTreeSplit_SetCellInfo(hwndTree, &info);
}

static void InitTree(HWND hwndDlg)
{
    static SFTTREE_COLUMN columns[COLUMNS] = {
        { 70, ES_RIGHT, ES_RIGHT | SFTTREE_HEADER_UP, TEXT("Record") },
        { 140, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Time") },
        { 110, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP | SFTTREE_HEADER_FILTER, TEXT("Level") },
        { 110, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP | SFTTREE_HEADER_FILTER, TEXT("Source") },
        { 65, ES_RIGHT, ES_RIGHT | SFTTREE_HEADER_UP, TEXT("Duration") },
        { 340, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Message") },
    };
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    SFTTREE_VIRTUALDEF source = { SFTTREE_VERSION_700, 0, GetItem, ReleaseItem };
    SFTTREE_TOOLTIPSPARM toolTips = { ToolTip, 0 };
    int i;

    SftTreeSplit_VirtualInitialize(hwndTree, &source);

    SftTreeSplit_SetPixelScaling(hwndTree, SFTTREE_PIXELSCALING_STRETCH);
    SftTreeSplit_SetAccessibleName(hwndTree, TEXT("Log records"));
    SftTreeSplit_SetColumns(hwndTree, COLUMNS, columns);
    for (i = 0; i < COLUMNS; ++i)
        SftTreeSplit_SetHeaderCol(hwndTree, i, columns[i].lpszTitle);
    SftTreeSplit_SetSplitColumn(hwndTree, 2);   // the left pane keeps the record numbers and times in view
    SftTreeSplit_SetShowHeader(hwndTree, TRUE);
    SftTreeSplit_SetShowHeaderButtons(hwndTree, TRUE);
    SftTreeSplit_SetReorderColumns(hwndTree, TRUE);
    SftTreeSplit_SetOpenEnded(hwndTree, FALSE, TRUE);
    SftTreeSplit_SetOpenEnded(hwndTree, TRUE, FALSE);
    SftTreeSplit_SetTreeLineStyle(hwndTree, SFTTREE_TREELINE_NONE);
    SftTreeSplit_SetShowGrid(hwndTree, TRUE);
    SftTreeSplit_SetGridStyle(hwndTree, SFTTREE_GRID_BOTH);
    SftTreeSplit_SetShowTruncated(hwndTree, TRUE);
    SftTreeSplit_SetSelectionStyle(hwndTree, SFTTREE_SELECTION_CELLS | SFTTREE_SELECTION_OUTLINE);
    SftTreeSplit_SetSelectionArea(hwndTree, SFTTREE_SELECTIONAREA_ALL);
    SftTreeSplit_SetCharSearchMode(hwndTree, SFTTREE_CHARSEARCH_NONE, -1);
    SftTreeSplit_SetCalcVisibleOnly(hwndTree, TRUE);
    SftTreeSplit_SetCalcLimit(hwndTree, 100);   // items looked at for the best column width
    SftTreeSplit_SetScrollTips(hwndTree, TRUE);
    SftTreeSplit_SetToolTipsCallback(hwndTree, &toolTips);
    SftTreeSplit_SetDarkMode(hwndTree, SFTTREE_DARKMODE_AUTO);
    SftTreeSplit_SetHighContrastMode(hwndTree, SFTTREE_HIGHCONTRAST_AUTO);
    LoadIcons(hwndTree);
}

/**********************************************************************/
/*                              Layout                                */
/**********************************************************************/

// How far the edges of the controls move when the dialog grows, in percent of its additional width and height
static const struct { int id, left, top, right, bottom; } g_anchors[] = {
    { IDC_TREE, 0, 0, 100, 100 },
    { IDC_STATUS, 100, 0, 100, 0 },
    { IDC_DETAILS, 0, 100, 100, 100 },
    { 0, 0, 0, 0, 0 },                  // all others
};

static struct {
    int dpi;
    SIZE window, client;                // the dialog's initial size, which is also its smallest
    int count;
    struct { HWND hwnd; RECT rect; } controls[50];
} g_layout;

static int LayoutScale(HWND hwndDlg, int pixels)
{
    return MulDiv(pixels, SftTreeSplit_GetDPI(GetDlgItem(hwndDlg, IDC_TREE)), g_layout.dpi);
}

static void InitLayout(HWND hwndDlg)
{
    HWND hwndChild;
    RECT rect;

    g_layout.dpi = SftTreeSplit_GetDPI(GetDlgItem(hwndDlg, IDC_TREE));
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
/*                           Dialog Proc                              */
/**********************************************************************/

static void OnTreeNotify(HWND hwndDlg, HWND hwndTree, int code)
{
    int col;

    switch (code) {
    case SFTTREEN_SELCHANGE:
        CheckDlgButton(hwndDlg, IDC_FOLLOW, BST_UNCHECKED);
        ShowDetails(hwndDlg);
        break;
    case SFTTREEN_LBUTTONDOWN_COLUMN_HEADERDD:
    case SFTTREEN_LBUTTONDBLCLK_COLUMN_HEADERDD:
        ShowFilterMenu(hwndDlg, hwndTree, SftTreeSplit_GetHeaderButton(hwndTree));
        SftTreeSplit_SetHeaderButton(hwndTree, -1);
        break;
    case SFTTREEN_LBUTTONDOWN_COLUMN_HEADER:
    case SFTTREEN_LBUTTONDBLCLK_COLUMN_HEADER:
        SftTreeSplit_SetHeaderButton(hwndTree, -1);
        break;
    case SFTTREEN_LBUTTONDBLCLK_COLUMNRES:
        col = SftTreeSplit_GetResizeColumn(hwndTree);
        if (col >= 0)
            SftTreeSplit_MakeColumnOptimal(hwndTree, col);
        else
            SftTreeSplit_MakeSplitterOptimal(hwndTree);
        SftTreeSplit_RecalcHorizontalExtent(hwndTree);
        break;
    case SFTTREEN_DPI_CHANGED:
        LoadIcons(hwndTree);
        SftTreeSplit_MakeRowVisible(hwndTree, SftTreeSplit_GetCaretIndex(hwndTree));
        break;
    }
}

INT_PTR CALLBACK MainDialogProc(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);

    switch (msg) {
    case WM_INITDIALOG:
        SendMessage(hwndDlg, WM_SETICON, ICON_BIG, (LPARAM) LoadIcon(g_hInst, MAKEINTRESOURCE(IDI_APP)));
        g_records = FIRSTRECORDS;
        g_startTime = LocalTimeInMilliseconds() - (ULONGLONG) g_records * RECORDTIME;
        InitTree(hwndDlg);
        SetFilter(hwndDlg, ALL_LEVELS, ALL_SOURCES);
        SftTreeSplit_RecalcHorizontalExtent(hwndTree);
        SftTreeSplit_MakeSplitterOptimal(hwndTree);
        SelectItem(hwndDlg, g_shown - 1);
        SftDarkMode_ApplyToDialog(hwndDlg);
        InitLayout(hwndDlg);
        CenterWindow(hwndDlg);
        SetTimer(hwndDlg, 1, RECORDTIME, NULL);
        SetFocus(hwndTree);
        return FALSE;                   // the focus is set

    case WM_TIMER:
        OnTimer(hwndDlg);
        return TRUE;

    case WM_SIZE:
    case WM_APP_LAYOUT:
        Layout(hwndDlg);
        FillWindow(hwndTree);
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

    case WM_CONTEXTMENU:
        if ((HWND) wParam != hwndTree)
            break;
        ShowContextMenu(hwndDlg, hwndTree, lParam);
        return TRUE;

    case WM_VKEYTOITEM:
        if (LOWORD(wParam) == VK_F3) {
            FindNext(hwndDlg);
            return -2;                  // handled
        }
        return -1;                      // default action

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_TREE:
            OnTreeNotify(hwndDlg, hwndTree, HIWORD(wParam));
            return TRUE;
        case IDC_FINDNEXT:
            FindNext(hwndDlg);
            return TRUE;
        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return TRUE;
        default:
            if (OnMenuCommand(hwndDlg, LOWORD(wParam)))
                return TRUE;
            break;
        }
        break;

    case WM_DESTROY:
        KillTimer(hwndDlg, 1);
        SftTreeSplit_VirtualInitialize(hwndTree, NULL);
        FreeIcons();
        free(g_lpShown);
        break;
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
