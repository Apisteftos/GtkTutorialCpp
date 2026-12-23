// Tests for validation.hpp. No window is needed.
// The program returns 0 when all checks pass.
#include <print>
#include <string>

#include "validation.hpp"

static int failures = 0;

static void expect(const std::string& what, const std::string& got, bool should_be_valid)
{
    if (got.empty() != should_be_valid) {
        std::println("FAIL {}: message was '{}'", what, got);
        ++failures;
    }
}

int main()
{
    expect("username ok", form::check_username("anna_01"), true);
    expect("username short", form::check_username("ab"), false);
    expect("username long", form::check_username("abcdefghijklmnopqrstuvwxyz"), false);
    expect("username space", form::check_username("anna 01"), false);
    expect("username symbol", form::check_username("anna!"), false);

    expect("email ok", form::check_email("anna@example.org"), true);
    expect("email no at", form::check_email("anna.example.org"), false);
    expect("email two at", form::check_email("a@b@example.org"), false);
    expect("email no local part", form::check_email("@example.org"), false);
    expect("email no dot", form::check_email("anna@example"), false);
    expect("email dot last", form::check_email("anna@example."), false);
    expect("email dot first", form::check_email("anna@.org"), false);
    expect("email space", form::check_email("an na@example.org"), false);
    expect("email empty", form::check_email(""), false);

    expect("password ok", form::check_password("secret42x"), true);
    expect("password short", form::check_password("abc123"), false);
    expect("password no digit", form::check_password("onlyletters"), false);
    expect("password no letter", form::check_password("123456789"), false);

    expect("age ok", form::check_age(18), true);
    expect("age too young", form::check_age(17), false);

    if (failures == 0) {
        std::println("validation_test: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
