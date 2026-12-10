// Date.hpp
// MedFlow - a simple calendar date (year, month, day), used for expiry dates.
// C++17 has no easy date type, so MedFlow uses this small class.
// Written as "YYYY-MM-DD", the same format PostgreSQL uses for DATE.

#ifndef MEDFLOW_DATE_HPP
#define MEDFLOW_DATE_HPP

#include <cstdio>
#include <ctime>
#include <stdexcept>
#include <string>

namespace medflow {

class Date {
public:
    // Default date: 1970-01-01.
    Date() = default;

    // Throws std::invalid_argument if the date does not exist (e.g. 2026-02-30).
    Date(int year, int month, int day) : year_(year), month_(month), day_(day) {
        if (month < 1 || month > 12 || day < 1 || day > daysInMonth(year, month)) {
            throw std::invalid_argument("Invalid date: " + std::to_string(year) + "-" +
                                        std::to_string(month) + "-" + std::to_string(day));
        }
    }

    // Reads "YYYY-MM-DD". Throws std::invalid_argument if the text is wrong.
    static Date parse(const std::string& text) {
        int y = 0, m = 0, d = 0;
        char dash1 = 0, dash2 = 0;
        if (text.size() != 10 ||
            std::sscanf(text.c_str(), "%4d%c%2d%c%2d", &y, &dash1, &m, &dash2, &d) != 5 ||
            dash1 != '-' || dash2 != '-') {
            throw std::invalid_argument("Date must look like YYYY-MM-DD: " + text);
        }
        return Date(y, m, d);
    }

    // Today's date, from the computer's clock.
    static Date today() {
        std::time_t now = std::time(nullptr);
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
        return Date(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
    }

    int year() const { return year_; }
    int month() const { return month_; }
    int day() const { return day_; }

    // "YYYY-MM-DD"
    std::string toString() const {
        char buffer[11];
        std::snprintf(buffer, sizeof buffer, "%04d-%02d-%02d", year_, month_, day_);
        return buffer;
    }

    // Number of days from `from` to `to`. Positive if `to` is later.
    // Example: daysBetween(2026-12-08, 2026-12-10) == 2
    static long daysBetween(const Date& from, const Date& to) {
        return to.dayNumber() - from.dayNumber();
    }

    friend bool operator==(const Date& a, const Date& b) { return a.dayNumber() == b.dayNumber(); }
    friend bool operator!=(const Date& a, const Date& b) { return !(a == b); }
    friend bool operator<(const Date& a, const Date& b) { return a.dayNumber() < b.dayNumber(); }
    friend bool operator>(const Date& a, const Date& b) { return b < a; }
    friend bool operator<=(const Date& a, const Date& b) { return !(b < a); }
    friend bool operator>=(const Date& a, const Date& b) { return !(a < b); }

private:
    int year_ = 1970;
    int month_ = 1;
    int day_ = 1;

    static bool isLeapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

    static int daysInMonth(int y, int m) {
        static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        return (m == 2 && isLeapYear(y)) ? 29 : days[m - 1];
    }

    // Days since 1970-01-01 (standard "days from civil" formula).
    long dayNumber() const {
        const long y = month_ <= 2 ? year_ - 1 : year_;
        const long era = (y >= 0 ? y : y - 399) / 400;
        const long yearOfEra = y - era * 400;
        const long monthIndex = month_ > 2 ? month_ - 3 : month_ + 9;
        const long dayOfYear = (153 * monthIndex + 2) / 5 + day_ - 1;
        const long dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
        return era * 146097 + dayOfEra - 719468;
    }
};

}  // namespace medflow

#endif  // MEDFLOW_DATE_HPP
