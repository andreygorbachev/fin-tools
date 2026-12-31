// The MIT License (MIT)
//
// Copyright (c) 2026 Andrey Gorbachev
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#pragma once

#include <chrono>
#include <stdexcept>
#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
#include <sstream>
#else
#include <charconv>
#include <string_view>
#include <cstddef>
#include <array>
#include <algorithm>
#include <cctype>
#endif



// a date in the ISO 8601 format yyyy-mm-dd (e.g. 2023-05-01), as the Excel add-in passes it
inline auto ToYearMonthDay(const char* const date) -> std::chrono::year_month_day
{
    if (!date)
        throw std::invalid_argument{ "invalid date format" };

    // std::chrono::from_stream is in MSVC STL and libstdc++ (GCC 14), but not yet in libc++ (Apple clang on macOS),
    // so we test the feature itself (as calendar's ICS example does: libc++ does not define __cpp_lib_chrono as 201907L
    // while its parsing is not implemented); the workaround below can go when libc++ has it
#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
    auto iss = std::istringstream{ date };
    auto ymd = std::chrono::year_month_day{};
    std::chrono::from_stream(iss, "%F", ymd); // into year_month_day, not sys_days, so that an invalid date (e.g. 2023-02-30) is not moved to another day
    if (iss.fail())
        throw std::invalid_argument{ "invalid date format" };
    if (iss.peek() != std::istringstream::traits_type::eof()) // nothing after the date (not iss.eof(): libstdc++ does not set eofbit after the last field)
        throw std::invalid_argument{ "invalid date format" };
#else
    // the workaround: yyyy-mm-dd exactly, read by hand (stricter than %F, which also takes e.g. 2023-5-1)
    const auto s = std::string_view{ date };
    if (s.size() != 10uz || s[4] != '-' || s[7] != '-')
        throw std::invalid_argument{ "invalid date format" };

    const auto number = [&s](const std::size_t pos, const std::size_t len) {
        for (auto i = pos; i < pos + len; ++i)
            if (s[i] < '0' || s[i] > '9') // digits only (std::from_chars would also take a sign)
                throw std::invalid_argument{ "invalid date format" };

        auto n = 0;
        std::from_chars(s.data() + pos, s.data() + pos + len, n); // cannot fail for 2 or 4 digits
        return n;
    };

    const auto ymd = std::chrono::year_month_day{
        std::chrono::year{ number(0uz, 4uz) },
        std::chrono::month{ static_cast<unsigned>(number(5uz, 2uz)) },
        std::chrono::day{ static_cast<unsigned>(number(8uz, 2uz)) }
    };
#endif
    if (!ymd.ok()) // e.g. 2023-02-30
        throw std::invalid_argument{ "invalid date format" };

    return ymd;
}


// a day of the week by its English name, in full or its first three letters, in any case (e.g. Saturday, sat or SAT),
// as cron, GNU date and std::chrono::from_stream (%a in the "C" locale) take it; not a number, as they differ (cron's Sunday is 0 or 7, ISO 8601's Monday is 1)
inline auto ToWeekday(const char* const weekday) -> std::chrono::weekday
{
    if (!weekday)
        throw std::invalid_argument{ "invalid weekday format" };

    // as for ToYearMonthDay: std::chrono::from_stream is not yet in libc++
#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
    auto iss = std::istringstream{ weekday }; // in the "C" locale (the global one, unless a program changes it), so English names
    auto wd = std::chrono::weekday{};
    std::chrono::from_stream(iss, "%a", wd); // %a and %A are the same here: the full name or the first three letters, in any case
    if (iss.fail())
        throw std::invalid_argument{ "invalid weekday format" };
    if (iss.peek() != std::istringstream::traits_type::eof()) // nothing after the name (e.g. not Saturdays)
        throw std::invalid_argument{ "invalid weekday format" };
#else
    // the workaround: the same names, compared by hand
    constexpr auto names = std::array<std::string_view, 7uz>{ "sunday", "monday", "tuesday", "wednesday", "thursday", "friday", "saturday" }; // as weekday's c_encoding()

    const auto s = std::string_view{ weekday };
    const auto equal = [](const std::string_view a, const std::string_view b) {
        return std::ranges::equal(a, b, [](const char x, const char y) { return std::tolower(static_cast<unsigned char>(x)) == y; });
    };

    auto wd = std::chrono::weekday{ 8u }; // not .ok()
    for (auto i = 0u; i < names.size(); ++i)
        if (equal(s, names[i]) || equal(s, names[i].substr(0uz, 3uz)))
            wd = std::chrono::weekday{ i };
    if (!wd.ok())
        throw std::invalid_argument{ "invalid weekday format" };
#endif

    return wd;
}
