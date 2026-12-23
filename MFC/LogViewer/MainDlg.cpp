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
// Log Records

// The records are made up when they are needed, always the same for the same number. An application would read them from a file or a database.

#define FIRSTRECORDS    1000000         // records when the application starts
#define RECORDTIME      250             // milliseconds from one record to the next

enum { LEVEL_DEBUG, LEVEL_INFO, LEVEL_WARNING, LEVEL_ERROR, LEVELS };
static const LPCTSTR g_levels[LEVELS] = { _T("Debug"), _T("Info"), _T("Warning"), _T("Error") };

enum { SOURCE_CACHE, SOURCE_DATABASE, SOURCE_MAIL, SOURCE_PAYMENTS, SOURCE_SCHEDULER, SOURCE_WEB, SOURCES };
static const LPCTSTR g_sources[SOURCES] = { _T("Cache"), _T("Database"), _T("Mail"), _T("Payments"), _T("Scheduler"), _T("Web") };

static const struct {
    int level, source;
    LPCTSTR lpszText;
} g_messages[] = {
    { LEVEL_DEBUG, SOURCE_CACHE, _T("Session %d was found") },
    { LEVEL_DEBUG, SOURCE_CACHE, _T("Product %d was added") },
    { LEVEL_DEBUG, SOURCE_DATABASE, _T("Query returned %d rows") },
    { LEVEL_DEBUG, SOURCE_SCHEDULER, _T("Job %d isn't due yet") },
    { LEVEL_INFO, SOURCE_WEB, _T("GET /products/%d") },
    { LEVEL_INFO, SOURCE_WEB, _T("GET /orders/%d") },
    { LEVEL_INFO, SOURCE_WEB, _T("POST /cart/%d") },
    { LEVEL_INFO, SOURCE_MAIL, _T("Message %d was sent") },
    { LEVEL_INFO, SOURCE_PAYMENTS, _T("Payment %d was approved") },
    { LEVEL_INFO, SOURCE_SCHEDULER, _T("Job %d is finished") },
    { LEVEL_WARNING, SOURCE_WEB, _T("GET /products/%d was answered with 404, the product doesn't exist") },
    { LEVEL_WARNING, SOURCE_DATABASE, _T("Query %d took longer than expected") },
    { LEVEL_WARNING, SOURCE_MAIL, _T("Message %d couldn't be delivered and will be sent again") },
    { LEVEL_WARNING, SOURCE_CACHE, _T("Product %d was removed because memory is low") },
    { LEVEL_ERROR, SOURCE_DATABASE, _T("Transaction %d was rolled back because of a deadlock") },
    { LEVEL_ERROR, SOURCE_WEB, _T("POST /cart/%d was answered with 500, the server failed") },
    { LEVEL_ERROR, SOURCE_PAYMENTS, _T("Payment %d failed, the bank doesn't answer") },
};
#define MESSAGES        _countof(g_messages)
#define FIRST_WARNING   10              // index in g_messages
#define FIRST_ERROR     14

static void GetRecord(int record, RECORD& r)
{
    UINT hash = ((UINT) record + 1) * 2654435761u;

    hash = (hash ^ (hash >> 15)) * 2246822519u;
    hash ^= hash >> 13;
    int percent = hash % 1000;
    hash /= 1000;
    if (percent < 6)
        r.message = FIRST_ERROR + hash % (MESSAGES - FIRST_ERROR);
    else if (percent < 60)
        r.message = FIRST_WARNING + hash % (FIRST_ERROR - FIRST_WARNING);
    else
        r.message = hash % FIRST_WARNING;
    r.number = 1000 + hash % 8999;
    r.duration = percent < 60 ? 900 + hash % 4000 : 2 + hash % 180;
}

static CString FormatMessageText(const RECORD& r)
{
    CString strText;
    strText.Format(g_messages[r.message].lpszText, r.number);
    return strText;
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

CString CMainDlg::FormatTime(int record)
{
    SYSTEMTIME st;
    FILETIME ft;
    ULARGE_INTEGER t;
    CString strText;

    t.QuadPart = (m_startTime + (ULONGLONG) record * RECORDTIME) * 10000;
    ft.dwLowDateTime = t.LowPart;
    ft.dwHighDateTime = t.HighPart;
    FileTimeToSystemTime(&ft, &st);
    strText.Format(_T("%04d-%02d-%02d %02d:%02d:%02d.%03d"), st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    return strText;
}

static CString FormatNumber(int number)
{
    TCHAR szText[40], szDecimal[8], szThousand[8];
    NUMBERFMT format = { 0, 0, 3, szDecimal, szThousand, 1 };
    CString strNumber;

    GetLocaleInfo(LOCALE_USER_DEFAULT, LOCALE_SDECIMAL, szDecimal, 8);
    GetLocaleInfo(LOCALE_USER_DEFAULT, LOCALE_STHOUSAND, szThousand, 8);
    strNumber.Format(_T("%d"), number);
    if (GetNumberFormat(LOCALE_USER_DEFAULT, 0, strNumber, &format, szText, 40))
        strNumber = szText;
    return strNumber;
}

/////////////////////////////////////////////////////////////////////////////
// Filter

#define ALL_LEVELS      ((1 << LEVELS) - 1)
#define ALL_SOURCES     ((1 << SOURCES) - 1)

int CMainDlg::RecordOfItem(int index)
{
    return m_fFiltered ? m_Items[index] : index;
}

// Returns the item of a record or, if the filter hides it, of the first one shown after it.
int CMainDlg::ItemOfRecord(int record)
{
    int low = 0, high = m_shown;

    if (!m_fFiltered)
        return min(record, m_shown - 1);
    while (low < high) {
        int middle = (low + high) / 2;
        if (m_Items[middle] < record)
            low = middle + 1;
        else
            high = middle;
    }
    return min(low, m_shown - 1);
}

// Filters the records that were added since the last call.
void CMainDlg::FilterRecords()
{
    if (!m_fFiltered) {
        m_shown = m_records;
        return;
    }
    for ( ; m_filtered < m_records; ++m_filtered) {
        RECORD record;
        GetRecord(m_filtered, record);
        if ((m_levelFilter & (1 << g_messages[record.message].level)) && (m_sourceFilter & (1 << g_messages[record.message].source)))
            m_Items.Add(m_filtered);
    }
    m_shown = (int) m_Items.GetCount();
}

/////////////////////////////////////////////////////////////////////////////
// Virtual Data Source

enum { COL_RECORD, COL_TIME, COL_LEVEL, COL_SOURCE, COL_DURATION, COL_MESSAGE, COLUMNS };

#define CALCITEMS       100             // items looked at for the best column width

// The tree control calls this for every item it needs. What it gets has to stay valid until it calls ReleaseItem.
void CALLBACK CMainDlg::GetItem(HWND hwndTree, SFTTREE_DWORD_PTR userData, int totCols, LONG index, LPSFTTREE_ITEM* lplpItem)
{
    static SFTTREE_ITEM item;
    static SFTTREE_CELL cells[COLUMNS];
    static CString strText[COLUMNS];
    static LPTSTR lpszText[COLUMNS];
    CMainDlg* pDlg = (CMainDlg*) userData;
    int number = pDlg->RecordOfItem(index);
    RECORD record;

    GetRecord(number, record);
    int level = g_messages[record.message].level;

    strText[COL_RECORD] = FormatNumber(number + 1);
    strText[COL_TIME] = pDlg->FormatTime(number);
    strText[COL_LEVEL] = g_levels[level];
    strText[COL_SOURCE] = g_sources[g_messages[record.message].source];
    strText[COL_DURATION].Format(_T("%d ms"), record.duration);
    strText[COL_MESSAGE] = FormatMessageText(record);

    memset(&item, 0, sizeof(item));
    item.fShown = item.fEnabled = TRUE;
    item.alpszString = lpszText;
    item.aCells = cells;
    memset(cells, 0, sizeof(cells));
    for (int col = 0; col < COLUMNS; ++col) {
        lpszText[col] = const_cast<LPTSTR>((LPCTSTR) strText[col]);
        cells[col].colorBg = cells[col].colorFg = cells[col].colorBgSel = cells[col].colorFgSel = SFTTREE_NOCOLOR;
        cells[col].colorBgEnd = cells[col].colorBgSelEnd = SFTTREE_NOCOLOR;
        if (level == LEVEL_ERROR && !pDlg->m_Tree.IsHighContrastActive())
            cells[col].colorBg = SftDarkMode_IsActive() ? RGB(78, 34, 34) : RGB(255, 230, 230);
    }
    if (pDlg->m_hIcons[level])
        Sft_SetPictureIcon(&cells[COL_LEVEL].CellPicture1, pDlg->m_hIcons[level]);
    *lplpItem = &item;
}

void CALLBACK CMainDlg::ReleaseItem(HWND hwndTree, SFTTREE_DWORD_PTR userData, int totCols, LONG index, LPSFTTREE_ITEM lpItem)
{
    // the items of GetItem are static, so there is nothing to release
}

// While the scroll bar is dragged, a tooltip shows the time of the first record displayed.
void CALLBACK CMainDlg::ToolTip(HWND hwndTree, LPTSTR lpszText, int type, int index, int col, SFTTREE_DWORD_PTR userData, BOOL* lpfInPlace)
{
    CMainDlg* pDlg = (CMainDlg*) userData;
    if (type == SFTTREE_TOOLTIP_VSCROLL)
        lstrcpy(lpszText, pDlg->FormatTime(pDlg->RecordOfItem(index)));
}

/////////////////////////////////////////////////////////////////////////////
// Display

void CMainDlg::ShowDetails()
{
    int index = m_Tree.GetCurSel();
    CString strText;

    if (index >= 0 && index < m_shown) {
        int number = RecordOfItem(index);
        RECORD record;
        GetRecord(number, record);
        strText.Format(_T("%s\r\n\r\nRecord %s, %s\r\n%s from %s, %d ms"), (LPCTSTR) FormatMessageText(record), (LPCTSTR) FormatNumber(number + 1),
            (LPCTSTR) FormatTime(number), g_levels[g_messages[record.message].level], g_sources[g_messages[record.message].source], record.duration);
    }
    SetDlgItemText(IDC_DETAILS, strText);
}

void CMainDlg::ShowStatus()
{
    CString strText = FormatNumber(m_records) + _T(" records");
    if (m_fFiltered)
        strText = FormatNumber(m_shown) + _T(" of ") + strText;
    SetDlgItemText(IDC_STATUS, strText);
}

void CMainDlg::SelectItem(int index)
{
    if (index >= 0) {
        m_Tree.SetCurSel(index);
        m_Tree.SetCaretIndex(index);
        m_Tree.MakeRowVisible(index);
    }
    ShowDetails();
}

// Tells the tree control how many items there are now. It forgets the selection, so the application selects an item again.
void CMainDlg::UpdateCount(int record)
{
    m_Tree.SetRedraw(FALSE);
    m_Tree.VirtualCount(m_shown, m_shown, 0);
    SelectItem(ItemOfRecord(record));
    m_Tree.SetRedraw(TRUE);
    m_Tree.Invalidate();
    ShowStatus();
}

// Scrolls back when a larger window has room for more records than there are below the first one displayed.
void CMainDlg::FillWindow()
{
    int top = max(0, m_shown - m_Tree.GetItemsShownComplete());
    if (m_Tree.GetTopIndex() > top)
        m_Tree.SetTopIndex(top);
}

static int CountBits(int bits)
{
    int count = 0;
    for ( ; bits; bits &= bits - 1)
        ++count;
    return count;
}

void CMainDlg::SetFilter(int levels, int sources)
{
    int index = m_Tree.GetCurSel();
    int record = index >= 0 && index < m_shown ? RecordOfItem(index) : 0;
    CString strText;

    m_levelFilter = levels ? levels : ALL_LEVELS;
    m_sourceFilter = sources ? sources : ALL_SOURCES;
    m_fFiltered = m_levelFilter != ALL_LEVELS || m_sourceFilter != ALL_SOURCES;
    m_Items.RemoveAll();
    m_filtered = 0;
    FilterRecords();

    strText = _T("Level");
    if (m_levelFilter != ALL_LEVELS)
        strText.Format(_T("Level (%d of %d)"), CountBits(m_levelFilter), LEVELS);
    m_Tree.SetHeader(COL_LEVEL, strText);
    strText = _T("Source");
    if (m_sourceFilter != ALL_SOURCES)
        strText.Format(_T("Source (%d of %d)"), CountBits(m_sourceFilter), SOURCES);
    m_Tree.SetHeader(COL_SOURCE, strText);
    UpdateCount(record);
}

void CMainDlg::OnFindNext()
{
    int index = m_Tree.GetCurSel(), i;
    CString strFind;

    GetDlgItemText(IDC_FIND, strFind);
    if (strFind.IsEmpty() || m_shown == 0) {
        GetDlgItem(IDC_FIND)->SetFocus();
        return;
    }
    CheckDlgButton(IDC_FOLLOW, BST_UNCHECKED);
    CWaitCursor wait;
    for (i = 1; i <= m_shown; ++i) {    // continues with the first record after the last one
        RECORD record;
        int found = (index + i) % m_shown;
        GetRecord(RecordOfItem(found), record);
        if (StrStrI(FormatMessageText(record), strFind)) {
            SelectItem(found);
            break;
        }
    }
    if (i > m_shown)
        SetDlgItemText(IDC_DETAILS, _T("The text was not found in the records shown."));
}

// Adds the records of the time that has passed, and shows the last one.
void CMainDlg::OnTimer(UINT_PTR id)
{
    int records = (int) ((LocalTimeInMilliseconds() - m_startTime) / RECORDTIME);

    if (IsDlgButtonChecked(IDC_FOLLOW) != BST_CHECKED || records <= m_records)
        return;
    m_records = records;
    FilterRecords();
    UpdateCount(m_records);
}

/////////////////////////////////////////////////////////////////////////////
// Menus

static void CreateFilterMenu(CMenu& menu, const LPCTSTR* lpszNames, int count, int filter, UINT idFirst)
{
    menu.CreatePopupMenu();
    for (int i = 0; i < count; ++i)
        menu.AppendMenu(MF_STRING | (filter & (1 << i) ? MF_CHECKED : MF_UNCHECKED), idFirst + i, lpszNames[i]);
}

// The filter buttons in the headers of the Level and Source columns open these menus.
void CMainDlg::ShowFilterMenu(int col)
{
    CMenu menu;
    CRect rect;

    if (!m_Tree.GetDisplayHeaderDropDownRect(col, &rect))
        return;
    m_Tree.ClientToScreen(&rect);
    if (col == COL_LEVEL)
        CreateFilterMenu(menu, g_levels, LEVELS, m_levelFilter, ID_LEVELS);
    else
        CreateFilterMenu(menu, g_sources, SOURCES, m_sourceFilter, ID_SOURCES);
    menu.TrackPopupMenu(TPM_RIGHTALIGN, rect.right, rect.bottom, this);
}

// The context menu has the filters too, so they can be used without a mouse.
void CMainDlg::OnContextMenu(CWnd* pWnd, CPoint pt)
{
    int index = m_Tree.GetCurSel();
    CMenu menu, levels, sources;
    CRect rect;

    if (pWnd != &m_Tree)
        return;
    if (pt.x == -1 && pt.y == -1) {
        pt = CPoint(0, 0);
        if (index >= 0) {
            m_Tree.MakeRowVisible(index);
            if (m_Tree.GetDisplayCellRect(index, COL_TIME, TRUE, &rect, NULL))
                pt = CPoint(rect.left, rect.bottom);
        }
        m_Tree.ClientToScreen(&pt);
    } else {
        CPoint ptTree = pt;
        m_Tree.ScreenToClient(&ptTree);
        index = m_Tree.CalcIndexFromPointEx(&ptTree);
        if (index >= 0 && index < m_shown) {
            CheckDlgButton(IDC_FOLLOW, BST_UNCHECKED);
            SelectItem(index);
        }
        index = m_Tree.GetCurSel();
    }

    menu.CreatePopupMenu();
    if (index >= 0 && index < m_shown) {
        RECORD record;
        GetRecord(RecordOfItem(index), record);
        menu.AppendMenu(MF_STRING, ID_ONLYLEVEL, CString(_T("Only \"")) + g_levels[g_messages[record.message].level] + _T("\" &Records"));
        menu.AppendMenu(MF_STRING, ID_ONLYSOURCE, CString(_T("Only Records &from \"")) + g_sources[g_messages[record.message].source] + _T("\""));
        menu.AppendMenu(MF_SEPARATOR);
    }
    CreateFilterMenu(levels, g_levels, LEVELS, m_levelFilter, ID_LEVELS);
    CreateFilterMenu(sources, g_sources, SOURCES, m_sourceFilter, ID_SOURCES);
    menu.AppendMenu(MF_POPUP, (UINT_PTR) levels.Detach(), _T("&Level"));    // the menu deletes its submenus
    menu.AppendMenu(MF_POPUP, (UINT_PTR) sources.Detach(), _T("&Source"));
    menu.AppendMenu(MF_STRING | (m_fFiltered ? MF_ENABLED : MF_GRAYED), ID_SHOWALL, _T("Show &All Records"));
    menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, this);
}

// Returns FALSE if no record is selected.
BOOL CMainDlg::GetSelectedRecord(RECORD& record)
{
    int index = m_Tree.GetCurSel();
    if (index < 0 || index >= m_shown)
        return FALSE;
    GetRecord(RecordOfItem(index), record);
    return TRUE;
}

void CMainDlg::OnOnlyLevel()
{
    RECORD record;
    if (GetSelectedRecord(record))
        SetFilter(1 << g_messages[record.message].level, m_sourceFilter);
}

void CMainDlg::OnOnlySource()
{
    RECORD record;
    if (GetSelectedRecord(record))
        SetFilter(m_levelFilter, 1 << g_messages[record.message].source);
}

void CMainDlg::OnShowAll()
{
    SetFilter(ALL_LEVELS, ALL_SOURCES);
}

void CMainDlg::OnLevel(UINT id)
{
    SetFilter(m_levelFilter ^ (1 << (id - ID_LEVELS)), m_sourceFilter);
}

void CMainDlg::OnSource(UINT id)
{
    SetFilter(m_levelFilter, m_sourceFilter ^ (1 << (id - ID_SOURCES)));
}

/////////////////////////////////////////////////////////////////////////////
// Initialization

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

void CMainDlg::FreeIcons()
{
    for (int i = 0; i < LEVELS; ++i)
        if (m_hIcons[i])
            DestroyIcon(m_hIcons[i]);
}

// Loads the icons for the DPI of the monitor that shows the tree control. Debug records have none.
void CMainDlg::LoadIcons()
{
    int size = MulDiv(16, m_Tree.GetDPI(), 96);
    SFTTREE_CELLINFOPARM info;

    FreeIcons();
    m_hIcons[LEVEL_INFO] = LoadStockIcon(SIID_INFO, size);
    m_hIcons[LEVEL_WARNING] = LoadStockIcon(SIID_WARNING, size);
    m_hIcons[LEVEL_ERROR] = LoadStockIcon(SIID_ERROR, size);

    memset(&info, 0, sizeof(info));
    info.index = -1;                    // registers the size of cell pictures
    Sft_SetPictureIcon(&info.Cell.CellPicture1, m_hIcons[LEVEL_INFO]);
    m_Tree.SetCellInfo(&info);
}

void CMainDlg::InitTree()
{
    static SFTTREE_COLUMN columns[COLUMNS] = {
        { 70, ES_RIGHT, ES_RIGHT | SFTTREE_HEADER_UP, _T("Record") },
        { 140, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Time") },
        { 110, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP | SFTTREE_HEADER_FILTER, _T("Level") },
        { 110, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP | SFTTREE_HEADER_FILTER, _T("Source") },
        { 65, ES_RIGHT, ES_RIGHT | SFTTREE_HEADER_UP, _T("Duration") },
        { 340, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, _T("Message") },
    };
    SFTTREE_VIRTUALDEF source = { SFTTREE_VERSION_700, (SFTTREE_DWORD_PTR) this, GetItem, ReleaseItem };
    SFTTREE_TOOLTIPSPARM toolTips = { ToolTip, (SFTTREE_DWORD_PTR) this };

    m_Tree.VirtualInitialize(&source);

    m_Tree.SetPixelScaling(SFTTREE_PIXELSCALING_STRETCH);
    m_Tree.SetAccessibleName(_T("Log records"));
    m_Tree.SetColumns(COLUMNS, columns);
    for (int i = 0; i < COLUMNS; ++i)
        m_Tree.SetHeader(i, columns[i].lpszTitle);
    m_Tree.SetSplitColumn(2);   // the left pane keeps the record numbers and times in view
    m_Tree.SetShowHeader(TRUE);
    m_Tree.SetShowHeaderButtons(TRUE);
    m_Tree.SetReorderColumns(TRUE);
    m_Tree.SetOpenEnded(FALSE, TRUE);
    m_Tree.SetOpenEnded(TRUE, FALSE);
    m_Tree.SetTreeLineStyle(SFTTREE_TREELINE_NONE);
    m_Tree.SetShowGrid(TRUE);
    m_Tree.SetGridStyle(SFTTREE_GRID_BOTH);
    m_Tree.SetShowTruncated(TRUE);
    m_Tree.SetSelectionStyle(SFTTREE_SELECTION_CELLS | SFTTREE_SELECTION_OUTLINE);
    m_Tree.SetSelectionArea(SFTTREE_SELECTIONAREA_ALL);
    m_Tree.SetCharSearchMode(SFTTREE_CHARSEARCH_NONE, -1);
    m_Tree.SetScrollTips(TRUE);
    m_Tree.SetToolTipsCallback(&toolTips);
    m_Tree.SetDarkMode(SFTTREE_DARKMODE_AUTO);
    m_Tree.SetHighContrastMode(SFTTREE_HIGHCONTRAST_AUTO);
    LoadIcons();
}

/////////////////////////////////////////////////////////////////////////////
// Layout

// How far the edges of the controls move when the dialog grows, in percent of its additional width and height
static const CDialogLayout::ANCHOR g_anchors[] = {
    { IDC_TREE, 0, 0, 100, 100 },
    { IDC_STATUS, 100, 0, 100, 0 },
    { IDC_DETAILS, 0, 100, 100, 100 },
    { 0, 0, 0, 0, 0 },                  // all others
};

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

BEGIN_MESSAGE_MAP(CMainDlg, CDialog)
    ON_BN_CLICKED(IDC_FINDNEXT, OnFindNext)
    ON_WM_TIMER()
    ON_WM_CONTEXTMENU()
    ON_WM_VKEYTOITEM()
    ON_COMMAND(ID_ONLYLEVEL, OnOnlyLevel)
    ON_COMMAND(ID_ONLYSOURCE, OnOnlySource)
    ON_COMMAND(ID_SHOWALL, OnShowAll)
    ON_COMMAND_RANGE(ID_LEVELS, ID_LEVELS + LEVELS - 1, OnLevel)
    ON_COMMAND_RANGE(ID_SOURCES, ID_SOURCES + SOURCES - 1, OnSource)
    ON_SFTTREEN_SELCHANGE(IDC_TREE, OnTreeSelChange)
    ON_SFTTREEN_LBUTTONDOWN_COLUMN_HEADERDD(IDC_TREE, OnTreeFilterButton)
    ON_SFTTREEN_LBUTTONDBLCLK_COLUMN_HEADERDD(IDC_TREE, OnTreeFilterButton)
    ON_SFTTREEN_LBUTTONDOWN_COLUMN_HEADER(IDC_TREE, OnTreeHeader)
    ON_SFTTREEN_LBUTTONDBLCLK_COLUMN_HEADER(IDC_TREE, OnTreeHeader)
    ON_SFTTREEN_LBUTTONDBLCLK_COLUMNRES(IDC_TREE, OnTreeResizeDoubleClick)
    ON_CONTROL(SFTTREEN_DPI_CHANGED, IDC_TREE, OnTreeDpiChanged)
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
    m_records = FIRSTRECORDS;
    m_startTime = LocalTimeInMilliseconds() - (ULONGLONG) m_records * RECORDTIME;
    m_levelFilter = ALL_LEVELS;
    m_sourceFilter = ALL_SOURCES;
    m_fFiltered = FALSE;
    m_shown = m_filtered = 0;
    m_Items.SetSize(0, 100000);         // grows in steps of 100,000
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
    SetFilter(ALL_LEVELS, ALL_SOURCES);
    m_Tree.RecalcHorizontalExtent(CALCITEMS, TRUE);
    m_Tree.MakeSplitterOptimal();
    SelectItem(m_shown - 1);
    SftDarkMode_ApplyToDialog(m_hWnd);
    m_Layout.Init(this, g_anchors, m_Tree.GetDPI());
    CenterWindow();
    SetTimer(1, RECORDTIME, NULL);
    m_Tree.SetFocus();
    return FALSE;                       // the focus is set
}

void CMainDlg::OnOK()
{
    // the Enter key doesn't close the dialog
}

void CMainDlg::OnDestroy()
{
    KillTimer(1);
    m_Tree.VirtualInitialize(NULL);
    FreeIcons();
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
    FillWindow();
    return 0;
}

int CMainDlg::OnVKeyToItem(UINT vk, CListBox* pTree, UINT index)
{
    if (vk == VK_F3) {
        OnFindNext();
        return -2;                      // handled
    }
    return -1;                          // default action
}

void CMainDlg::OnTreeSelChange()
{
    CheckDlgButton(IDC_FOLLOW, BST_UNCHECKED);
    ShowDetails();
}

void CMainDlg::OnTreeFilterButton()
{
    ShowFilterMenu(m_Tree.GetHeaderButton());
    m_Tree.SetHeaderButton(-1);
}

void CMainDlg::OnTreeHeader()
{
    m_Tree.SetHeaderButton(-1);
}

void CMainDlg::OnTreeResizeDoubleClick()
{
    int col = m_Tree.GetResizeColumn();
    if (col >= 0)
        m_Tree.MakeColumnOptimal(col, CALCITEMS, TRUE);
    else
        m_Tree.MakeSplitterOptimal();
    m_Tree.RecalcHorizontalExtent(CALCITEMS, TRUE);
}

void CMainDlg::OnTreeDpiChanged()
{
    LoadIcons();
    m_Tree.MakeRowVisible(m_Tree.GetCaretIndex());
}
