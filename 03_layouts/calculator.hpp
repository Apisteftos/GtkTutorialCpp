// The logic of a simple calculator. It has no GTK code,
// so it can be tested without a window (see calculator_test.cpp).
#pragma once

#include <charconv>
#include <format>
#include <string>

namespace calc {

class Calculator {
public:
    // The text that the display shows.
    const std::string& display() const { return m_text; }

    void press_digit(int digit)
    {
        if (m_error) {
            clear();
        }
        if (m_start_new) {
            m_text = std::to_string(digit);
            m_start_new = false;
        } else if (m_text == "0") {
            m_text = std::to_string(digit);
        } else if (m_text.size() < max_length) {
            m_text += std::to_string(digit);
        }
    }

    void press_dot()
    {
        if (m_error) {
            clear();
        }
        if (m_start_new) {
            m_text = "0.";
            m_start_new = false;
        } else if (m_text.find('.') == std::string::npos) {
            m_text += '.';
        }
    }

    // op is one of '+', '-', '*', '/'.
    void press_operator(char op)
    {
        if (m_error) {
            return;
        }
        if (m_op != 0 && !m_start_new) {
            apply();
        }
        m_acc = value();
        m_op = op;
        m_start_new = true;
    }

    void press_equals()
    {
        if (m_error || m_op == 0) {
            return;
        }
        apply();
        m_op = 0;
        m_start_new = true;
    }

    void negate()
    {
        if (m_error || m_text == "0") {
            return;
        }
        if (m_text.front() == '-') {
            m_text.erase(0, 1);
        } else {
            m_text.insert(0, "-");
        }
    }

    void backspace()
    {
        if (m_error || m_start_new) {
            return;
        }
        m_text.pop_back();
        if (m_text.empty() || m_text == "-") {
            m_text = "0";
        }
    }

    void clear()
    {
        m_text = "0";
        m_acc = 0.0;
        m_op = 0;
        m_start_new = true;
        m_error = false;
    }

private:
    static constexpr std::size_t max_length = 14;

    // std::from_chars always reads "0.5" with a dot. std::stod would use the
    // decimal separator of the user's locale and misread the text.
    double value() const
    {
        double result = 0.0;
        std::from_chars(m_text.data(), m_text.data() + m_text.size(), result);
        return result;
    }

    void apply()
    {
        const double rhs = value();
        switch (m_op) {
        case '+': m_acc += rhs; break;
        case '-': m_acc -= rhs; break;
        case '*': m_acc *= rhs; break;
        case '/':
            if (rhs == 0.0) {
                m_text = "Error";
                m_error = true;
                return;
            }
            m_acc /= rhs;
            break;
        default: break;
        }
        // "{:.10g}" keeps 10 significant digits, so 0.1 + 0.2 shows 0.3.
        m_text = std::format("{:.10g}", m_acc);
    }

    std::string m_text = "0";
    double m_acc = 0.0;
    char m_op = 0;
    bool m_start_new = true;
    bool m_error = false;
};

} // namespace calc
