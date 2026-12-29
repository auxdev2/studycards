#include "stats.h"

namespace studycards {

DeckStats compute_stats(const Deck& deck, int64_t today) {
    DeckStats stats;
    stats.deck = deck.name;
    stats.total = static_cast<int>(deck.cards.size());

    double ef_sum = 0.0;
    int reviewed = 0;
    for (const Card& card : deck.cards) {
        if (card.is_new()) {
            ++stats.new_cards;
        } else {
            ++reviewed;
            ef_sum += card.ef;
            if (card.interval >= 21) {
                ++stats.mature;
            } else {
                ++stats.learning;
            }
        }
        if (card.due <= today) ++stats.due_today;
        if (card.last_review == today) ++stats.reviews_today;
        stats.lapses += card.lapses;
    }
    if (reviewed > 0) stats.average_ef = ef_sum / reviewed;
    return stats;
}

}  // namespace studycards
