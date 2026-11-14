#include "Expression.hpp"

#include <cmath>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    }
}

void expectNear(double actual, double expected, double tolerance,
                const std::string& message) {
    if (!std::isfinite(actual) || std::abs(actual - expected) > tolerance) {
        std::cerr << "[FAIL] " << message << " (actual=" << actual
                  << ", expected=" << expected << ")\n";
        ++failures;
    }
}

fp::ParseResult parseFunction(const std::string& text) {
    return fp::parse(text, fp::ExpressionMode::Function);
}

fp::ParseResult parseEquation(const std::string& text) {
    return fp::parse(text, fp::ExpressionMode::Equation);
}

void testFunctionParsing() {
    {
        const fp::ParseResult result = parseFunction("x");
        expect(result.ok(), "x parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(3.0), 3.0, 1e-12, "x(3)");
            expect(result.expression->usesX(), "x uses x");
            expect(!result.expression->usesY(), "x does not use y");
        }
    }
    {
        const fp::ParseResult result = parseFunction("x^2 - 4");
        expect(result.ok(), "x^2 - 4 parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(3.0), 5.0, 1e-12, "x^2-4 at 3");
            expectNear(result.expression->evaluate(-2.0), 0.0, 1e-12, "x^2-4 at -2");
        }
    }
    {
        const fp::ParseResult result = parseFunction("-x^2");
        expect(result.ok(), "-x^2 parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(2.0), -4.0, 1e-12, "-x^2 at 2");
        }
    }
    {
        const fp::ParseResult result = parseFunction("2^x");
        expect(result.ok(), "2^x parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(5.0), 32.0, 1e-12, "2^5");
        }
    }
    {
        const fp::ParseResult result = parseFunction("sin(pi/2)");
        expect(result.ok(), "sin(pi/2) parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(0.0), 1.0, 1e-12, "sin(pi/2)");
        }
    }
    {
        const fp::ParseResult result = parseFunction("1/x");
        expect(result.ok(), "1/x parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(4.0), 0.25, 1e-12, "1/4");
            expect(!std::isfinite(result.expression->evaluate(0.0)), "1/0 is undefined");
        }
    }
    {
        const fp::ParseResult result = parseFunction("sqrt(x)");
        expect(result.ok(), "sqrt(x) parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(4.0), 2.0, 1e-12, "sqrt(4)");
            expect(!std::isfinite(result.expression->evaluate(-1.0)),
                   "sqrt(-1) is undefined");
        }
    }
    {
        const fp::ParseResult result = parseFunction("f(x) = sin(x)");
        expect(result.ok(), "f(x)= prefix is accepted");
        if (result.ok()) {
            expectNear(result.expression->evaluate(3.141592653589793 / 2.0), 1.0, 1e-9,
                       "f(x)=sin(x) at pi/2");
        }
    }
    {
        const fp::ParseResult result = parseFunction("2x + 3(x + 1)");
        expect(result.ok(), "implicit multiplication parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(2.0), 13.0, 1e-12, "2x+3(x+1) at 2");
        }
    }
    {
        const fp::ParseResult result = parseFunction("(x+1)(x-1)");
        expect(result.ok(), "parenthesized implicit multiplication parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(3.0), 8.0, 1e-12, "(x+1)(x-1) at 3");
        }
    }
    {
        const fp::ParseResult result = parseFunction("|x| + 1");
        expect(result.ok(), "absolute value bars parse");
        if (result.ok()) {
            expectNear(result.expression->evaluate(-3.0), 4.0, 1e-12, "|x|+1 at -3");
        }
    }
    {
        const fp::ParseResult result = parseFunction("e^(ln(2))");
        expect(result.ok(), "nested functions parse");
        if (result.ok()) {
            expectNear(result.expression->evaluate(0.0), 2.0, 1e-9, "e^ln(2)");
        }
    }
    {
        const fp::ParseResult result = parseFunction("2sin(x)cos(x)");
        expect(result.ok(), "2sin(x)cos(x) parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(0.7), std::sin(1.4), 1e-9,
                       "2sin(x)cos(x) identity");
        }
    }
}

void testEquationParsing() {
    {
        const fp::ParseResult result = parseEquation("x^2 + y^2 = 4");
        expect(result.ok(), "circle equation parses");
        if (result.ok()) {
            expect(result.expression->usesX(), "circle uses x");
            expect(result.expression->usesY(), "circle uses y");
            expectNear(result.expression->evaluate(2.0, 0.0), 0.0, 1e-12,
                       "circle at (2,0)");
            expectNear(result.expression->evaluate(0.0, 2.0), 0.0, 1e-12,
                       "circle at (0,2)");
            expectNear(result.expression->evaluate(0.0, 0.0), -4.0, 1e-12,
                       "circle at center");
        }
    }
    {
        const fp::ParseResult result = parseEquation("x²＋y²＝4");
        expect(result.ok(), "full-width and superscript equation parses");
        if (result.ok()) {
            expect(result.normalized == "x^2+y^2=4", "equation normalization");
            expectNear(result.expression->evaluate(0.0, 2.0), 0.0, 1e-12,
                       "unicode circle at (0,2)");
        }
    }
    {
        const fp::ParseResult result = parseEquation("xy = 6");
        expect(result.ok(), "xy shorthand parses in equations");
        if (result.ok()) {
            expectNear(result.expression->evaluate(2.0, 3.0), 0.0, 1e-12, "xy=6 at (2,3)");
        }
    }
    {
        const fp::ParseResult result = parseEquation("y = x^2");
        expect(result.ok(), "y=x^2 parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(3.0, 9.0), 0.0, 1e-12, "y=x^2 at (3,9)");
        }
    }
    {
        const fp::ParseResult result = parseEquation("x = 2");
        expect(result.ok(), "x=2 parses");
        if (result.ok()) {
            expectNear(result.expression->evaluate(2.0, 100.0), 0.0, 1e-12, "x=2 at x=2");
        }
    }
}

void testErrors() {
    const auto functionFails = [](const std::string& text) {
        const fp::ParseResult result = parseFunction(text);
        expect(!result.ok(), "function should fail: " + text);
        expect(!result.error.empty(), "failure has a message: " + text);
    };
    const auto equationFails = [](const std::string& text) {
        const fp::ParseResult result = parseEquation(text);
        expect(!result.ok(), "equation should fail: " + text);
        expect(!result.error.empty(), "failure has a message: " + text);
    };

    functionFails("");
    functionFails("x +");
    functionFails("sin(");
    functionFails("foo(x)");
    functionFails("x + y");
    functionFails("r");
    equationFails("x^2 + y^2");
    equationFails("x^2 + y^2 = r^2");
    equationFails("x^2 = 4 = y");

    {
        const fp::ParseResult result =
            fp::parse("x^2 + y^2", fp::ExpressionMode::Equation, true);
        expect(!result.ok(), "English equation error fails");
        expect(result.error.find("equals sign") != std::string::npos,
               "English equation error is localized");
    }
    {
        const fp::ParseResult result =
            fp::parse("foo(x)", fp::ExpressionMode::Function, true);
        expect(!result.ok(), "English identifier error fails");
        expect(result.error.find("Unknown identifier") != std::string::npos,
               "English identifier error is localized");
    }
}

void testPrettyMath() {
    expect(fp::prettyMath("x^2+y^2=4") == "x²+y² = 4", "pretty circle");
    expect(fp::prettyMath("sin(pi*x)") == "sin(π·x)", "pretty pi and multiplication");
}

} // namespace

int main() {
    testFunctionParsing();
    testEquationParsing();
    testErrors();
    testPrettyMath();

    if (failures == 0) {
        std::cout << "All expression tests passed.\n";
        return 0;
    }
    std::cerr << failures << " test(s) failed.\n";
    return 1;
}
