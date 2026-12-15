// stdafx.h: Includedatei für Standardsystem-Includedateien
// oder häufig verwendete projektspezifische Includedateien,
// die nur in unregelmäßigen Abständen geändert werden.

#pragma once

#ifndef VC_EXTRALEAN
#define VC_EXTRALEAN            // Selten verwendete Komponenten aus Windows-Headern ausschließen
#endif

#include "targetver.h"

#define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS      // Einige CString-Konstruktoren sind explizit
#define _AFX_ALL_WARNINGS                       // Deaktiviert das Ausblenden einiger häufiger Warnungen

// MFC-Kern- und Standardkomponenten
#include <afxwin.h>
#include <afxext.h>

#include <afxdisp.h>

#ifndef _AFX_NO_OLE_SUPPORT
#include <afxdtctl.h>           // MFC-Unterstützung für allgemeine Steuerelemente von Internet Explorer 4
#endif
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>             // MFC-Unterstützung für allgemeine Windows-Steuerelemente
#endif

#include <afxcontrolbars.h>     // MFC-Unterstützung für Menüband- und Steuerleisten (inkl. CMFCButton)
#include <afxdlgs.h>            // CFolderPickerDialog
#include <afxmt.h>              // MFC Multithreading-Synchronisation (CEvent)

// C++ Standardbibliothek & Dateisystem (VS 2015)
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <fstream>
#include <regex>
#include <cmath>
#include <experimental/filesystem>
namespace fs = std::experimental::filesystem;

// Windows-APIs: GDI+, Themes, WinHTTP & SQLite
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

#include <uxtheme.h>
#pragma comment(lib, "uxtheme.lib")

#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")

#include "sqlite3.h"



// Common Controls v6 Manifest für moderne Steuerelemente
#ifdef _UNICODE
#if defined _M_IX86
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='x86' publicKeyToken='6595b64144ccf1df' language='*'\"")
#elif defined _M_X64
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")
#else
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif
#endif
