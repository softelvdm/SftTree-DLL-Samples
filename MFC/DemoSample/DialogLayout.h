/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#pragma once

// Moves and sizes a dialog's controls when the dialog grows or moves to a monitor with another DPI.

class CDialogLayout
{
public:
    // How far the edges of a control move when the dialog grows, in percent of its additional width and height
    struct ANCHOR { int id, left, top, right, bottom; };    // the last one, with id 0, is for all other controls

    // The dialog's size when this is called is also its smallest size.
    void Init(CDialog* pDlg, const ANCHOR* pAnchors, int dpi)
    {
        CRect rect;
        m_pDlg = pDlg;
        m_pAnchors = pAnchors;
        m_dpi = dpi;
        pDlg->GetWindowRect(&rect);
        m_window = rect.Size();
        pDlg->GetClientRect(&rect);
        m_client = rect.Size();
        for (CWnd* pChild = pDlg->GetWindow(GW_CHILD); pChild; pChild = pChild->GetNextWindow()) {
            CONTROL control = { pChild->m_hWnd };
            pChild->GetWindowRect(&control.rect);
            pDlg->ScreenToClient(&control.rect);
            m_controls.Add(control);
        }
    }

    void Apply(int dpi)
    {
        if (!m_pDlg || m_pDlg->IsIconic())
            return;
        CRect client;
        m_pDlg->GetClientRect(&client);
        int dx = max(0, client.right - MulDiv(m_client.cx, dpi, m_dpi));
        int dy = max(0, client.bottom - MulDiv(m_client.cy, dpi, m_dpi));

        for (INT_PTR i = 0; i < m_controls.GetSize(); ++i) {
            HWND hwnd = m_controls[i].hwnd;
            CRect rect = m_controls[i].rect;
            const ANCHOR* pAnchor = m_pAnchors;
            while (pAnchor->id && pAnchor->id != ::GetDlgCtrlID(hwnd))
                ++pAnchor;
            rect.left = MulDiv(rect.left, dpi, m_dpi) + dx * pAnchor->left / 100;
            rect.top = MulDiv(rect.top, dpi, m_dpi) + dy * pAnchor->top / 100;
            rect.right = MulDiv(rect.right, dpi, m_dpi) + dx * pAnchor->right / 100;
            rect.bottom = MulDiv(rect.bottom, dpi, m_dpi) + dy * pAnchor->bottom / 100;
            ::SetWindowPos(hwnd, NULL, rect.left, rect.top, rect.Width(), rect.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
        }
        m_pDlg->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }

    void GetMinSize(int dpi, POINT& size) const
    {
        if (m_pDlg) {
            size.x = MulDiv(m_window.cx, dpi, m_dpi);
            size.y = MulDiv(m_window.cy, dpi, m_dpi);
        }
    }

private:
    struct CONTROL { HWND hwnd; CRect rect; };

    CDialog* m_pDlg = NULL;
    const ANCHOR* m_pAnchors = NULL;
    int m_dpi = 96;
    CSize m_window, m_client;
    CArray<CONTROL> m_controls;
};
