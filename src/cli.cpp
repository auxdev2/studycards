#include "cli.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "date.h"
#include "import.h"
#include "sm2.h"
#include "stats.h"
#include "store.h"

namespace studycards {
namespace {

const char* kUsage =
    "studycards - spaced repetition flashcards for the terminal\n"
    "\n"
    "Usage:\n"
    "  studycards add <deck> <front> <back>     Add one card to a deck\n"
    "  studycards import <deck> <file>          Import cards from a text file\n"
    "  studycards review <deck> [--limit N]     Review the cards due today\n"
    "  studycards due [deck]                    Show how many cards are due\n"
    "  studycards stats [deck]                  Show statistics\n"
    "  studycards decks                         List decks\n"
    "  studycards export <deck>                 Print a deck as tab separated text\n"
    "  studycards help                          Show this help\n"
    "\n"
    "Card files: one card per line, \"front<TAB>back\" or \"front :: back\".\n"
    "Blank lines and lines starting with # are ignored.\n"
    "\n"
    "Data lives in ~/.local/share/studycards (or $XDG_DATA_HOME/studycards,\n"
    "or $STUDYCARDS_DATA_DIR when set).\n";

std::string trim(const std::string& text) {
    const char* whitespace = " \t\r\n";
    const std::size_t begin = text.find_first_not_of(whitespace);
    if (begin == std::string::npos) return "";
    const std::size_t end = text.find_last_not_of(whitespace);
    return text.substr(begin, end - begin + 1);
}

std::string export_escape(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '\t': out += "\\t"; break;
            case '\n': out += "\\n"; break;
            default: out += c; break;
        }
    }
    return out;
}

std::string plural(int count) { return count == 1 ? "" : "s"; }

int64_t earliest_due(const Deck& deck) {
    int64_t earliest = deck.cards.front().due;
    for (const Card& card : deck.cards) earliest = std::min(earliest, card.due);
    return earliest;
}

int cmd_add(const std::vector<std::string>& args) {
    if (args.size() != 3) {
        std::cerr << "usage: studycards add <deck> <front> <back>\n";
        return 1;
    }
    Deck deck = load_deck(args[0]);
    Card card;
    card.id = next_card_id(deck);
    card.front = args[1];
    card.back = args[2];
    card.due = today_local();
    deck.cards.push_back(card);
    save_deck(deck);
    std::cout << "Added card " << card.id << " to '" << deck.name << "' (" << deck.cards.size()
              << " card" << plural(static_cast<int>(deck.cards.size())) << ")\n";
    return 0;
}

int cmd_import(const std::vector<std::string>& args) {
    if (args.size() != 2) {
        std::cerr << "usage: studycards import <deck> <file>\n";
        return 1;
    }
    std::ifstream in(args[1]);
    if (!in) {
        std::cerr << "cannot open " << args[1] << "\n";
        return 2;
    }
    const ImportResult parsed = parse_card_file(in);
    if (parsed.rows.empty()) {
        std::cerr << "no cards found in " << args[1] << "\n";
        return 2;
    }
    Deck deck = load_deck(args[0]);
    const int64_t today = today_local();
    for (const auto& row : parsed.rows) {
        Card card;
        card.id = next_card_id(deck);
        card.front = row.first;
        card.back = row.second;
        card.due = today;
        deck.cards.push_back(card);
    }
    save_deck(deck);
    std::cout << "Imported " << parsed.rows.size() << " card" << plural(static_cast<int>(parsed.rows.size()))
              << " into '" << deck.name << "'";
    if (parsed.skipped > 0) std::cout << " (" << parsed.skipped << " line" << plural(parsed.skipped) << " skipped)";
    std::cout << ". The deck now has " << deck.cards.size() << " card"
              << plural(static_cast<int>(deck.cards.size())) << ".\n";
    return 0;
}

int cmd_review(const std::vector<std::string>& args) {
    std::string name;
    long limit = -1;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--limit") {
            if (i + 1 >= args.size()) {
                std::cerr << "--limit needs a number\n";
                return 1;
            }
            try {
                limit = std::stol(args[++i]);
            } catch (const std::exception&) {
                std::cerr << "--limit needs a number\n";
                return 1;
            }
            if (limit < 0) {
                std::cerr << "--limit needs a number of 0 or more\n";
                return 1;
            }
        } else if (name.empty()) {
            name = args[i];
        } else {
            std::cerr << "usage: studycards review <deck> [--limit N]\n";
            return 1;
        }
    }
    if (name.empty()) {
        std::cerr << "usage: studycards review <deck> [--limit N]\n";
        return 1;
    }

    Deck deck = load_deck(name);
    const int64_t today = today_local();
    std::vector<Card*> queue;
    for (Card& card : deck.cards) {
        if (card.due <= today) queue.push_back(&card);
    }
    std::sort(queue.begin(), queue.end(), [](const Card* a, const Card* b) {
        if (a->due != b->due) return a->due < b->due;
        return a->id < b->id;
    });
    if (limit >= 0 && static_cast<long>(queue.size()) > limit) {
        queue.resize(static_cast<std::size_t>(limit));
    }

    if (queue.empty()) {
        std::cout << "Nothing due in '" << deck.name << "'";
        if (deck.cards.empty()) {
            std::cout << " (the deck is empty).\n";
        } else {
            std::cout << ". Next review due " << format_iso_date(earliest_due(deck)) << ".\n";
        }
        return 0;
    }

    std::cout << "Reviewing " << queue.size() << " card" << plural(static_cast<int>(queue.size())) << " in '"
              << deck.name << "'\n\n";

    int reviewed = 0;
    bool stop = false;
    for (std::size_t i = 0; i < queue.size() && !stop; ++i) {
        Card& card = *queue[i];
        std::cout << "Card " << (i + 1) << "/" << queue.size() << "  [id " << card.id << "]\n";
        std::cout << "  " << card.front << "\n\n";
        std::cout << "[Enter] show answer, s skip, q quit: " << std::flush;

        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            break;
        }
        std::string answer = trim(line);
        if (answer == "q") break;
        if (answer == "s") {
            std::cout << "  skipped\n\n";
            continue;
        }

        std::cout << "  " << card.back << "\n\n";
        bool graded = false;
        while (!graded && !stop) {
            std::cout << "Grade 0-5 (0 again, 3 ok, 5 easy; s skip, q quit): " << std::flush;
            if (!std::getline(std::cin, line)) {
                std::cout << "\n";
                stop = true;
                break;
            }
            answer = trim(line);
            if (answer == "q") {
                stop = true;
                break;
            }
            if (answer == "s") break;
            if (answer.size() == 1 && answer[0] >= '0' && answer[0] <= '5') {
                apply_review(card, answer[0] - '0', today);
                save_deck(deck);
                ++reviewed;
                graded = true;
                std::cout << "  -> next review in " << card.interval << " day" << plural(card.interval) << " ("
                          << format_iso_date(card.due) << ")\n\n";
            } else {
                std::cout << "  please type a number from 0 to 5, s or q\n";
            }
        }
    }

    std::cout << "Reviewed " << reviewed << " card" << plural(reviewed) << ".\n";
    if (!deck.cards.empty()) {
        std::cout << "Next review due " << format_iso_date(earliest_due(deck)) << ".\n";
    }
    return 0;
}

int cmd_due(const std::vector<std::string>& args) {
    const int64_t today = today_local();
    if (args.size() > 1) {
        std::cerr << "usage: studycards due [deck]\n";
        return 1;
    }
    if (args.size() == 1) {
        const Deck deck = load_deck(args[0]);
        const DeckStats stats = compute_stats(deck, today);
        std::cout << deck.name << ": " << stats.due_today << " due of " << stats.total << " ("
                  << stats.new_cards << " new)\n";
        return 0;
    }
    const std::vector<std::string> names = list_decks();
    if (names.empty()) {
        std::cout << "No decks yet. Add one with: studycards add <deck> <front> <back>\n";
        return 0;
    }
    int total_due = 0;
    for (const std::string& name : names) {
        const Deck deck = load_deck(name);
        const DeckStats stats = compute_stats(deck, today);
        total_due += stats.due_today;
        std::cout << deck.name << ": " << stats.due_today << " due of " << stats.total << " ("
                  << stats.new_cards << " new)\n";
    }
    std::cout << "Total due: " << total_due << "\n";
    return 0;
}

void print_stats_block(const DeckStats& stats) {
    std::cout << "Deck: " << stats.deck << "\n";
    std::cout << std::left;
    std::cout << "  " << std::setw(16) << "cards" << stats.total << "\n";
    std::cout << "  " << std::setw(16) << "new" << stats.new_cards << "\n";
    std::cout << "  " << std::setw(16) << "due today" << stats.due_today << "\n";
    std::cout << "  " << std::setw(16) << "learning" << stats.learning << "\n";
    std::cout << "  " << std::setw(16) << "mature" << stats.mature << "\n";
    std::cout << "  " << std::setw(16) << "average ease" << std::fixed << std::setprecision(2)
              << stats.average_ef << std::defaultfloat << "\n";
    std::cout << "  " << std::setw(16) << "reviews today" << stats.reviews_today << "\n";
    std::cout << "  " << std::setw(16) << "lapses" << stats.lapses << "\n";
}

int cmd_stats(const std::vector<std::string>& args) {
    const int64_t today = today_local();
    if (args.size() > 1) {
        std::cerr << "usage: studycards stats [deck]\n";
        return 1;
    }
    if (args.size() == 1) {
        print_stats_block(compute_stats(load_deck(args[0]), today));
        return 0;
    }

    const std::vector<std::string> names = list_decks();
    if (names.empty()) {
        std::cout << "No decks yet. Add one with: studycards add <deck> <front> <back>\n";
        return 0;
    }
    std::cout << std::left << std::setw(24) << "deck" << std::right << std::setw(7) << "cards"
              << std::setw(6) << "new" << std::setw(6) << "due" << std::setw(10) << "learning"
              << std::setw(8) << "mature" << std::setw(7) << "ease" << "\n";
    for (const std::string& name : names) {
        const DeckStats stats = compute_stats(load_deck(name), today);
        std::cout << std::left << std::setw(24) << stats.deck << std::right << std::setw(7) << stats.total
                  << std::setw(6) << stats.new_cards << std::setw(6) << stats.due_today << std::setw(10)
                  << stats.learning << std::setw(8) << stats.mature << std::setw(7) << std::fixed
                  << std::setprecision(2) << stats.average_ef << std::defaultfloat << "\n";
    }
    return 0;
}

int cmd_decks(const std::vector<std::string>& args) {
    if (!args.empty()) {
        std::cerr << "usage: studycards decks\n";
        return 1;
    }
    const std::vector<std::string> names = list_decks();
    if (names.empty()) {
        std::cout << "No decks yet. Add one with: studycards add <deck> <front> <back>\n";
        return 0;
    }
    const int64_t today = today_local();
    for (const std::string& name : names) {
        const DeckStats stats = compute_stats(load_deck(name), today);
        std::cout << stats.deck << "  (" << stats.total << " cards, " << stats.due_today << " due)\n";
    }
    return 0;
}

int cmd_export(const std::vector<std::string>& args) {
    if (args.size() != 1) {
        std::cerr << "usage: studycards export <deck>\n";
        return 1;
    }
    const Deck deck = load_deck(args[0]);
    if (deck.cards.empty()) {
        std::cerr << "deck '" << deck.name << "' is empty or does not exist\n";
        return 2;
    }
    for (const Card& card : deck.cards) {
        std::cout << export_escape(card.front) << "\t" << export_escape(card.back) << "\n";
    }
    return 0;
}

}  // namespace

int run(int argc, char** argv) {
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) args.emplace_back(argv[i]);
    if (args.empty() || args[0] == "help" || args[0] == "--help" || args[0] == "-h") {
        std::cout << kUsage;
        return 0;
    }

    const std::string command = args[0];
    const std::vector<std::string> rest(args.begin() + 1, args.end());
    try {
        if (command == "add") return cmd_add(rest);
        if (command == "import") return cmd_import(rest);
        if (command == "review") return cmd_review(rest);
        if (command == "due") return cmd_due(rest);
        if (command == "stats") return cmd_stats(rest);
        if (command == "decks") return cmd_decks(rest);
        if (command == "export") return cmd_export(rest);
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << "\n";
        return 2;
    }

    std::cerr << "unknown command: " << command << "\n\n" << kUsage;
    return 1;
}

}  // namespace studycards
