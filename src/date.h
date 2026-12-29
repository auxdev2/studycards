#pragma once

#include <cstdint>
#include <string>

namespace studycards {

// Days since 1970-01-01 for a proleptic Gregorian date.
// Algorithm from Howard Hinnant's "chrono-Compatible Low-Level Date Algorithms".
int64_t days_from_civil(int year, unsigned month, unsigned day);
void civil_from_days(int64_t days, int& year, unsigned& month, unsigned& day);

// "YYYY-MM-DD" <-> days since the epoch. parse returns false on bad input.
bool parse_iso_date(const std::string& text, int64_t& days);
std::string format_iso_date(int64_t days);

// Today's date in local time, as days since the epoch.
int64_t today_local();

}  // namespace studycards
