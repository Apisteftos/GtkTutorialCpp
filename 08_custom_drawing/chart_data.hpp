// The data behind the chart. No GTK code here, so it can be tested
// without a window (see chart_data_test.cpp).
#pragma once

#include <cmath>
#include <cstddef>
#include <deque>

namespace chart {

// A list of the newest values. When it is full, the oldest value is dropped.
class Series {
public:
    explicit Series(std::size_t capacity) : m_capacity(capacity) {}

    void push(double value)
    {
        m_values.push_back(value);
        if (m_values.size() > m_capacity) {
            m_values.pop_front();
        }
    }

    void clear() { m_values.clear(); }

    const std::deque<double>& values() const { return m_values; }
    std::size_t capacity() const { return m_capacity; }

private:
    std::size_t m_capacity;
    std::deque<double> m_values;
};

// Rounds a value up to a "nice" axis limit: 1, 2 or 5 times a power of ten.
// Example: 73 gives 100, 42 gives 50, 0.3 gives 0.5. Zero or less gives 1.
inline double nice_ceiling(double value)
{
    if (value <= 0.0) {
        return 1.0;
    }
    const double base = std::pow(10.0, std::floor(std::log10(value)));
    const double factor = value / base;
    const double nice = factor <= 1.0 ? 1.0 : factor <= 2.0 ? 2.0 : factor <= 5.0 ? 5.0 : 10.0;
    return nice * base;
}

} // namespace chart
