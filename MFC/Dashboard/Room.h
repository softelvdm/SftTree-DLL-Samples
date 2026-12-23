/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#pragma once

// A room and its thermostat. The temperatures are made up: they follow the target and the mode.

#define HISTORY         120             // seconds the charts show
#define TARGET_MIN      60              // degrees Fahrenheit
#define TARGET_MAX      80
#define BOOST_SECONDS   30

enum { MODE_AUTO, MODE_HEAT, MODE_COOL, MODE_OFF, MODES };
enum { STATUS_IDLE, STATUS_HEATING, STATUS_COOLING, STATUS_OFF };

class CRoom
{
public:
    LPCTSTR m_lpszName = NULL;
    int m_target = 70;
    int m_mode = MODE_AUTO;
    int m_status = STATUS_IDLE;
    int m_boost = 0;                    // seconds left
    double m_temperature = 70;
    double m_history[HISTORY];          // the last one is the current temperature
    BOOL m_fNight = FALSE;              // lower the temperature at night
    int m_nightFrom = 22, m_nightTo = 6;
    CString m_strNotes;

    void Init(LPCTSTR lpszName, int target, int mode, double temperature);
    void NextSecond();
};
