#include "sm2.h"
#include "test.h"

#include <stdexcept>

using namespace studycards;

namespace {

Card fresh_card() {
    Card card;
    card.id = 1;
    card.front = "question";
    card.back = "answer";
    card.ef = 2.5;
    card.interval = 0;
    card.reps = 0;
    card.due = 0;
    card.last_review = -1;
    return card;
}

}  // namespace

SC_TEST(sm2_new_card_quality_4_keeps_ease_and_schedules_one_day) {
    const Card card = fresh_card();
    const ReviewOutcome outcome = schedule_sm2(card, 4);
    SC_CHECK_EQ(outcome.reps, 1);
    SC_CHECK_EQ(outcome.interval, 1);
    SC_CHECK_NEAR(outcome.ef, 2.5, 1e-9);
    SC_CHECK_EQ(outcome.lapses, 0);
    SC_CHECK(!outcome.lapsed);
}

SC_TEST(sm2_easiness_formula_matches_the_paper) {
    const Card card = fresh_card();
    SC_CHECK_NEAR(schedule_sm2(card, 5).ef, 2.6, 1e-9);
    SC_CHECK_NEAR(schedule_sm2(card, 3).ef, 2.36, 1e-9);
    SC_CHECK_NEAR(schedule_sm2(card, 2).ef, 2.18, 1e-9);
    SC_CHECK_NEAR(schedule_sm2(card, 0).ef, 1.7, 1e-9);
}

SC_TEST(sm2_easiness_never_drops_below_1_3) {
    Card card = fresh_card();
    card.ef = 1.35;
    const ReviewOutcome outcome = schedule_sm2(card, 0);
    SC_CHECK_NEAR(outcome.ef, 1.3, 1e-9);
    card.ef = 1.3;
    SC_CHECK_NEAR(schedule_sm2(card, 0).ef, 1.3, 1e-9);
}

SC_TEST(sm2_interval_sequence_is_1_6_then_ease_scaled) {
    Card card = fresh_card();

    ReviewOutcome first = schedule_sm2(card, 5);
    SC_CHECK_EQ(first.interval, 1);
    SC_CHECK_EQ(first.reps, 1);
    SC_CHECK_NEAR(first.ef, 2.6, 1e-9);

    card.ef = first.ef;
    card.interval = first.interval;
    card.reps = first.reps;

    ReviewOutcome second = schedule_sm2(card, 5);
    SC_CHECK_EQ(second.interval, 6);
    SC_CHECK_EQ(second.reps, 2);
    SC_CHECK_NEAR(second.ef, 2.7, 1e-9);

    card.ef = second.ef;
    card.interval = second.interval;
    card.reps = second.reps;

    ReviewOutcome third = schedule_sm2(card, 5);
    SC_CHECK_EQ(third.reps, 3);
    SC_CHECK_NEAR(third.ef, 2.8, 1e-9);
    SC_CHECK_EQ(third.interval, 17);  // round(6 * 2.8)
}

SC_TEST(sm2_failure_resets_repetitions_and_counts_a_lapse) {
    Card card = fresh_card();
    card.ef = 2.5;
    card.interval = 30;
    card.reps = 4;
    card.lapses = 2;

    const ReviewOutcome outcome = schedule_sm2(card, 1);
    SC_CHECK(outcome.lapsed);
    SC_CHECK_EQ(outcome.reps, 0);
    SC_CHECK_EQ(outcome.interval, 1);
    SC_CHECK_EQ(outcome.lapses, 3);
    SC_CHECK_NEAR(outcome.ef, 1.96, 1e-9);  // 2.5 - 0.54 for quality 1
}

SC_TEST(sm2_grade_boundary_three_is_success_two_is_failure) {
    Card card = fresh_card();
    card.reps = 2;
    card.interval = 6;
    const ReviewOutcome good = schedule_sm2(card, 3);
    SC_CHECK(!good.lapsed);
    SC_CHECK_EQ(good.reps, 3);

    const ReviewOutcome again = schedule_sm2(card, 2);
    SC_CHECK(again.lapsed);
    SC_CHECK_EQ(again.reps, 0);
}

SC_TEST(sm2_rejects_out_of_range_grades) {
    const Card card = fresh_card();
    bool threw = false;
    try {
        schedule_sm2(card, 6);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    SC_CHECK(threw);

    threw = false;
    try {
        schedule_sm2(card, -1);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    SC_CHECK(threw);
}

SC_TEST(sm2_apply_review_sets_due_date_and_state) {
    Card card = fresh_card();
    const int64_t today = 20816;  // 2026-12-29
    apply_review(card, 5, today);
    SC_CHECK_EQ(card.last_review, today);
    SC_CHECK_EQ(card.due, today + 1);
    SC_CHECK_EQ(card.interval, 1);
    SC_CHECK_EQ(card.reps, 1);
    SC_CHECK_NEAR(card.ef, 2.6, 1e-9);
    SC_CHECK(!card.is_new());

    apply_review(card, 5, today + 1);
    SC_CHECK_EQ(card.interval, 6);
    SC_CHECK_EQ(card.due, today + 7);
}

SC_TEST(sm2_third_repetition_never_returns_zero_days) {
    Card card = fresh_card();
    card.ef = 1.3;
    card.interval = 1;
    card.reps = 2;
    const ReviewOutcome outcome = schedule_sm2(card, 3);
    SC_CHECK(outcome.interval >= 1);
}

SC_TEST(sm2_schedule_is_monotonic_for_repeated_success) {
    Card card = fresh_card();
    int64_t today = 20816;
    int previous_interval = 0;
    for (int i = 0; i < 8; ++i) {
        apply_review(card, 5, today);
        SC_CHECK(card.interval > previous_interval);
        SC_CHECK_EQ(card.due, today + card.interval);
        previous_interval = card.interval;
        today = card.due;
    }
    SC_CHECK_EQ(card.reps, 8);
    SC_CHECK_EQ(card.lapses, 0);
}
