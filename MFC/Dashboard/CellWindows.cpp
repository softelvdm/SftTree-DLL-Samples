/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "stdafx.h"
#include "CellWindows.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CChartWnd

BOOL CChartWnd::m_fHighContrast;

BEGIN_MESSAGE_MAP(CChartWnd, CStatic)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

static Gdiplus::Color MakeColor(COLORREF color, BYTE alpha = 255)
{
    return Gdiplus::Color(alpha, GetRValue(color), GetGValue(color), GetBValue(color));
}

// A small chart shows the curve only, a large one the target temperature and a scale as well.
void CChartWnd::OnPaint()
{
    CPaintDC dc(this);
    CRect rect;
    GetClientRect(&rect);
    if (rect.IsRectEmpty())
        return;

    BOOL fDark = SftDarkMode_IsActive();
    COLORREF textColor = fDark ? SFTDARKMODE_TEXT_COLOR : GetSysColor(COLOR_WINDOWTEXT);
    COLORREF lineColor = m_fHighContrast ? textColor : fDark ? RGB(96, 170, 255) : RGB(0, 95, 184);
    LOGFONT lf;
    GetParent()->GetFont()->GetLogFont(&lf);
    float unit = abs(lf.lfHeight) / 11.0f;      // grows with the font, and so with the monitor's DPI
    BOOL fLarge = rect.Height() > 40 * unit;

    double low = m_pRoom->m_temperature, high = low;
    for (int i = 0; i < HISTORY; ++i) {
        low = min(low, m_pRoom->m_history[i]);
        high = max(high, m_pRoom->m_history[i]);
    }
    if (fLarge) {
        low = floor(min(low, m_pRoom->m_target - 1.0));
        high = ceil(max(high, m_pRoom->m_target + 1.0));
    } else {
        low -= 0.5;
        high += 0.5;
    }

    Gdiplus::Bitmap buffer(rect.Width(), rect.Height(), PixelFormat32bppRGB);
    Gdiplus::Graphics graphics(&buffer);
    graphics.Clear(MakeColor(fDark ? SFTDARKMODE_BG_COLOR : GetSysColor(COLOR_WINDOW)));
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    float left = fLarge ? 30 * unit : 4 * unit, right = rect.Width() - 4 * unit;
    float top = fLarge ? 6 * unit : 2 * unit, bottom = rect.Height() - top;
    auto GetY = [=](double temperature) { return (float) (bottom - (temperature - low) / (high - low) * (bottom - top)); };

    if (fLarge) {
        Gdiplus::Font font(dc, &lf);
        Gdiplus::SolidBrush textBrush(MakeColor(textColor));
        Gdiplus::Pen gridPen(MakeColor(textColor, 50)), targetPen(MakeColor(textColor), unit);
        Gdiplus::StringFormat format;
        format.SetAlignment(Gdiplus::StringAlignmentFar);
        format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        targetPen.SetDashStyle(Gdiplus::DashStyleDash);

        int step = 1 + (int) ((high - low) / 6);
        for (int degrees = (int) low; degrees <= (int) high; degrees += step) {
            CString strText;
            strText.Format(_T("%d\xb0"), degrees);
            graphics.DrawLine(&gridPen, left, GetY(degrees), right, GetY(degrees));
            graphics.DrawString(strText, -1, &font, Gdiplus::RectF(0, GetY(degrees) - 10 * unit, left - 2 * unit, 20 * unit), &format, &textBrush);
        }
        graphics.DrawLine(&targetPen, left, GetY(m_pRoom->m_target), right, GetY(m_pRoom->m_target));
    }

    Gdiplus::PointF points[HISTORY + 2];
    for (int i = 0; i < HISTORY; ++i)
        points[i] = Gdiplus::PointF(left + (right - left) * i / (HISTORY - 1), GetY(m_pRoom->m_history[i]));
    points[HISTORY] = Gdiplus::PointF(right, bottom);
    points[HISTORY + 1] = Gdiplus::PointF(left, bottom);
    Gdiplus::SolidBrush areaBrush(MakeColor(lineColor, 40));
    Gdiplus::Pen linePen(MakeColor(lineColor), 1.5f * unit);
    graphics.FillPolygon(&areaBrush, points, HISTORY + 2);
    graphics.DrawLines(&linePen, points, HISTORY);

    Gdiplus::Graphics(dc).DrawImage(&buffer, 0, 0, rect.Width(), rect.Height());
}

/////////////////////////////////////////////////////////////////////////////
// CCellDialog

BEGIN_MESSAGE_MAP(CCellDialog, CDialog)
    ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

LRESULT CCellDialog::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    INT_PTR dmResult;
    if (SftDarkMode_HandleDialogMessage(m_hWnd, message, wParam, lParam, &dmResult))
        return dmResult;
    return CDialog::WindowProc(message, wParam, lParam);
}

// The dialog has the background color of the tree control's cells.
HBRUSH CCellDialog::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT ctlColor)
{
    HBRUSH hBrush = CDialog::OnCtlColor(pDC, pWnd, ctlColor);
    if (ctlColor == CTLCOLOR_DLG || ctlColor == CTLCOLOR_STATIC || ctlColor == CTLCOLOR_BTN) {
        pDC->SetTextColor(GetSysColor(COLOR_WINDOWTEXT));
        pDC->SetBkColor(GetSysColor(COLOR_WINDOW));
        hBrush = GetSysColorBrush(COLOR_WINDOW);
    }
    return hBrush;
}

/////////////////////////////////////////////////////////////////////////////
// CTargetDlg

BEGIN_MESSAGE_MAP(CTargetDlg, CCellDialog)
    ON_WM_HSCROLL()
END_MESSAGE_MAP()

BOOL CTargetDlg::OnInitDialog()
{
    CSliderCtrl* pSlider = (CSliderCtrl*) GetDlgItem(IDC_SLIDER);

    CDialog::OnInitDialog();
    pSlider->SetRange(TARGET_MIN, TARGET_MAX);
    pSlider->SetPageSize(5);
    pSlider->SetPos(m_pRoom->m_target);
    pSlider->SetWindowText(CString(_T("Target temperature, ")) + m_pRoom->m_lpszName);
    ShowTarget();
    SftDarkMode_ApplyToChildren(m_hWnd);
    return TRUE;
}

void CTargetDlg::ShowTarget()
{
    CString strText;
    strText.Format(_T("%d \xb0\x46"), m_pRoom->m_target);
    SetDlgItemText(IDC_VALUE, strText);
}

// A slider reports to its parent window. The tree control would scroll, so the slider is in a dialog of its own.
void CTargetDlg::OnHScroll(UINT code, UINT pos, CScrollBar* pScrollBar)
{
    m_pRoom->m_target = ((CSliderCtrl*) GetDlgItem(IDC_SLIDER))->GetPos();
    ShowTarget();
}

/////////////////////////////////////////////////////////////////////////////
// CSettingsDlg

BEGIN_MESSAGE_MAP(CSettingsDlg, CCellDialog)
    ON_BN_CLICKED(IDC_NIGHT, OnNight)
    ON_BN_CLICKED(IDC_BOOST, OnBoost)
    ON_CBN_SELCHANGE(IDC_FROM, OnHours)
    ON_CBN_SELCHANGE(IDC_TO, OnHours)
    ON_EN_CHANGE(IDC_NOTES, OnNotes)
END_MESSAGE_MAP()

void CSettingsDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_CHART, m_Chart);
    DDX_Check(pDX, IDC_NIGHT, m_pRoom->m_fNight);
    DDX_CBIndex(pDX, IDC_FROM, m_pRoom->m_nightFrom);
    DDX_CBIndex(pDX, IDC_TO, m_pRoom->m_nightTo);
    DDX_Text(pDX, IDC_NOTES, m_pRoom->m_strNotes);
}

BOOL CSettingsDlg::OnInitDialog()
{
    CComboBox* pFrom = (CComboBox*) GetDlgItem(IDC_FROM);
    CComboBox* pTo = (CComboBox*) GetDlgItem(IDC_TO);

    for (int hour = 0; hour < 24; ++hour) {
        SYSTEMTIME st = { 2000, 1, 0, 1, (WORD) hour };
        TCHAR szTime[40];
        GetTimeFormat(LOCALE_USER_DEFAULT, TIME_NOSECONDS, &st, NULL, szTime, 40);
        pFrom->AddString(szTime);
        pTo->AddString(szTime);
    }
    m_Chart.m_pRoom = m_pRoom;
    CDialog::OnInitDialog();
    ((CEdit*) GetDlgItem(IDC_NOTES))->SetLimitText(200);
    OnNight();
    ShowBoost();
    SftDarkMode_ApplyToChildren(m_hWnd);
    return TRUE;
}

void CSettingsDlg::OnNight()
{
    m_pRoom->m_fNight = IsDlgButtonChecked(IDC_NIGHT);
    GetDlgItem(IDC_FROM)->EnableWindow(m_pRoom->m_fNight);
    GetDlgItem(IDC_TO)->EnableWindow(m_pRoom->m_fNight);
}

void CSettingsDlg::OnHours()
{
    m_pRoom->m_nightFrom = ((CComboBox*) GetDlgItem(IDC_FROM))->GetCurSel();
    m_pRoom->m_nightTo = ((CComboBox*) GetDlgItem(IDC_TO))->GetCurSel();
}

void CSettingsDlg::OnNotes()
{
    GetDlgItemText(IDC_NOTES, m_pRoom->m_strNotes);
}

void CSettingsDlg::OnBoost()
{
    m_pRoom->m_boost = m_pRoom->m_boost > 0 ? 0 : BOOST_SECONDS;
    ShowBoost();
}

void CSettingsDlg::ShowBoost()
{
    CString strText(_T("Boost"));
    if (m_pRoom->m_boost > 0)
        strText.Format(_T("End Boost (%d)"), m_pRoom->m_boost);
    SetDlgItemText(IDC_BOOST, strText);
}
