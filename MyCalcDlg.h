#pragma once

#include "targetver.h"
#include <afxwin.h>
#include <afxdialogex.h>
#include <vector>
#include "resource.h"
#include "MathEngine.h"

enum KeyId {
	K_NONE = -1,
	K_SHIFT, K_ALPHA, K_MODE, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_DEL, K_ON,
	K_SD, K_DC, K_PI, K_LP, K_RP, K_PERCENT,
	K_INV, K_LOG, K_LN, K_SIN, K_COS, K_TAN,
	K_SQRT, K_SQR, K_POW, K_DIV, K_MUL, K_SUB,
	K_EXP10, K_7, K_8, K_9, K_ADD, K_NEG,
	K_FACT, K_4, K_5, K_6, K_MP, K_MM,
	K_ABS, K_1, K_2, K_3, K_MR, K_MC,
	K_0, K_DOT, K_ANS, K_EQ,
	K_SINH, K_COSH, K_TANH, K_NPR, K_NCR, K_RAND
};

struct KeyDef {
	int id;
	int row;
	int col;
	int colspan;
};

extern const KeyDef kKeys[];

class CMyCalcDlg : public CDialogEx {
public:
	CMyCalcDlg(CWnd* pParent = nullptr);
	enum { IDD = IDD_MYCALC_DIALOG };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnPaint();
	virtual BOOL OnEraseBkgnd(CDC* pDC);
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnMouseLeave();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
	DECLARE_MESSAGE_MAP()

private:
	calc::CalcContext m_ctx;
	calc::Engine m_eng;
	std::wstring m_expr;
	int m_cursor = 0;
	double m_result = 0.0;
	bool m_hasResult = false;
	bool m_resultShown = false;
	bool m_sci = false;
	bool m_frac = false;
	bool m_shift = false;
	bool m_alpha = false;
	bool m_cursorOn = true;
	int m_hot = -1;
	int m_pressed = -1;
	std::wstring m_err;
	std::vector<std::wstring> m_history;
	int m_histIndex = -1;
	bool m_browsing = false;
	std::wstring m_draft;
	double m_dpi = 96.0;
	bool m_tracking = false;

	CFont m_fontBrand;
	CFont m_fontModel;
	CFont m_fontKeyMain;
	CFont m_fontKeyShift;
	CFont m_fontKeyBig;
	CFont m_fontLcdExpr;
	CFont m_fontLcdRes;
	CFont m_fontLcdInd;

	int S(int v) const { return MulDiv(v, (int)m_dpi, 96); }
	CRect S(const CRect& r) const;
	CRect KeyRect(const KeyDef& k) const;
	int KeyAt(const CPoint& pt) const;
	void DrawBody(CDC& dc);
	void DrawLcd(CDC& dc);
	void DrawKey(CDC& dc, const KeyDef& k);
	void DrawReplay(CDC& dc, const CRect& r);
	void FillV(CDC& dc, const CRect& r, COLORREF top, COLORREF bottom);
	void OnKey(int id);
	void InsertText(const std::wstring& t);
	void Backspace();
	void ClearEntry();
	void Evaluate();
	void ApplyUnary(const std::wstring& suffix, int op);
	void MemAddSub(bool add);
	void MoveCursor(int d);
	void MoveRight();
	void HistoryUp();
	void HistoryDown();
	std::wstring DisplayExpr() const;
	std::wstring MainLabel(int id) const;
	std::wstring ShiftLabel(int id) const;
	bool IsNavy(int id) const;
	bool IsRed(int id) const;
	bool IsBlue(int id) const;
	bool IsMem(int id) const;
	bool IsBigLabel(int id) const;
};
