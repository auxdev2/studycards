#include "date.h"

#include <cstdio>
#include <ctime>

namespace studycards {
namespace {

constexpr int64_t kEraShift = 719468;

bool is_digit(char c) { return c >= '0' && c <= '9'; }

}  // namespace

int64_t days_from_civil(int year, unsigned month, unsigned day) {
    year -= month <= 2;
    const int64_t era = (year >= 0 ? year : year - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(year - era * 400);
    const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<int64_t>(doe) - kEraShift;
}

void civil_from_days(int64_t days, int& year, unsigned& month, unsigned& day) {
    days += kEraShift;
    const int64_t era = (days >= 0 ? days : days - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(days - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int64_t y = static_cast<int64_t>(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    day = doy - (153 * mp + 2) / 5 + 1;
    month = (mp < 10) ? (mp + 3) : (mp - 9);
    year = static_cast<int>(y + (month <= 2));
}

bool parse_iso_date(const std::string& text, int64_t& days) {
    if (text.size() != 10) return false;
    if (text[4] != '-' || text[7] != '-') return false;
    for (size_t i : {0u, 1u, 2u, 3u, 5u, 6u, 8u, 9u}) {
        if (!is_digit(text[i])) return false;
    }
    const int year = std::stoi(text.substr(0, 4));
    const unsigned month = static_cast<unsigned>(std::stoi(text.substr(5, 2)));
    const unsigned day = static_cast<unsigned>(std::stoi(text.substr(8, 2)));
    if (month < 1 || month > 12 || day < 1 || day > 31) return false;
    const int64_t value = days_from_civil(year, month, day);
    int check_year = 0;
    unsigned check_month = 0;
    unsigned check_day = 0;
    civil_from_days(value, check_year, check_month, check_day);
    if (check_year != year || check_month != month || check_day != day) return false;
    days = value;
    return true;
}

std::string format_iso_date(int64_t days) {
    int year = 0;
    unsigned month = 0;
    unsigned day = 0;
    civil_from_days(days, year, month, day);
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02u-%02u", year, month, day);
    return std::string(buffer);
}

int64_t today_local() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return days_from_civil(local.tm_year + 1900, static_cast<unsigned>(local.tm_mon + 1),
                           static_cast<unsigned>(local.tm_mday));
}

}  // namespace studycards
