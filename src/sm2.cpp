#include "sm2.h"

#include <cmath>
#include <stdexcept>

namespace studycards {

ReviewOutcome schedule_sm2(const Card& card, int quality) {
    if (quality < 0 || quality > 5) {
        throw std::invalid_argument("SM-2 quality must be between 0 and 5");
    }

    ReviewOutcome out;
    // SM-2 easiness update: EF' = EF + (0.1 - (5-q) * (0.08 + (5-q) * 0.02))
    const double delta = 0.1 - (5 - quality) * (0.08 + (5 - quality) * 0.02);
    double ef = card.ef + delta;
    if (ef < 1.3) ef = 1.3;
    out.ef = ef;

    if (quality < 3) {
        // Forgotten: start the repetition sequence over, review again tomorrow.
        out.reps = 0;
        out.interval = 1;
        out.lapses = card.lapses + 1;
        out.lapsed = true;
        return out;
    }

    out.reps = card.reps + 1;
    out.lapses = card.lapses;
    out.lapsed = false;
    if (out.reps == 1) {
        out.interval = 1;
    } else if (out.reps == 2) {
        out.interval = 6;
    } else {
        out.interval = static_cast<int>(std::lround(card.interval * ef));
        if (out.interval < 1) out.interval = 1;
    }
    return out;
}

void apply_review(Card& card, int quality, int64_t today) {
    const ReviewOutcome outcome = schedule_sm2(card, quality);
    card.ef = outcome.ef;
    card.interval = outcome.interval;
    card.reps = outcome.reps;
    card.lapses = outcome.lapses;
    card.last_review = today;
    card.due = today + outcome.interval;
}

}  // namespace studycards
