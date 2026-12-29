#include "stats.h"
#include "test.h"

using namespace studycards;

namespace {

Card make_card(long long id, int interval, double ef, int reps, int lapses, int64_t due,
               int64_t last_review) {
    Card card;
    card.id = id;
    card.front = "f" + std::to_string(id);
    card.back = "b" + std::to_string(id);
    card.interval = interval;
    card.ef = ef;
    card.reps = reps;
    card.lapses = lapses;
    card.due = due;
    card.last_review = last_review;
    return card;
}

}  // namespace

SC_TEST(stats_counts_new_learning_mature_and_due) {
    Deck deck;
    deck.name = "mixed";
    const int64_t today = 20816;
    deck.cards.push_back(make_card(1, 0, 2.5, 0, 0, today, -1));       // new, due today
    deck.cards.push_back(make_card(2, 3, 2.5, 1, 0, today + 3, today)); // learning, not due
    deck.cards.push_back(make_card(3, 30, 2.2, 5, 1, today, today - 30)); // mature, due
    deck.cards.push_back(make_card(4, 21, 2.0, 4, 2, today - 1, today - 21)); // mature, overdue

    const DeckStats stats = compute_stats(deck, today);
    SC_CHECK_EQ(stats.total, 4);
    SC_CHECK_EQ(stats.new_cards, 1);
    SC_CHECK_EQ(stats.learning, 1);
    SC_CHECK_EQ(stats.mature, 2);
    SC_CHECK_EQ(stats.due_today, 3);
    SC_CHECK_EQ(stats.reviews_today, 1);
    SC_CHECK_EQ(stats.lapses, 3);
    SC_CHECK_NEAR(stats.average_ef, (2.5 + 2.2 + 2.0) / 3.0, 1e-9);
}

SC_TEST(stats_empty_deck_is_all_zero) {
    Deck deck;
    deck.name = "empty";
    const DeckStats stats = compute_stats(deck, 20816);
    SC_CHECK_EQ(stats.total, 0);
    SC_CHECK_EQ(stats.due_today, 0);
    SC_CHECK_NEAR(stats.average_ef, 0.0, 1e-9);
}

SC_TEST(stats_new_cards_are_due_but_not_reviewed) {
    Deck deck;
    deck.name = "new";
    deck.cards.push_back(make_card(1, 0, 2.5, 0, 0, 20816, -1));
    const DeckStats stats = compute_stats(deck, 20816);
    SC_CHECK_EQ(stats.new_cards, 1);
    SC_CHECK_EQ(stats.due_today, 1);
    SC_CHECK_EQ(stats.reviews_today, 0);
    SC_CHECK_EQ(stats.learning, 0);
    SC_CHECK_EQ(stats.mature, 0);
}
