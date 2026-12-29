#include "import.h"
#include "test.h"

using namespace studycards;

SC_TEST(import_reads_tab_separated_lines) {
    const ImportResult result = parse_card_text("hola\thello\nadios\tgoodbye\n");
    SC_CHECK_EQ(static_cast<int>(result.rows.size()), 2);
    SC_CHECK_EQ(result.rows[0].first, std::string("hola"));
    SC_CHECK_EQ(result.rows[0].second, std::string("hello"));
    SC_CHECK_EQ(result.rows[1].first, std::string("adios"));
    SC_CHECK_EQ(result.skipped, 0);
}

SC_TEST(import_reads_double_colon_separator) {
    const ImportResult result = parse_card_text("capital of France :: Paris\n");
    SC_CHECK_EQ(static_cast<int>(result.rows.size()), 1);
    SC_CHECK_EQ(result.rows[0].first, std::string("capital of France"));
    SC_CHECK_EQ(result.rows[0].second, std::string("Paris"));
}

SC_TEST(import_skips_comments_blank_lines_and_junk) {
    const ImportResult result = parse_card_text(
        "# a comment\n"
        "\n"
        "   \n"
        "one\ttwo\n"
        "no separator here\n"
        "empty front\t\n"
        "\tempty back\n");
    SC_CHECK_EQ(static_cast<int>(result.rows.size()), 1);
    SC_CHECK_EQ(result.skipped, 3);
}

SC_TEST(import_trims_whitespace_and_handles_crlf) {
    const ImportResult result = parse_card_text("  front value \t back value  \r\n");
    SC_CHECK_EQ(static_cast<int>(result.rows.size()), 1);
    SC_CHECK_EQ(result.rows[0].first, std::string("front value"));
    SC_CHECK_EQ(result.rows[0].second, std::string("back value"));
}

SC_TEST(import_prefers_tab_over_double_colon) {
    const ImportResult result = parse_card_text("a::b\tc::d\n");
    SC_CHECK_EQ(result.rows[0].first, std::string("a::b"));
    SC_CHECK_EQ(result.rows[0].second, std::string("c::d"));
}

SC_TEST(import_keeps_internal_spaces) {
    const ImportResult result = parse_card_text("what  is   this\t spaced   out \n");
    SC_CHECK_EQ(result.rows[0].first, std::string("what  is   this"));
    SC_CHECK_EQ(result.rows[0].second, std::string("spaced   out"));
}

SC_TEST(import_empty_input_gives_no_rows) {
    const ImportResult result = parse_card_text("");
    SC_CHECK_EQ(static_cast<int>(result.rows.size()), 0);
    SC_CHECK_EQ(result.skipped, 0);
}
