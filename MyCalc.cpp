#include "MyCalc.h"
#include "MyCalcDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CMyCalcApp, CWinApp)
END_MESSAGE_MAP()

CMyCalcApp::CMyCalcApp()
{
}

CMyCalcApp theApp;

BOOL CMyCalcApp::InitInstance()
{
	CWinApp::InitInstance();

	CMyCalcDlg dlg;
	m_pMainWnd = &dlg;
	dlg.DoModal();

	return FALSE;
}
