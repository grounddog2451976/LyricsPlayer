
// LyricsPlayer.h: Hauptheaderdatei für die PROJECT_NAME-Anwendung
//

#pragma once

#ifndef __AFXWIN_H__
	#error "'stdafx.h' vor dieser Datei für PCH einschließen"
#endif

#include "resource.h"		// Hauptsymbole


// CLyricsPlayerApp:
// Siehe LyricsPlayer.cpp für die Implementierung dieser Klasse
//

class CLyricsPlayerApp : public CWinApp
{
public:
	CLyricsPlayerApp();

// Überschreibungen
public:
	virtual BOOL InitInstance();

// Implementierung

	DECLARE_MESSAGE_MAP()
};

extern CLyricsPlayerApp theApp;