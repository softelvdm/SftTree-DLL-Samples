/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions (including VB)
#include <afxole.h>
#include <afxcmn.h>

#include <gdiplus.h>


#pragma warning(disable : 4192)

#import <wmp.dll> rename_namespace("WMPNameSpace") exclude("ULONG_PTR", "IUPnPService_IWMPUPnPBinaryControlDual")
#import <shdocvw.dll> rename_namespace("WebBrowserNameSpace") rename("FindText","shdocvwFindText") \
                                exclude("ULONG_PTR", "IUPnPService_IWMPUPnPBinaryControlDual")

#pragma warning(disable : 4192)

using namespace WMPNameSpace;
using namespace WebBrowserNameSpace;


#include "Resource.h"

#include "SftTree.h"                     /* SftTree/DLL Header File */
#include "SftDarkMode.h"                 // Dark mode support

#include "IEDialog.h"
#include "WMPDialog.h"
#include "SimpleDialog.h"