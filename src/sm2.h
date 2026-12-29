#pragma once

#include <cstdint>
#include <string>

namespace studycards {

// A single flashcard plus its SM-2 scheduling state.
struct Card {
    long long id = 0;
    std::string front;
    std::string back;
    double ef = 2.5;            // easiness factor, never below 1.3
    int interval = 0;           // days until the next review
    int reps = 0;               // consecutive successful reviews
    int lapses = 0;             // times the card was forgotten after being learned
    int64_t due = 0;            // days since the epoch
    int64_t last_review = -1;   // days since the epoch, -1 when never reviewed

    bool is_new() const { return last_review < 0; }
};

// The result of one SM-2 step. Pure: the input card is not modified.
struct ReviewOutcome {
    int interval = 0;
    double ef = 2.5;
    int reps = 0;
    int lapses = 0;
    bool lapsed = false;  // quality < 3, repetitions restart from zero
};

// Applies one SM-2 repetition with quality 0..5 and returns the new state.
// Throws std::invalid_argument when quality is outside 0..5.
ReviewOutcome schedule_sm2(const Card& card, int quality);

// Grades a card, writes the new state back and sets its due date to
// today + interval days.
void apply_review(Card& card, int quality, int64_t today);

}  // namespace studycards
