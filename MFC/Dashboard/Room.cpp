/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "stdafx.h"
#include "Room.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

void CRoom::Init(LPCTSTR lpszName, int target, int mode, double temperature)
{
    m_lpszName = lpszName;
    m_target = target;
    m_mode = mode;
    m_temperature = temperature;
    for (int i = 0; i < HISTORY; ++i)
        NextSecond();
}

void CRoom::NextSecond()
{
    int hour = CTime::GetCurrentTime().GetHour();
    BOOL fNight = m_nightFrom < m_nightTo ? hour >= m_nightFrom && hour < m_nightTo : hour >= m_nightFrom || hour < m_nightTo;
    double target = m_target;

    if (m_fNight && fNight)
        target -= 6;

    // heating and cooling start when the temperature is off by more than a degree, and stop when it is right
    double diff = target - m_temperature;
    if (m_boost > 0) {
        --m_boost;
        m_status = STATUS_HEATING;
    } else if (m_mode == MODE_OFF)
        m_status = STATUS_OFF;
    else if (m_mode != MODE_COOL && (diff > 1 || (m_status == STATUS_HEATING && diff > 0)))
        m_status = STATUS_HEATING;
    else if (m_mode != MODE_HEAT && (diff < -1 || (m_status == STATUS_COOLING && diff < 0)))
        m_status = STATUS_COOLING;
    else
        m_status = STATUS_IDLE;

    m_temperature += m_status == STATUS_HEATING ? 0.12 : m_status == STATUS_COOLING ? -0.12 : (55 - m_temperature) * 0.002;
    m_temperature += (rand() % 100 - 50) / 1500.0;
    memmove(m_history, m_history + 1, (HISTORY - 1) * sizeof(m_history[0]));
    m_history[HISTORY - 1] = m_temperature;
}
