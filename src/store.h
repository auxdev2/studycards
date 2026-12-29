#pragma once

#include <string>
#include <vector>

#include "sm2.h"

namespace studycards {

struct Deck {
    std::string name;
    std::vector<Card> cards;
};

// Directory holding the deck files:
// $STUDYCARDS_DATA_DIR, else $XDG_DATA_HOME/studycards,
// else ~/.local/share/studycards.
std::string data_dir();

// File system safe form of a deck name, used as the file name.
std::string slugify(const std::string& name);

// Full path of the file that stores a deck.
std::string deck_path(const std::string& deck_name);

// Loads a deck, returning an empty deck when it does not exist yet.
Deck load_deck(const std::string& name);

// Writes a deck atomically (temp file + rename), creating directories.
void save_deck(const Deck& deck);

// Deck names found on disk, sorted.
std::vector<std::string> list_decks();

// Smallest unused card id for a deck.
long long next_card_id(const Deck& deck);

}  // namespace studycards
