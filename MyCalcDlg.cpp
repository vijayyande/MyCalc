#include "MyCalcDlg.h"
#include <algorithm>
#include <windowsx.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

static inline int ClampByte(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }
static inline COLORREF BlendC(COLORREF a, COLORREF b, int pa) {
	int r = (GetRValue(a) * pa + GetRValue(b) * (100 - pa)) / 100;
	int g = (GetGValue(a) * pa + GetGValue(b) * (100 - pa)) / 100;
	int bl = (GetBValue(a) * pa + GetBValue(b) * (100 - pa)) / 100;
	return RGB(r, g, bl);
}
static inline COLORREF Lighten(COLORREF c, int amt) {
	return RGB(ClampByte(GetRValue(c) + amt), ClampByte(GetGValue(c) + amt), ClampByte(GetBValue(c) + amt));
}
static inline COLORREF Darken(COLORREF c, int amt) {
	return RGB(ClampByte(GetRValue(c) - amt), ClampByte(GetGValue(c) - amt), ClampByte(GetBValue(c) - amt));
}

static const COLORREF BODY_TOP = RGB(74, 78, 86);
static const COLORREF BODY_BOT = RGB(46, 50, 56);
static const COLORREF BODY_BRD = RGB(28, 30, 34);
static const COLORREF BEZEL_FILL = RGB(40, 44, 50);
static const COLORREF BEZEL_BRD = RGB(24, 26, 30);
static const COLORREF LCD_TOP = RGB(182, 197, 126);
static const COLORREF LCD_BOT = RGB(207, 216, 158);
static const COLORREF LCD_BRD = RGB(130, 146, 92);
static const COLORREF LCD_TXT = RGB(32, 44, 28);
static const COLORREF KEY_GRAY_T = RGB(246, 246, 246);
static const COLORREF KEY_GRAY_B = RGB(212, 212, 212);
static const COLORREF KEY_GRAY_BRD = RGB(150, 150, 150);
static const COLORREF KEY_NAVY_T = RGB(64, 86, 130);
static const COLORREF KEY_NAVY_B = RGB(42, 58, 96);
static const COLORREF KEY_NAVY_BRD = RGB(26, 36, 60);
static const COLORREF KEY_RED_T = RGB(208, 80, 66);
static const COLORREF KEY_RED_B = RGB(162, 52, 42);
static const COLORREF KEY_RED_BRD = RGB(118, 34, 28);
static const COLORREF KEY_BLUE_T = RGB(56, 114, 186);
static const COLORREF KEY_BLUE_B = RGB(36, 84, 150);
static const COLORREF KEY_BLUE_BRD = RGB(24, 56, 102);
static const COLORREF KEY_MEM_T = RGB(214, 214, 214);
static const COLORREF KEY_MEM_B = RGB(184, 184, 184);
static const COLORREF KEY_TEXT = RGB(22, 40, 74);
static const COLORREF KEY_TEXT_BLUE = RGB(26, 56, 122);
static const COLORREF SHIFT_TXT = RGB(255, 202, 0);
static const COLORREF ALPHA_TXT = RGB(255, 120, 110);
static const COLORREF WHITE_TXT = RGB(250, 250, 250);
static const COLORREF REPLAY_T = RGB(104, 108, 116);
static const COLORREF REPLAY_B = RGB(78, 82, 90);
static const COLORREF REPLAY_BRD = RGB(54, 58, 64);
static const COLORREF REPLAY_ARROW = RGB(42, 44, 48);

const KeyDef kKeys[] = {
	{ K_SHIFT, 0, 0, 1 }, { K_ALPHA, 0, 1, 1 }, { K_MODE, 0, 2, 1 }, { K_UP, 0, 3, 2 }, { K_ON, 0, 5, 1 },
	{ K_SD, 1, 0, 1 }, { K_DC, 1, 1, 1 }, { K_PI, 1, 2, 1 }, { K_LP, 1, 3, 1 }, { K_RP, 1, 4, 1 }, { K_PERCENT, 1, 5, 1 },
	{ K_INV, 2, 0, 1 }, { K_LOG, 2, 1, 1 }, { K_LN, 2, 2, 1 }, { K_SIN, 2, 3, 1 }, { K_COS, 2, 4, 1 }, { K_TAN, 2, 5, 1 },
	{ K_SQRT, 3, 0, 1 }, { K_SQR, 3, 1, 1 }, { K_POW, 3, 2, 1 }, { K_DIV, 3, 3, 1 }, { K_MUL, 3, 4, 1 }, { K_SUB, 3, 5, 1 },
	{ K_EXP10, 4, 0, 1 }, { K_7, 4, 1, 1 }, { K_8, 4, 2, 1 }, { K_9, 4, 3, 1 }, { K_ADD, 4, 4, 1 }, { K_NEG, 4, 5, 1 },
	{ K_FACT, 5, 0, 1 }, { K_4, 5, 1, 1 }, { K_5, 5, 2, 1 }, { K_6, 5, 3, 1 }, { K_MP, 5, 4, 1 }, { K_MM, 5, 5, 1 },
	{ K_ABS, 6, 0, 1 }, { K_1, 6, 1, 1 }, { K_2, 6, 2, 1 }, { K_3, 6, 3, 1 }, { K_MR, 6, 4, 1 }, { K_MC, 6, 5, 1 },
	{ K_0, 7, 0, 2 }, { K_DOT, 7, 2, 1 }, { K_DEL, 7, 3, 1 }, { K_EQ, 7, 4, 2 },
	{ K_SINH, 8, 0, 1 }, { K_COSH, 8, 1, 1 }, { K_TANH, 8, 2, 1 }, { K_NPR, 8, 3, 1 }, { K_NCR, 8, 4, 1 }, { K_RAND, 8, 5, 1 },
};

static const KeyDef kReplay = { K_UP, 0, 3, 2 };

static bool IsDigitKey(int id) {
	return id == K_0 || id == K_1 || id == K_2 || id == K_3 || id == K_4 ||
		id == K_5 || id == K_6 || id == K_7 || id == K_8 || id == K_9;
}

BEGIN_MESSAGE_MAP(CMyCalcDlg, CDialogEx)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSELEAVE()
	ON_WM_TIMER()
	ON_WM_RBUTTONUP()
END_MESSAGE_MAP()

CMyCalcDlg::CMyCalcDlg(CWnd* pParent)
	: CDialogEx(IDD_MYCALC_DIALOG, pParent)
{
}

void CMyCalcDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

static void MakeFont(CFont& f, int height, int weight, BOOL italic, const wchar_t* face)
{
	LOGFONT lf;
	memset(&lf, 0, sizeof(lf));
	lf.lfHeight = height;
	lf.lfWeight = weight;
	lf.lfItalic = italic;
	lf.lfCharSet = DEFAULT_CHARSET;
	lf.lfOutPrecision = OUT_DEFAULT_PRECIS;
	lf.lfClipPrecision = CLIP_DEFAULT_PRECIS;
	lf.lfQuality = CLEARTYPE_QUALITY;
	lf.lfPitchAndFamily = DEFAULT_PITCH | FF_DONTCARE;
	wcscpy_s(lf.lfFaceName, face);
	f.CreateFontIndirect(&lf);
}

BOOL CMyCalcDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	m_dpi = (double)GetDpiForWindow(m_hWnd);
	if (m_dpi < 72.0) m_dpi = 96.0;

	MakeFont(m_fontBrand, -S(21), FW_BOLD, TRUE, L"Arial");
	MakeFont(m_fontModel, -S(12), FW_NORMAL, FALSE, L"Segoe UI");
	MakeFont(m_fontKeyMain, -S(12), FW_BOLD, FALSE, L"Segoe UI");
	MakeFont(m_fontKeyShift, -S(8), FW_BOLD, FALSE, L"Segoe UI");
	MakeFont(m_fontKeyBig, -S(14), FW_BOLD, FALSE, L"Segoe UI");
	MakeFont(m_fontLcdExpr, -S(15), FW_NORMAL, FALSE, L"Consolas");
	MakeFont(m_fontLcdRes, -S(21), FW_BOLD, FALSE, L"Consolas");
	MakeFont(m_fontLcdInd, -S(9), FW_BOLD, FALSE, L"Consolas");

	int w = S(360), h = S(636);
	int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
	SetWindowPos(nullptr, (sw - w) / 2, (sh - h) / 2, w, h, SWP_NOZORDER);

	SetTimer(1, 350, nullptr);
	return TRUE;
}

BOOL CMyCalcDlg::OnEraseBkgnd(CDC* pDC)
{
	return TRUE;
}

void CMyCalcDlg::OnPaint()
{
	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);

	CDC mem;
	mem.CreateCompatibleDC(&dc);
	CBitmap bmp;
	bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
	CBitmap* old = mem.SelectObject(&bmp);

	DrawBody(mem);
	DrawLcd(mem);
	for (const KeyDef& k : kKeys) {
		if (k.id != K_UP) DrawKey(mem, k);
	}
	DrawReplay(mem, KeyRect(kReplay));

	dc.BitBlt(0, 0, rc.Width(), rc.Height(), &mem, 0, 0, SRCCOPY);
	mem.SelectObject(old);
}

CRect CMyCalcDlg::S(const CRect& r) const
{
	return CRect(S(r.left), S(r.top), S(r.right), S(r.bottom));
}

void CMyCalcDlg::FillV(CDC& dc, const CRect& r, COLORREF top, COLORREF bottom)
{
	if (r.IsRectEmpty()) return;
	int h = r.Height();
	for (int y = r.top; y < r.bottom; ++y) {
		int p = h > 1 ? (y - r.top) * 100 / (h - 1) : 0;
		dc.FillSolidRect(r.left, y, r.Width(), 1, BlendC(top, bottom, 100 - p));
	}
}

void CMyCalcDlg::DrawBody(CDC& dc)
{
	CRect rc;
	GetClientRect(&rc);
	FillV(dc, rc, BODY_TOP, BODY_BOT);

	CPen border(PS_SOLID, 1, BODY_BRD);
	dc.SelectObject(&border);
	dc.SelectStockObject(NULL_BRUSH);
	dc.Rectangle(rc.left, rc.top, rc.right - 1, rc.bottom - 1);

	dc.SetBkMode(TRANSPARENT);

	dc.SelectObject(&m_fontBrand);
	dc.SetTextColor(RGB(150, 184, 240));
	CRect br = S(CRect(20, 10, 220, 34));
	dc.DrawText(L"MyCalc", &br, DT_LEFT | DT_TOP | DT_SINGLELINE);

	dc.SelectObject(&m_fontModel);
	dc.SetTextColor(RGB(212, 217, 226));
	CRect mr = S(CRect(190, 15, 344, 32));
	dc.DrawText(L"SCIENTIFIC", &mr, DT_RIGHT | DT_TOP | DT_SINGLELINE);

	CRect bez = S(CRect(14, 36, 346, 132));
	dc.FillSolidRect(bez, BEZEL_FILL);
	CPen be(PS_SOLID, 1, BEZEL_BRD);
	dc.SelectObject(&be);
	dc.SelectStockObject(NULL_BRUSH);
	dc.Rectangle(bez.left, bez.top, bez.right - 1, bez.bottom - 1);
	CPen hl(PS_SOLID, 1, RGB(96, 102, 110));
	dc.SelectObject(&hl);
	dc.MoveTo(bez.left + 1, bez.top + 1);
	dc.LineTo(bez.right - 2, bez.top + 1);
}

void CMyCalcDlg::DrawLcd(CDC& dc)
{
	CRect s = S(CRect(19, 41, 341, 127));
	FillV(dc, s, LCD_TOP, LCD_BOT);

	CPen fr(PS_SOLID, 1, LCD_BRD);
	dc.SelectObject(&fr);
	dc.SelectStockObject(NULL_BRUSH);
	dc.Rectangle(s.left, s.top, s.right - 1, s.bottom - 1);
	CPen hi(PS_SOLID, 1, RGB(226, 234, 196));
	dc.SelectObject(&hi);
	dc.MoveTo(s.left + 1, s.top + 1);
	dc.LineTo(s.right - 2, s.top + 1);

	dc.SetBkMode(TRANSPARENT);
	dc.SelectObject(&m_fontLcdInd);
	dc.SetTextColor(LCD_TXT);

	std::wstring ind;
	if (m_shift) ind += L"S ";
	if (m_alpha) ind += L"A ";
	switch (m_ctx.angle) {
		case calc::AngleMode::Deg: ind += L"D "; break;
		case calc::AngleMode::Rad: ind += L"R "; break;
		default: ind += L"G "; break;
	}
	if (m_ctx.memory != 0.0) ind += L"M ";
	if (m_sci) ind += L"Sci";
	dc.TextOutW(s.left + S(5), s.top + S(3), ind.c_str(), (int)ind.size());

	CRect er(s.left + S(4), s.top + S(16), s.right - S(4), s.bottom - S(26));
	dc.SelectObject(&m_fontLcdExpr);
	CSize cs = dc.GetTextExtent(L"M");
	int cw = cs.cx;
	int ch = cs.cy;
	std::wstring d = DisplayExpr();
	int vis = er.Width() / cw;
	if (vis < 1) vis = 1;
	int scroll = m_cursor - vis + 1;
	if (scroll < 0) scroll = 0;
	int start = (scroll < (int)d.size()) ? scroll : (int)d.size();
	std::wstring shown = d.substr(start);
	dc.TextOutW(er.left, er.top, shown.c_str(), (int)shown.size());

	if (m_cursorOn && !m_expr.empty()) {
		int cx = er.left + (m_cursor - start) * cw;
		CRect caret(cx, er.top, cx + cw, er.top + ch);
		dc.FillSolidRect(caret, LCD_TXT);
	}

	CRect rr(s.left + S(4), s.bottom - S(24), s.right - S(4), s.bottom - S(2));
	std::wstring rs;
	if (m_hasResult) {
		if (m_frac) {
			rs = m_eng.FormatFraction(m_result);
			if (rs.empty()) rs = m_eng.FormatResult(m_result, false);
		} else {
			rs = m_eng.FormatResult(m_result, m_sci);
		}
	} else if (!m_err.empty()) {
		rs = m_err;
	}
	if (!rs.empty()) {
		dc.SelectObject(&m_fontLcdRes);
		dc.SetTextColor(LCD_TXT);
		dc.DrawText(rs.c_str(), (int)rs.size(), &rr, DT_RIGHT | DT_SINGLELINE | DT_VCENTER);
	}
}

CRect CMyCalcDlg::KeyRect(const KeyDef& k) const
{
	int x = S(16) + k.col * S(56);
	int y, h;
	if (k.row == 0) {
		y = S(144);
		h = S(32);
	} else {
		y = S(184) + (k.row - 1) * S(56);
		h = S(44);
	}
	int w = k.colspan * S(48) + (k.colspan - 1) * S(8);
	return CRect(x, y, x + w, y + h);
}

int CMyCalcDlg::KeyAt(const CPoint& pt) const
{
	for (const KeyDef& k : kKeys) {
		CRect r = KeyRect(k);
		if (!r.PtInRect(pt)) continue;
		if (k.id == K_UP) {
			CRect mid(r.left + r.Width() * 2 / 5, r.top + r.Height() / 4,
				r.left + r.Width() * 3 / 5, r.bottom - r.Height() / 4);
			if (mid.PtInRect(pt)) return K_OK;
			if (pt.y < mid.top) return K_UP;
			if (pt.y > mid.bottom) return K_DOWN;
			if (pt.x < mid.left) return K_LEFT;
			return K_RIGHT;
		}
		return k.id;
	}
	return K_NONE;
}

bool CMyCalcDlg::IsNavy(int id) const
{
	return id == K_SHIFT || id == K_ALPHA || id == K_MODE;
}
bool CMyCalcDlg::IsRed(int id) const
{
	return id == K_ON;
}
bool CMyCalcDlg::IsBlue(int id) const
{
	return id == K_EQ;
}
bool CMyCalcDlg::IsMem(int id) const
{
	return id == K_MP || id == K_MM || id == K_MR || id == K_MC;
}
bool CMyCalcDlg::IsBigLabel(int id) const
{
	return IsDigitKey(id) || id == K_DOT || id == K_ADD || id == K_SUB ||
		id == K_MUL || id == K_DIV || id == K_EQ || id == K_PERCENT;
}

std::wstring CMyCalcDlg::MainLabel(int id) const
{
	switch (id) {
		case K_SHIFT: return L"SHIFT";
		case K_ALPHA: return L"ALPHA";
		case K_MODE: return L"MODE";
		case K_ON: return L"ON";
		case K_DEL: return L"DEL";
		case K_SD: return L"S\u2194D";
		case K_DC: return L"d/c";
		case K_PI: return L"\x03C0";
		case K_LP: return L"(";
		case K_RP: return L")";
		case K_PERCENT: return L"%";
		case K_INV: return L"x\u207B\u00B9";
		case K_LOG: return L"log";
		case K_LN: return L"ln";
		case K_SIN: return L"sin";
		case K_COS: return L"cos";
		case K_TAN: return L"tan";
		case K_SQRT: return L"\x221A";
		case K_SQR: return L"x\u00B2";
		case K_POW: return L"x\u02B8";
		case K_DIV: return L"\x00F7";
		case K_MUL: return L"\x00D7";
		case K_SUB: return L"\x2212";
		case K_ADD: return L"+";
		case K_EXP10: return L"EXP";
		case K_NEG: return L"(\x2212)";
		case K_FACT: return L"x!";
		case K_MP: return L"M+";
		case K_MM: return L"M\u2212";
		case K_MR: return L"MR";
		case K_MC: return L"MC";
		case K_ABS: return L"|x|";
		case K_DOT: return L".";
		case K_EQ: return L"=";
		case K_0: return L"0";
		case K_1: return L"1";
		case K_2: return L"2";
		case K_3: return L"3";
		case K_4: return L"4";
		case K_5: return L"5";
		case K_6: return L"6";
		case K_7: return L"7";
		case K_8: return L"8";
		case K_9: return L"9";
		case K_SINH: return L"sinh";
		case K_COSH: return L"cosh";
		case K_TANH: return L"tanh";
		case K_NPR: return L"nPr";
		case K_NCR: return L"nCr";
		case K_RAND: return L"RAN#";
	}
	return L"";
}

std::wstring CMyCalcDlg::ShiftLabel(int id) const
{
	switch (id) {
		case K_LOG: return L"10\u02E3";
		case K_LN: return L"e\u02E3";
		case K_SIN: return L"sin\u207B\u00B9";
		case K_COS: return L"cos\u207B\u00B9";
		case K_TAN: return L"tan\u207B\u00B9";
		case K_SQRT: return L"3\x221A";
		case K_POW: return L"x\x221A";
		case K_EXP10: return L"e";
		case K_SINH: return L"asinh";
		case K_COSH: return L"acosh";
		case K_TANH: return L"atanh";
		case K_NPR: return L"mod";
		case K_NCR: return L"gcd";
		case K_RAND: return L"lcm";
	}
	return L"";
}

void CMyCalcDlg::DrawKey(CDC& dc, const KeyDef& k)
{
	CRect r = KeyRect(k);
	bool down = (m_pressed == k.id);
	bool hot = (m_hot == k.id) && (m_pressed == K_NONE);

	COLORREF t, b, bd;
	if (IsNavy(k.id)) { t = KEY_NAVY_T; b = KEY_NAVY_B; bd = KEY_NAVY_BRD; }
	else if (IsRed(k.id)) { t = KEY_RED_T; b = KEY_RED_B; bd = KEY_RED_BRD; }
	else if (IsBlue(k.id)) { t = KEY_BLUE_T; b = KEY_BLUE_B; bd = KEY_BLUE_BRD; }
	else if (IsMem(k.id)) { t = KEY_MEM_T; b = KEY_MEM_B; bd = KEY_GRAY_BRD; }
	else { t = KEY_GRAY_T; b = KEY_GRAY_B; bd = KEY_GRAY_BRD; }

	if (down) { t = Darken(t, 55); b = Darken(b, 55); }
	else if (hot) { t = Lighten(t, 14); b = Lighten(b, 14); }

	CRgn rgn;
	rgn.CreateRoundRectRgn(r.left, r.top, r.right + 1, r.bottom + 1, S(8), S(8));
	int sav = dc.SaveDC();
	dc.SelectClipRgn(&rgn);
	FillV(dc, r, t, b);
	if (!down) {
		CRect gl = r;
		gl.bottom = r.top + r.Height() * 2 / 5;
		FillV(dc, gl, BlendC(t, RGB(255, 255, 255), 62), t);
	}
	dc.SelectClipRgn(nullptr);
	dc.RestoreDC(sav);

	CPen pen(PS_SOLID, 1, bd);
	dc.SelectObject(&pen);
	dc.SelectStockObject(NULL_BRUSH);
	dc.RoundRect(r.left, r.top, r.right - 1, r.bottom - 1, S(8), S(8));

	dc.SetBkMode(TRANSPARENT);
	std::wstring shift = ShiftLabel(k.id);
	std::wstring main = MainLabel(k.id);

	if (!shift.empty()) {
		dc.SelectObject(&m_fontKeyShift);
		dc.SetTextColor(SHIFT_TXT);
		dc.TextOutW(r.left + S(4), r.top + S(2), shift.c_str(), (int)shift.size());
	}

	dc.SelectObject(IsBigLabel(k.id) ? &m_fontKeyBig : &m_fontKeyMain);
	if (IsNavy(k.id) && k.id == K_SHIFT) dc.SetTextColor(SHIFT_TXT);
	else if (IsNavy(k.id) && k.id == K_ALPHA) dc.SetTextColor(ALPHA_TXT);
	else if (IsNavy(k.id) || IsRed(k.id) || IsBlue(k.id)) dc.SetTextColor(WHITE_TXT);
	else if (IsMem(k.id)) dc.SetTextColor(KEY_TEXT_BLUE);
	else dc.SetTextColor(KEY_TEXT);

	if (!main.empty()) {
		CSize ms = dc.GetTextExtent(main.c_str(), (int)main.size());
		int ly = r.top + (r.Height() - ms.cy) / 2;
		if (!shift.empty()) ly += S(2);
		dc.TextOutW(r.left + (r.Width() - ms.cx) / 2, ly, main.c_str(), (int)main.size());
	}
}

void CMyCalcDlg::DrawReplay(CDC& dc, const CRect& r)
{
	bool hot = (m_hot == K_UP || m_hot == K_DOWN || m_hot == K_LEFT || m_hot == K_RIGHT || m_hot == K_OK) && (m_pressed == K_NONE);
	bool down = (m_pressed == K_UP || m_pressed == K_DOWN || m_pressed == K_LEFT || m_pressed == K_RIGHT || m_pressed == K_OK);
	COLORREF t = REPLAY_T, b = REPLAY_B;
	if (down) { t = Darken(t, 50); b = Darken(b, 50); }
	else if (hot) { t = Lighten(t, 12); b = Lighten(b, 12); }

	CRgn rgn;
	rgn.CreateRoundRectRgn(r.left, r.top, r.right + 1, r.bottom + 1, S(10), S(10));
	int sav = dc.SaveDC();
	dc.SelectClipRgn(&rgn);
	FillV(dc, r, t, b);
	dc.SelectClipRgn(nullptr);
	dc.RestoreDC(sav);

	CPen pen(PS_SOLID, 1, REPLAY_BRD);
	dc.SelectObject(&pen);
	dc.SelectStockObject(NULL_BRUSH);
	dc.RoundRect(r.left, r.top, r.right - 1, r.bottom - 1, S(10), S(10));

	int cx = r.CenterPoint().x;
	int cy = r.CenterPoint().y;

	auto tri = [&](POINT* pts, bool active) {
		COLORREF c = active ? RGB(238, 238, 238) : REPLAY_ARROW;
		CBrush br(c);
		CPen pn(PS_SOLID, 1, c);
		CBrush* ob = dc.SelectObject(&br);
		dc.SelectObject(&pn);
		dc.Polygon(pts, 3);
		dc.SelectObject(ob);
	};

	int uy = r.top + S(6);
	POINT up[3] = { { cx - S(6), uy }, { cx + S(6), uy }, { cx, uy + S(7) } };
	tri(up, (m_pressed == K_UP) || (m_hot == K_UP && m_pressed == K_NONE));

	int dy = r.bottom - S(6);
	POINT dn[3] = { { cx - S(6), dy }, { cx + S(6), dy }, { cx, dy - S(7) } };
	tri(dn, (m_pressed == K_DOWN) || (m_hot == K_DOWN && m_pressed == K_NONE));

	int lx = r.left + S(5);
	POINT lf[3] = { { lx, cy }, { lx + S(7), cy - S(6) }, { lx + S(7), cy + S(6) } };
	tri(lf, (m_pressed == K_LEFT) || (m_hot == K_LEFT && m_pressed == K_NONE));

	int rx = r.right - S(5);
	POINT rt[3] = { { rx, cy }, { rx - S(7), cy - S(6) }, { rx - S(7), cy + S(6) } };
	tri(rt, (m_pressed == K_RIGHT) || (m_hot == K_RIGHT && m_pressed == K_NONE));

	bool okAct = (m_pressed == K_OK) || (m_hot == K_OK && m_pressed == K_NONE);
	CRect ctr(cx - S(9), cy - S(9), cx + S(9), cy + S(9));
	CBrush okb(okAct ? RGB(210, 210, 210) : RGB(120, 124, 132));
	CPen okp(PS_SOLID, 1, REPLAY_BRD);
	CBrush* ob = dc.SelectObject(&okb);
	dc.SelectObject(&okp);
	dc.Ellipse(ctr);
	dc.SelectObject(ob);
}

std::wstring CMyCalcDlg::DisplayExpr() const
{
	std::wstring s = m_expr;
	for (auto& c : s) {
		if (c == L'*') c = L'\x00D7';
		else if (c == L'/') c = L'\x00F7';
	}
	return s;
}

void CMyCalcDlg::InsertText(const std::wstring& t)
{
	m_shift = false;
	m_alpha = false;

	if (m_resultShown) {
		bool isOp = (t.size() == 1) &&
			(t[0] == L'+' || t[0] == L'-' || t[0] == L'*' || t[0] == L'/' ||
			 t[0] == L'^' || t[0] == L'%' || t[0] == L'!' || t[0] == L',');
		if (isOp) {
			m_expr = L"Ans";
			m_cursor = 3;
		} else {
			m_expr.clear();
			m_cursor = 0;
		}
		m_hasResult = false;
		m_resultShown = false;
		m_browsing = false;
		m_histIndex = -1;
	} else if (m_browsing) {
		m_browsing = false;
		m_histIndex = -1;
	}

	m_expr.insert(m_cursor, t);
	m_cursor += (int)t.size();
	Invalidate(FALSE);
}

void CMyCalcDlg::Backspace()
{
	if (m_resultShown) {
		m_expr.clear();
		m_cursor = 0;
		m_hasResult = false;
		m_resultShown = false;
	} else if (m_cursor > 0) {
		m_expr.erase(m_cursor - 1, 1);
		--m_cursor;
	}
	Invalidate(FALSE);
}

void CMyCalcDlg::ClearEntry()
{
	if (m_expr.empty()) {
		m_result = 0.0;
		m_hasResult = false;
		m_resultShown = false;
		m_err.clear();
		m_history.clear();
		m_histIndex = -1;
		m_browsing = false;
		m_ctx.memory = 0.0;
	} else {
		m_expr.clear();
		m_cursor = 0;
		m_hasResult = false;
		m_resultShown = false;
		m_err.clear();
	}
	Invalidate(FALSE);
}

void CMyCalcDlg::Evaluate()
{
	if (m_expr.empty()) return;

	std::wstring e = m_expr;
	int o = 0;
	for (wchar_t c : e) { if (c == L'(') ++o; else if (c == L')') --o; }
	for (int i = 0; i < o; ++i) e.push_back(L')');

	double v;
	std::wstring err;
	if (!m_eng.Evaluate(e, m_ctx, v, err)) {
		m_err = err;
		m_hasResult = false;
	} else {
		m_result = v;
		m_hasResult = true;
		m_err.clear();
		m_ctx.ans = v;
		m_history.push_back(m_expr);
	}
	m_cursor = (int)m_expr.size();
	m_resultShown = true;
	m_browsing = false;
	m_histIndex = -1;
	Invalidate(FALSE);
}

void CMyCalcDlg::ApplyUnary(const std::wstring& suffix, int op)
{
	double v;
	std::wstring base;
	if (m_hasResult && m_expr.empty()) {
		v = m_result;
		base = m_eng.FormatResult(v, false);
	} else if (!m_expr.empty()) {
		std::wstring e = m_expr;
		int o = 0;
		for (wchar_t c : e) { if (c == L'(') ++o; else if (c == L')') --o; }
		for (int i = 0; i < o; ++i) e.push_back(L')');
		std::wstring err;
		if (!m_eng.Evaluate(e, m_ctx, v, err)) {
			m_err = err;
			m_hasResult = false;
			m_resultShown = true;
			Invalidate(FALSE);
			return;
		}
		base = m_expr;
		m_resultShown = false;
	} else {
		return;
	}

	bool bad = false;
	if (op == 0) {
		v = v * v;
	} else if (op == 1) {
		if (v == 0.0) bad = true;
		else v = 1.0 / v;
	} else if (op == 2) {
		if (v < 0.0 || v != floor(v) || v > 170.0) bad = true;
		else {
			double r = 1.0;
			for (int k = 2; k <= (int)v; ++k) r *= k;
			v = r;
		}
	}

	if (bad) {
		m_err = L"Math ERROR";
		m_hasResult = false;
		m_resultShown = true;
		Invalidate(FALSE);
		return;
	}

	m_expr = base + suffix;
	m_cursor = (int)m_expr.size();
	m_result = v;
	m_hasResult = true;
	m_resultShown = true;
	m_err.clear();
	Invalidate(FALSE);
}

void CMyCalcDlg::MemAddSub(bool add)
{
	double v;
	if (m_hasResult && m_expr.empty()) {
		v = m_result;
	} else if (!m_expr.empty()) {
		std::wstring e = m_expr;
		int o = 0;
		for (wchar_t c : e) { if (c == L'(') ++o; else if (c == L')') --o; }
		for (int i = 0; i < o; ++i) e.push_back(L')');
		std::wstring err;
		if (!m_eng.Evaluate(e, m_ctx, v, err)) {
			m_err = err;
			m_hasResult = false;
			m_resultShown = true;
			Invalidate(FALSE);
			return;
		}
	} else {
		v = 0.0;
	}

	if (add) m_ctx.memory += v;
	else m_ctx.memory -= v;

	m_result = m_ctx.memory;
	m_hasResult = true;
	m_resultShown = true;
	m_err.clear();
	m_expr.clear();
	m_cursor = 0;
	Invalidate(FALSE);
}

void CMyCalcDlg::MoveCursor(int d)
{
	m_cursor += d;
	if (m_cursor < 0) m_cursor = 0;
	if (m_cursor > (int)m_expr.size()) m_cursor = (int)m_expr.size();
	Invalidate(FALSE);
}

void CMyCalcDlg::MoveRight()
{
	int openIdx = -1;
	int depth = 0;
	for (int i = m_cursor - 1; i >= 0; --i) {
		if (m_expr[i] == L')') ++depth;
		else if (m_expr[i] == L'(') {
			if (depth == 0) { openIdx = i; break; }
			--depth;
		}
	}
	if (openIdx >= 2 && (m_expr.compare(openIdx - 4, 5, L"root(") == 0 ||
		m_expr.compare(openIdx - 3, 4, L"nPr(") == 0 || m_expr.compare(openIdx - 3, 4, L"nCr(") == 0 ||
		m_expr.compare(openIdx - 3, 4, L"mod(") == 0 || m_expr.compare(openIdx - 3, 4, L"gcd(") == 0 ||
		m_expr.compare(openIdx - 3, 4, L"lcm(") == 0)) {
		std::wstring inner = m_expr.substr(openIdx + 1, m_cursor - openIdx - 1);
		if (inner.find(L',') == std::wstring::npos) {
			InsertText(L",");
			return;
		}
	}
	if (m_cursor < (int)m_expr.size()) ++m_cursor;
	Invalidate(FALSE);
}

void CMyCalcDlg::HistoryUp()
{
	if (m_history.empty()) return;
	if (!m_browsing) {
		m_browsing = true;
		m_draft = m_expr;
		m_histIndex = (int)m_history.size() - 1;
	} else if (m_histIndex > 0) {
		--m_histIndex;
	}
	m_expr = m_history[m_histIndex];
	m_cursor = (int)m_expr.size();
	m_hasResult = false;
	m_resultShown = false;
	Invalidate(FALSE);
}

void CMyCalcDlg::HistoryDown()
{
	if (!m_browsing) return;
	if (m_histIndex < (int)m_history.size() - 1) {
		++m_histIndex;
		m_expr = m_history[m_histIndex];
	} else {
		m_browsing = false;
		m_histIndex = -1;
		m_expr = m_draft;
	}
	m_cursor = (int)m_expr.size();
	m_hasResult = false;
	m_resultShown = false;
	Invalidate(FALSE);
}

void CMyCalcDlg::OnKey(int id)
{
	bool sh = m_shift;
	if (id != K_SHIFT && id != K_ALPHA) {
		m_shift = false;
		m_alpha = false;
	}

	switch (id) {
		case K_0: case K_1: case K_2: case K_3: case K_4:
		case K_5: case K_6: case K_7: case K_8: case K_9: {
			static const wchar_t digits[10] = { L'0',L'1',L'2',L'3',L'4',L'5',L'6',L'7',L'8',L'9' };
			int idx = 0;
			switch (id) {
				case K_1: idx = 1; break;
				case K_2: idx = 2; break;
				case K_3: idx = 3; break;
				case K_4: idx = 4; break;
				case K_5: idx = 5; break;
				case K_6: idx = 6; break;
				case K_7: idx = 7; break;
				case K_8: idx = 8; break;
				case K_9: idx = 9; break;
			}
			InsertText(std::wstring(1, digits[idx]));
			break;
		}
		case K_DOT: InsertText(L"."); break;
		case K_LP: InsertText(L"("); break;
		case K_RP: InsertText(L")"); break;
		case K_ADD: InsertText(L"+"); break;
		case K_SUB: InsertText(L"-"); break;
		case K_MUL: InsertText(L"*"); break;
		case K_DIV: InsertText(L"/"); break;
		case K_PERCENT: InsertText(L"%"); break;
		case K_NEG: InsertText(L"-"); break;
		case K_PI: InsertText(L"\x03C0"); break;
		case K_ANS: InsertText(L"Ans"); break;

		case K_SIN: InsertText(sh ? L"asin(" : L"sin("); break;
		case K_COS: InsertText(sh ? L"acos(" : L"cos("); break;
		case K_TAN: InsertText(sh ? L"atan(" : L"tan("); break;
		case K_LOG: InsertText(sh ? L"10^(" : L"log("); break;
		case K_LN: InsertText(sh ? L"e^(" : L"ln("); break;
		case K_SQRT: InsertText(sh ? L"cbrt(" : L"sqrt("); break;
		case K_SQR: ApplyUnary(L"^2", 0); break;
		case K_POW: if (sh) InsertText(L"root("); else InsertText(L"^"); break;
		case K_INV: ApplyUnary(L"^(-1)", 1); break;
		case K_EXP10: InsertText(sh ? L"e" : L"E"); break;
		case K_FACT: ApplyUnary(L"!", 2); break;
		case K_ABS: InsertText(L"abs("); break;

		case K_SINH: InsertText(sh ? L"asinh(" : L"sinh("); break;
		case K_COSH: InsertText(sh ? L"acosh(" : L"cosh("); break;
		case K_TANH: InsertText(sh ? L"atanh(" : L"tanh("); break;
		case K_NPR: InsertText(sh ? L"mod(" : L"nPr("); break;
		case K_NCR: InsertText(sh ? L"gcd(" : L"nCr("); break;
		case K_RAND: InsertText(sh ? L"lcm(" : L"rand()"); break;

		case K_MP: MemAddSub(true); break;
		case K_MM: MemAddSub(false); break;
		case K_MR: InsertText(L"Mem"); break;
		case K_MC: m_ctx.memory = 0.0; Invalidate(FALSE); break;

		case K_SD:
			if (!m_hasResult && !m_expr.empty()) Evaluate();
			if (m_hasResult) m_sci = !m_sci;
			Invalidate(FALSE);
			break;
		case K_DC:
			if (!m_hasResult && !m_expr.empty()) Evaluate();
			if (m_hasResult) m_frac = !m_frac;
			Invalidate(FALSE);
			break;
		case K_MODE:
			m_ctx.angle = (calc::AngleMode)(((int)m_ctx.angle + 1) % 3);
			Invalidate(FALSE);
			break;

		case K_SHIFT:
			m_shift = !m_shift;
			m_alpha = false;
			Invalidate(FALSE);
			break;
		case K_ALPHA:
			m_alpha = !m_alpha;
			m_shift = false;
			Invalidate(FALSE);
			break;

		case K_ON: ClearEntry(); break;
		case K_DEL: Backspace(); break;
		case K_EQ: Evaluate(); break;
		case K_LEFT: MoveCursor(-1); break;
		case K_RIGHT: MoveRight(); break;
		case K_UP: HistoryUp(); break;
		case K_DOWN: HistoryDown(); break;
		case K_OK: InsertText(L"Ans"); break;
	}
}

void CMyCalcDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
	SetFocus();
	int id = KeyAt(point);
	if (id == K_NONE) {
		SendMessage(WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(point.x, point.y));
		return;
	}
	m_pressed = id;
	SetCapture();
	Invalidate(FALSE);
	CDialogEx::OnLButtonDown(nFlags, point);
}

void CMyCalcDlg::OnLButtonDblClk(UINT nFlags, CPoint point)
{
	OnLButtonDown(nFlags, point);
}

void CMyCalcDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (m_pressed != K_NONE) {
		ReleaseCapture();
		int id = KeyAt(point);
		if (id == m_pressed) OnKey(id);
		m_pressed = K_NONE;
		Invalidate(FALSE);
	}
	CDialogEx::OnLButtonUp(nFlags, point);
}

void CMyCalcDlg::OnMouseMove(UINT nFlags, CPoint point)
{
	int id = KeyAt(point);
	if (id != m_hot) {
		m_hot = id;
		Invalidate(FALSE);
	}
	if (!m_tracking) {
		m_tracking = true;
		TRACKMOUSEEVENT tme;
		memset(&tme, 0, sizeof(tme));
		tme.cbSize = sizeof(tme);
		tme.dwFlags = TME_LEAVE;
		tme.hwndTrack = m_hWnd;
		TrackMouseEvent(&tme);
	}
	CDialogEx::OnMouseMove(nFlags, point);
}

void CMyCalcDlg::OnMouseLeave()
{
	m_tracking = false;
	m_hot = K_NONE;
	Invalidate(FALSE);
	CDialogEx::OnMouseLeave();
}

void CMyCalcDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == 1) {
		m_cursorOn = !m_cursorOn;
		CRect s = S(CRect(19, 41, 341, 127));
		InvalidateRect(&s, FALSE);
	}
	CDialogEx::OnTimer(nIDEvent);
}

void CMyCalcDlg::OnRButtonUp(UINT nFlags, CPoint point)
{
	ClientToScreen(&point);
	CMenu menu;
	menu.CreatePopupMenu();
	menu.AppendMenu(MF_STRING, 1, L"Close");
	int cmd = menu.TrackPopupMenu(TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_LEFTALIGN, point.x, point.y, this);
	if (cmd == 1) EndDialog(IDOK);
	CDialogEx::OnRButtonUp(nFlags, point);
}

BOOL CMyCalcDlg::PreTranslateMessage(MSG* pMsg)
{
	if (pMsg->message == WM_KEYDOWN) {
		switch (pMsg->wParam) {
			case VK_RETURN: OnKey(K_EQ); return TRUE;
			case VK_BACK: OnKey(K_DEL); return TRUE;
			case VK_ESCAPE: OnKey(K_ON); return TRUE;
			case VK_LEFT: OnKey(K_LEFT); return TRUE;
			case VK_RIGHT: OnKey(K_RIGHT); return TRUE;
			case VK_UP: OnKey(K_UP); return TRUE;
			case VK_DOWN: OnKey(K_DOWN); return TRUE;
			case VK_F9: OnKey(K_NEG); return TRUE;
			case VK_F5: OnKey(K_SHIFT); return TRUE;
			case VK_F6: OnKey(K_ALPHA); return TRUE;
		}
	} else if (pMsg->message == WM_CHAR) {
		wchar_t ch = (wchar_t)pMsg->wParam;
		if (ch == L'\r' || ch == L'\b' || ch == 0x1B) return TRUE;
		bool sh = m_shift;
		std::wstring t;
		if (ch >= L'0' && ch <= L'9') {
			t = std::wstring(1, ch);
		} else {
			switch (ch) {
				case L'.': t = L"."; break;
				case L'+': t = L"+"; break;
				case L'-': t = L"-"; break;
				case L'*': t = L"*"; break;
				case L'/': t = L"/"; break;
				case L'^': t = L"^"; break;
				case L'(': t = L"("; break;
				case L')': t = L")"; break;
				case L'%': t = L"%"; break;
				case L',': t = L","; break;
				case L'p': case L'P': t = L"\x03C0"; break;
				case L'e': case L'E': t = L"e"; break;
				case L's': case L'S': t = sh ? L"asin(" : L"sin("; break;
				case L'c': case L'C': t = sh ? L"acos(" : L"cos("; break;
				case L't': case L'T': t = sh ? L"atan(" : L"tan("; break;
				case L'l': case L'L': t = L"log("; break;
				case L'n': case L'N': t = L"ln("; break;
				case L'r': case L'R': t = L"sqrt("; break;
				case L'i': case L'I': t = L"1/("; break;
				case L'f': case L'F': t = L"!"; break;
				case L'u': case L'U': t = L"abs("; break;
				case L'a': case L'A': t = L"Ans"; break;
				case L'm': case L'M': t = L"Mem"; break;
				case L'q': case L'Q': t = sh ? L"asinh(" : L"sinh("; break;
				case L'w': case L'W': t = sh ? L"acosh(" : L"cosh("; break;
				case L'x': case L'X': t = sh ? L"atanh(" : L"tanh("; break;
				case L'v': case L'V': t = sh ? L"mod(" : L"nPr("; break;
				case L'b': case L'B': t = sh ? L"gcd(" : L"nCr("; break;
				case L'z': case L'Z': t = sh ? L"lcm(" : L"rand()"; break;
				default: return CDialogEx::PreTranslateMessage(pMsg);
			}
		}
		if (!t.empty()) {
			InsertText(t);
			return TRUE;
		}
	}
	return CDialogEx::PreTranslateMessage(pMsg);
}
