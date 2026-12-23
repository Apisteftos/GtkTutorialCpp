// Tests for chart_data.hpp. No window is needed.
// The program returns 0 when all checks pass.
#include <cmath>
#include <print>
#include <string>

#include "chart_data.hpp"

static int failures = 0;

static void expect(const std::string& what, double got, double want)
{
    if (std::fabs(got - want) > 1e-9) {
        std::println("FAIL {}: got {}, want {}", what, got, want);
        ++failures;
    }
}

int main()
{
    chart::Series series(3);
    expect("empty", static_cast<double>(series.values().size()), 0);

    series.push(1);
    series.push(2);
    expect("two values", static_cast<double>(series.values().size()), 2);

    series.push(3);
    series.push(4);
    expect("capacity is kept", static_cast<double>(series.values().size()), 3);
    expect("oldest value dropped", series.values().front(), 2);
    expect("newest value last", series.values().back(), 4);

    series.clear();
    expect("clear", static_cast<double>(series.values().size()), 0);

    expect("ceiling 73", chart::nice_ceiling(73), 100);
    expect("ceiling 42", chart::nice_ceiling(42), 50);
    expect("ceiling 8", chart::nice_ceiling(8), 10);
    expect("ceiling 100", chart::nice_ceiling(100), 100);
    expect("ceiling 101", chart::nice_ceiling(101), 200);
    expect("ceiling 0.3", chart::nice_ceiling(0.3), 0.5);
    expect("ceiling zero", chart::nice_ceiling(0), 1);
    expect("ceiling negative", chart::nice_ceiling(-5), 1);

    if (failures == 0) {
        std::println("chart_data_test: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
