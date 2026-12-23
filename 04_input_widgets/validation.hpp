// Validation rules for the registration form. No GTK code here, so the
// rules can be tested without a window (see validation_test.cpp).
// Every function returns an empty string when the value is fine,
// otherwise the message that is shown to the user.
#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace form {

inline std::string check_username(std::string_view name)
{
    if (name.size() < 3 || name.size() > 20) {
        return "Use 3 to 20 characters.";
    }
    const bool allowed = std::ranges::all_of(name, [](unsigned char c) {
        return std::isalnum(c) != 0 || c == '_';
    });
    return allowed ? "" : "Use only letters, digits and underscores.";
}

inline std::string check_email(std::string_view email)
{
    const auto at = email.find('@');
    if (at == std::string_view::npos || at == 0 || email.find('@', at + 1) != std::string_view::npos) {
        return "Enter an address like name@example.org.";
    }
    const auto domain = email.substr(at + 1);
    const auto dot = domain.find('.');
    const bool has_space = email.find(' ') != std::string_view::npos;
    if (has_space || dot == std::string_view::npos || dot == 0 || domain.back() == '.') {
        return "Enter an address like name@example.org.";
    }
    return "";
}

inline std::string check_password(std::string_view password)
{
    if (password.size() < 8) {
        return "Use at least 8 characters.";
    }
    const bool letter = std::ranges::any_of(password, [](unsigned char c) { return std::isalpha(c) != 0; });
    const bool digit = std::ranges::any_of(password, [](unsigned char c) { return std::isdigit(c) != 0; });
    return (letter && digit) ? "" : "Use letters and digits.";
}

inline std::string check_age(int age)
{
    return age >= 18 ? "" : "You must be at least 18.";
}

} // namespace form
