#include "date.h"
#include "test.h"

using namespace studycards;

SC_TEST(date_epoch_origin) {
    SC_CHECK_EQ(days_from_civil(1970, 1, 1), static_cast<int64_t>(0));
    SC_CHECK_EQ(days_from_civil(1970, 1, 2), static_cast<int64_t>(1));
    SC_CHECK_EQ(days_from_civil(1969, 12, 31), static_cast<int64_t>(-1));
}

SC_TEST(date_known_values) {
    // Checked against Python: datetime.date(2000, 3, 1).toordinal() - epoch.
    SC_CHECK_EQ(days_from_civil(2000, 3, 1), static_cast<int64_t>(11017));
    SC_CHECK_EQ(days_from_civil(2024, 2, 29), static_cast<int64_t>(19782));
    SC_CHECK_EQ(days_from_civil(2026, 12, 29), static_cast<int64_t>(20816));
}

SC_TEST(date_civil_round_trip) {
    for (int year = 1900; year <= 2100; year += 7) {
        for (unsigned month = 1; month <= 12; ++month) {
            for (unsigned day = 1; day <= 28; day += 3) {
                const int64_t value = days_from_civil(year, month, day);
                int back_year = 0;
                unsigned back_month = 0;
                unsigned back_day = 0;
                civil_from_days(value, back_year, back_month, back_day);
                SC_CHECK_EQ(back_year, year);
                SC_CHECK_EQ(back_month, month);
                SC_CHECK_EQ(back_day, day);
            }
        }
    }
}

SC_TEST(date_iso_parse_and_format) {
    int64_t days = 0;
    SC_CHECK(parse_iso_date("2026-12-29", days));
    SC_CHECK_EQ(days, static_cast<int64_t>(20816));
    SC_CHECK_EQ(format_iso_date(days), std::string("2026-12-29"));
    SC_CHECK_EQ(format_iso_date(0), std::string("1970-01-01"));
    SC_CHECK_EQ(format_iso_date(-1), std::string("1969-12-31"));
}

SC_TEST(date_rejects_bad_input) {
    int64_t days = 12345;
    SC_CHECK(!parse_iso_date("", days));
    SC_CHECK(!parse_iso_date("2026-12-9", days));
    SC_CHECK(!parse_iso_date("2026/12/09", days));
    SC_CHECK(!parse_iso_date("2026-13-01", days));
    SC_CHECK(!parse_iso_date("2026-02-30", days));
    SC_CHECK(!parse_iso_date("abcd-ef-gh", days));
    SC_CHECK_EQ(days, static_cast<int64_t>(12345));
}

SC_TEST(date_today_is_sane) {
    const int64_t today = today_local();
    // Somewhere between 2024-01-01 and 2100-01-01.
    SC_CHECK(today > 19700);
    SC_CHECK(today < 47482);
    int year = 0;
    unsigned month = 0;
    unsigned day = 0;
    civil_from_days(today, year, month, day);
    SC_CHECK(year >= 2024);
    SC_CHECK(month >= 1 && month <= 12);
    SC_CHECK(day >= 1 && day <= 31);
}
