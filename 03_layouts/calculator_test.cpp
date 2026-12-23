// Tests for calculator.hpp. No window is needed.
// The program returns 0 when all checks pass.
#include <clocale>
#include <print>
#include <string>

#include "calculator.hpp"

static int failures = 0;

static void expect(const std::string& what, const std::string& got, const std::string& want)
{
    if (got != want) {
        std::println("FAIL {}: got '{}', want '{}'", what, got, want);
        ++failures;
    }
}

// Presses a list of keys. Digits and '.' are numbers; + - * / are operators;
// '=' is equals; 'c' clears; 'n' negates; 'b' is backspace.
static std::string keys(const std::string& sequence)
{
    calc::Calculator calculator;
    for (char key : sequence) {
        if (key >= '0' && key <= '9') {
            calculator.press_digit(key - '0');
        } else if (key == '.') {
            calculator.press_dot();
        } else if (key == '=') {
            calculator.press_equals();
        } else if (key == 'c') {
            calculator.clear();
        } else if (key == 'n') {
            calculator.negate();
        } else if (key == 'b') {
            calculator.backspace();
        } else {
            calculator.press_operator(key);
        }
    }
    return calculator.display();
}

int main()
{
    // A GTK program uses the locale of the user. With a German locale, the C
    // functions expect "0,5" instead of "0.5". The calculator must not care.
    // (If this locale is not installed, the call does nothing.)
    std::setlocale(LC_ALL, "de_DE.UTF-8");

    expect("start", keys(""), "0");
    expect("digits", keys("123"), "123");
    expect("no leading zero", keys("007"), "7");
    expect("add", keys("12+34="), "46");
    expect("subtract", keys("9-12="), "-3");
    expect("multiply", keys("6*7="), "42");
    expect("divide", keys("7/2="), "3.5");
    expect("decimal sum", keys("0.1+0.2="), "0.3");
    expect("chain", keys("2+3*4="), "20");
    expect("operator replaced", keys("5+*2="), "10");
    expect("result continues", keys("2+3=+4="), "9");
    expect("one dot only", keys("1.2.3"), "1.23");
    expect("dot first", keys("."), "0.");
    expect("divide by zero", keys("5/0="), "Error");
    expect("recover from error", keys("5/0=8"), "8");
    expect("negate", keys("5n"), "-5");
    expect("negate twice", keys("5nn"), "5");
    expect("backspace", keys("123b"), "12");
    expect("backspace to zero", keys("5b"), "0");
    expect("clear", keys("12+3c"), "0");

    if (failures == 0) {
        std::println("calculator_test: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
