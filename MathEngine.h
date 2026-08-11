#pragma once
#include <string>
#include <vector>
#include <cmath>
#include <cwchar>

namespace calc {

enum class AngleMode { Deg = 0, Rad = 1, Grad = 2 };

struct CalcContext {
    double ans = 0.0;
    double memory = 0.0;
    AngleMode angle = AngleMode::Deg;
};

class Engine {
public:
    bool Evaluate(const std::wstring& expr, CalcContext& ctx, double& out, std::wstring& err);
    static std::wstring FormatResult(double v, bool scientific);
    static std::wstring FormatFraction(double v);

private:
    struct Token {
        enum Type { Num, Const, Var, Func, Op, LP, RP, Comma } type;
        double val = 0.0;
        wchar_t op = 0;
        std::wstring name;
    };

    std::vector<Token> tokens_;
    size_t pos_ = 0;
    CalcContext* ctx_ = nullptr;
    std::wstring err_;

    bool Tokenize(const std::wstring& expr);
    bool ParseExpr(double& out);
    bool ParseTerm(double& out);
    bool ParseUnary(double& out);
    bool ParsePower(double& out);
    bool ParsePostfix(double& out);
    bool ParseAtom(double& out);
    double DegToRad(double v) const;
    double RadToDeg(double v) const;
    void Fail(const std::wstring& e) { if (err_.empty()) err_ = e; }
};

}
