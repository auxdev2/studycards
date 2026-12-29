#pragma once

#include <cstdint>
#include <string>

#include "store.h"

namespace studycards {

struct DeckStats {
    std::string deck;
    int total = 0;
    int new_cards = 0;
    int due_today = 0;
    int learning = 0;      // reviewed, interval below 21 days
    int mature = 0;        // interval of 21 days or more
    double average_ef = 0; // over reviewed cards
    int reviews_today = 0;
    int lapses = 0;
};

DeckStats compute_stats(const Deck& deck, int64_t today);

}  // namespace studycards
