#include "MathEngine.h"
#include <cstdlib>
#include <cmath>
#include <algorithm>

namespace calc {

static const double PI = 3.14159265358979323846;
static const double E = 2.71828182845904523536;

static unsigned int s_randState = 12345u;
static double NextRand() {
    s_randState = s_randState * 1664525u + 1013904223u;
    return s_randState * (1.0 / 4294967296.0);
}

static bool IsIntVal(double v) {
    return v >= 0.0 && v <= 1e12 && v == floor(v);
}

static bool PermCount(double n, double k, double& out) {
    if (!IsIntVal(n) || !IsIntVal(k) || k > n) return false;
    long long nn = (long long)n, kk = (long long)k;
    double r = 1.0;
    for (long long i = nn - kk + 1; i <= nn; ++i) r *= (double)i;
    out = r;
    return !(std::isnan(r) || std::isinf(r));
}

static bool CombCount(double n, double k, double& out) {
    if (!IsIntVal(n) || !IsIntVal(k) || k > n) return false;
    long long nn = (long long)n, kk = (long long)k;
    if (kk > nn - kk) kk = nn - kk;
    double r = 1.0;
    for (long long i = 1; i <= kk; ++i)
        r = r * (double)(nn - kk + i) / (double)i;
    out = r;
    return !(std::isnan(r) || std::isinf(r));
}

static long long GCD64(long long a, long long b) {
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b) { long long t = a % b; a = b; b = t; }
    return a;
}

static bool IsDigit(wchar_t c) { return c >= L'0' && c <= L'9'; }
static bool IsIdent(wchar_t c) {
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || c == L'_';
}

static std::wstring ToLower(const std::wstring& s) {
    std::wstring r = s;
    for (size_t i = 0; i < r.size(); ++i)
        if (r[i] >= L'A' && r[i] <= L'Z') r[i] += (L'a' - L'A');
    return r;
}

double Engine::DegToRad(double v) const {
    switch (ctx_->angle) {
        case AngleMode::Deg:  return v * PI / 180.0;
        case AngleMode::Grad: return v * PI / 200.0;
        default:              return v;
    }
}

double Engine::RadToDeg(double v) const {
    switch (ctx_->angle) {
        case AngleMode::Deg:  return v * 180.0 / PI;
        case AngleMode::Grad: return v * 200.0 / PI;
        default:              return v;
    }
}

bool Engine::Tokenize(const std::wstring& e) {
    tokens_.clear();
    size_t i = 0, n = e.size();
    while (i < n) {
        wchar_t c = e[i];

        if (c == L' ' || c == L'\t') { ++i; continue; }

        if (i + 3 <= n && e.compare(i, 3, L"10^") == 0) {
            Token t; t.type = Token::Func; t.name = L"pow10";
            tokens_.push_back(t); i += 3; continue;
        }
        if (i + 2 <= n && e.compare(i, 2, L"e^") == 0) {
            Token t; t.type = Token::Func; t.name = L"epow";
            tokens_.push_back(t); i += 2; continue;
        }

        if (IsIdent(c)) {
            size_t j = i;
            while (j < n && (IsIdent(e[j]) || IsDigit(e[j]))) ++j;
            std::wstring word = ToLower(e.substr(i, j - i));
            Token t;
            t.type = Token::Func;
            bool isVar = false;
            if (word == L"sin") t.name = L"sin";
            else if (word == L"cos") t.name = L"cos";
            else if (word == L"tan") t.name = L"tan";
            else if (word == L"asin") t.name = L"asin";
            else if (word == L"acos") t.name = L"acos";
            else if (word == L"atan") t.name = L"atan";
            else if (word == L"log") t.name = L"log";
            else if (word == L"ln") t.name = L"ln";
            else if (word == L"sqrt") t.name = L"sqrt";
            else if (word == L"cbrt") t.name = L"cbrt";
            else if (word == L"root") t.name = L"root";
            else if (word == L"abs") t.name = L"abs";
            else if (word == L"sinh") t.name = L"sinh";
            else if (word == L"cosh") t.name = L"cosh";
            else if (word == L"tanh") t.name = L"tanh";
            else if (word == L"asinh") t.name = L"asinh";
            else if (word == L"acosh") t.name = L"acosh";
            else if (word == L"atanh") t.name = L"atanh";
            else if (word == L"npr") t.name = L"npr";
            else if (word == L"ncr") t.name = L"ncr";
            else if (word == L"mod") t.name = L"mod";
            else if (word == L"gcd") t.name = L"gcd";
            else if (word == L"lcm") t.name = L"lcm";
            else if (word == L"rand") t.name = L"rand";
            else if (word == L"round") t.name = L"round";
            else if (word == L"floor") t.name = L"floor";
            else if (word == L"ceil") t.name = L"ceil";
            else if (word == L"trunc") t.name = L"trunc";
            else if (word == L"ans") { t.type = Token::Var; t.name = L"ans"; isVar = true; }
            else if (word == L"mem") { t.type = Token::Var; t.name = L"mem"; isVar = true; }
            else if (word == L"e") { t.type = Token::Const; t.val = E; isVar = true; }
            else { Fail(L"Syntax ERROR"); return false; }
            tokens_.push_back(t);
            i = j;
            continue;
        }

        if (c == L'\x3C0') {
            Token t; t.type = Token::Const; t.val = PI;
            tokens_.push_back(t); ++i; continue;
        }
        if (c == L'e') {
            Token t; t.type = Token::Const; t.val = E;
            tokens_.push_back(t); ++i; continue;
        }

        if (IsDigit(c) || c == L'.') {
            size_t j = i;
            while (j < n && (IsDigit(e[j]) || e[j] == L'.')) ++j;
            if (j < n && (e[j] == L'E' || e[j] == L'e')) {
                size_t k = j + 1;
                if (k < n && (e[k] == L'+' || e[k] == L'-')) ++k;
                if (k < n && IsDigit(e[k])) {
                    j = k;
                    while (j < n && IsDigit(e[j])) ++j;
                }
            }
            if (j == i) { Fail(L"Syntax ERROR"); return false; }
            std::wstring num = e.substr(i, j - i);
            wchar_t* endp = nullptr;
            double v = wcstod(num.c_str(), &endp);
            if (endp == num.c_str()) { Fail(L"Syntax ERROR"); return false; }
            Token t; t.type = Token::Num; t.val = v;
            tokens_.push_back(t);
            i = j;
            continue;
        }

        switch (c) {
            case L'+': case L'-': case L'*': case L'/':
            case L'^': case L'%': case L'!': {
                Token t; t.type = Token::Op; t.op = c;
                tokens_.push_back(t); ++i; continue;
            }
            case L'(': { Token t; t.type = Token::LP; tokens_.push_back(t); ++i; continue; }
            case L')': { Token t; t.type = Token::RP; tokens_.push_back(t); ++i; continue; }
            case L',': { Token t; t.type = Token::Comma; tokens_.push_back(t); ++i; continue; }
        }

        Fail(L"Syntax ERROR");
        return false;
    }
    return true;
}

bool Engine::ParseExpr(double& out) {
    if (!ParseTerm(out)) return false;
    while (pos_ < tokens_.size()) {
        Token& t = tokens_[pos_];
        if (t.type == Token::Op && (t.op == L'+' || t.op == L'-')) {
            wchar_t op = t.op; ++pos_;
            double r;
            if (!ParseTerm(r)) return false;
            out = (op == L'+') ? out + r : out - r;
        } else break;
    }
    return true;
}

bool Engine::ParseTerm(double& out) {
    if (!ParseUnary(out)) return false;
    while (pos_ < tokens_.size()) {
        Token& t = tokens_[pos_];
        if (t.type == Token::Op && (t.op == L'*' || t.op == L'/')) {
            wchar_t op = t.op; ++pos_;
            double r;
            if (!ParseUnary(r)) return false;
            if (op == L'*') out *= r;
            else {
                if (r == 0.0) { Fail(L"Math ERROR"); return false; }
                out /= r;
            }
        } else break;
    }
    return true;
}

bool Engine::ParseUnary(double& out) {
    if (pos_ < tokens_.size() && tokens_[pos_].type == Token::Op) {
        if (tokens_[pos_].op == L'-') {
            ++pos_;
            double v;
            if (!ParseUnary(v)) return false;
            out = -v;
            return true;
        }
        if (tokens_[pos_].op == L'+') {
            ++pos_;
            return ParseUnary(out);
        }
    }
    return ParsePower(out);
}

bool Engine::ParsePower(double& out) {
    if (!ParsePostfix(out)) return false;
    if (pos_ < tokens_.size() && tokens_[pos_].type == Token::Op && tokens_[pos_].op == L'^') {
        ++pos_;
        double r;
        if (!ParseUnary(r)) return false;
        double v = pow(out, r);
        if (std::isnan(v) || std::isinf(v)) { Fail(L"Math ERROR"); return false; }
        out = v;
    }
    return true;
}

bool Engine::ParsePostfix(double& out) {
    if (!ParseAtom(out)) return false;
    while (pos_ < tokens_.size() && tokens_[pos_].type == Token::Op) {
        if (tokens_[pos_].op == L'!') {
            ++pos_;
            if (out < 0.0 || out != floor(out) || out > 170.0) { Fail(L"Math ERROR"); return false; }
            double r = 1.0;
            for (int k = 2; k <= (int)out; ++k) r *= k;
            out = r;
        } else if (tokens_[pos_].op == L'%') {
            ++pos_;
            out = out / 100.0;
        } else break;
    }
    return true;
}

bool Engine::ParseAtom(double& out) {
    if (pos_ >= tokens_.size()) { Fail(L"Syntax ERROR"); return false; }
    Token& t = tokens_[pos_];

    if (t.type == Token::Num) { out = t.val; ++pos_; return true; }
    if (t.type == Token::Const) { out = t.val; ++pos_; return true; }
    if (t.type == Token::Var) {
        out = (t.name == L"ans") ? ctx_->ans : ctx_->memory;
        ++pos_;
        return true;
    }
    if (t.type == Token::LP) {
        ++pos_;
        if (!ParseExpr(out)) return false;
        if (pos_ >= tokens_.size() || tokens_[pos_].type != Token::RP) { Fail(L"Syntax ERROR"); return false; }
        ++pos_;
        return true;
    }
    if (t.type == Token::Func) {
        std::wstring f = t.name;
        ++pos_;
        bool hadParen = (pos_ < tokens_.size() && tokens_[pos_].type == Token::LP);
        if (hadParen) ++pos_;
        double a1 = 0.0, a2 = 0.0;
        if (f == L"root" || f == L"npr" || f == L"ncr" || f == L"mod" || f == L"gcd" || f == L"lcm") {
            if (!ParseExpr(a1)) return false;
            if (pos_ >= tokens_.size() || tokens_[pos_].type != Token::Comma) { Fail(L"Syntax ERROR"); return false; }
            ++pos_;
            if (!ParseExpr(a2)) return false;
        } else if (f == L"rand") {
            if (hadParen && pos_ < tokens_.size() && tokens_[pos_].type != Token::RP) {
                if (!ParseExpr(a1)) return false;
            }
        } else {
            if (!ParseExpr(a1)) return false;
        }
        if (hadParen) {
            if (pos_ >= tokens_.size() || tokens_[pos_].type != Token::RP) { Fail(L"Syntax ERROR"); return false; }
            ++pos_;
        }

        double r = 0.0;
        if (f == L"sin") r = sin(DegToRad(a1));
        else if (f == L"cos") r = cos(DegToRad(a1));
        else if (f == L"tan") r = tan(DegToRad(a1));
        else if (f == L"asin") r = RadToDeg(asin(a1));
        else if (f == L"acos") r = RadToDeg(acos(a1));
        else if (f == L"atan") r = RadToDeg(atan(a1));
        else if (f == L"log") { if (a1 <= 0.0) { Fail(L"Math ERROR"); return false; } r = log10(a1); }
        else if (f == L"ln") { if (a1 <= 0.0) { Fail(L"Math ERROR"); return false; } r = log(a1); }
        else if (f == L"sqrt") { if (a1 < 0.0) { Fail(L"Math ERROR"); return false; } r = sqrt(a1); }
        else if (f == L"cbrt") r = cbrt(a1);
        else if (f == L"pow10") r = pow(10.0, a1);
        else if (f == L"epow") r = exp(a1);
        else if (f == L"abs") r = fabs(a1);
        else if (f == L"sinh") r = sinh(a1);
        else if (f == L"cosh") r = cosh(a1);
        else if (f == L"tanh") r = tanh(a1);
        else if (f == L"asinh") r = asinh(a1);
        else if (f == L"acosh") { if (a1 < 1.0) { Fail(L"Math ERROR"); return false; } r = acosh(a1); }
        else if (f == L"atanh") { if (fabs(a1) >= 1.0) { Fail(L"Math ERROR"); return false; } r = atanh(a1); }
        else if (f == L"npr") { if (!PermCount(a1, a2, r)) { Fail(L"Math ERROR"); return false; } }
        else if (f == L"ncr") { if (!CombCount(a1, a2, r)) { Fail(L"Math ERROR"); return false; } }
        else if (f == L"mod") { if (a2 == 0.0) { Fail(L"Math ERROR"); return false; } r = fmod(a1, a2); }
        else if (f == L"gcd") { if (!IsIntVal(a1) || !IsIntVal(a2)) { Fail(L"Math ERROR"); return false; } r = (double)GCD64((long long)a1, (long long)a2); }
        else if (f == L"lcm") {
            if (!IsIntVal(a1) || !IsIntVal(a2)) { Fail(L"Math ERROR"); return false; }
            long long x = llabs((long long)a1), y = llabs((long long)a2);
            long long g = GCD64(x, y);
            r = (g == 0) ? 0.0 : ((double)x / (double)g * (double)y);
        }
        else if (f == L"rand") r = NextRand();
        else if (f == L"round") r = round(a1);
        else if (f == L"floor") r = floor(a1);
        else if (f == L"ceil") r = ceil(a1);
        else if (f == L"trunc") r = trunc(a1);
        else if (f == L"root") {
            if (a1 == 0.0) { Fail(L"Math ERROR"); return false; }
            r = pow(a2, 1.0 / a1);
        }
        if (std::isnan(r) || std::isinf(r)) { Fail(L"Math ERROR"); return false; }
        out = r;
        return true;
    }

    Fail(L"Syntax ERROR");
    return false;
}

bool Engine::Evaluate(const std::wstring& expr, CalcContext& ctx, double& out, std::wstring& err) {
    ctx_ = &ctx;
    err_ = L"";
    err = L"";
    if (expr.empty()) { err = L"Syntax ERROR"; return false; }
    if (!Tokenize(expr)) { err = err_; return false; }
    pos_ = 0;
    double v = 0.0;
    if (!ParseExpr(v)) { err = err_; return false; }
    if (pos_ != tokens_.size()) { err = L"Syntax ERROR"; return false; }
    out = v;
    return true;
}

std::wstring Engine::FormatResult(double v, bool scientific) {
    if (std::isnan(v)) return L"";
    if (std::isinf(v)) return L"Error";

    if (scientific) {
        wchar_t b[96];
        swprintf_s(b, 96, L"%.9E", v);
        std::wstring s = b;
        size_t ep = s.find(L'E');
        if (ep == std::wstring::npos) return s;
        std::wstring mant = s.substr(0, ep);
        long expv = wcstol(s.substr(ep + 1).c_str(), nullptr, 10);
        return mant + L"E" + std::to_wstring(expv);
    }

    double a = fabs(v);
    if (a != 0.0 && (a >= 1e12 || a < 1e-9)) return FormatResult(v, true);

    wchar_t b[96];
    swprintf_s(b, 96, L"%.10g", v);
    std::wstring s = b;
    size_t ep = s.find(L'e');
    if (ep != std::wstring::npos) {
        std::wstring mant = s.substr(0, ep);
        long expv = wcstol(s.substr(ep + 1).c_str(), nullptr, 10);
        return mant + L"E" + std::to_wstring(expv);
    }
    return s;
}

std::wstring Engine::FormatFraction(double v) {
    if (std::isnan(v) || std::isinf(v)) return L"";
    bool neg = v < 0.0;
    if (neg) v = -v;
    long long whole = (long long)floor(v + 1e-12);
    double frac = v - whole;
    if (frac < 1e-9) return neg ? (L"-" + std::to_wstring(whole)) : std::to_wstring(whole);

    long long p0 = 0, p1 = 1, q0 = 1, q1 = 0;
    long long bp = 0, bq = 1;
    double x = frac;
    for (int i = 0; i < 32; ++i) {
        long long a = (long long)floor(x + 1e-12);
        if (a < 0) break;
        long long pn = a * p1 + p0;
        long long qn = a * q1 + q0;
        if (qn > 999) break;
        p0 = p1; q0 = q1;
        p1 = pn; q1 = qn;
        bp = p1; bq = q1;
        if (fabs((double)p1 / q1 - frac) < 1e-10) break;
        double diff = x - a;
        if (diff < 1e-12) break;
        x = 1.0 / diff;
    }

    if (bq == 0 || bp == 0) return L"";
    long long totNum = whole * bq + bp;
    if (fabs((double)totNum / bq - v) > 1e-9 * (1.0 + fabs(v))) return L"";

    std::wstring s = neg ? L"-" : L"";
    if (whole != 0 && bp != 0)
        s += std::to_wstring(whole) + L" " + std::to_wstring(bp) + L"/" + std::to_wstring(bq);
    else
        s += std::to_wstring(totNum) + L"/" + std::to_wstring(bq);
    return s;
}

}
