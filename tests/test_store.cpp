#include "store.h"
#include "test.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

namespace fs = std::filesystem;

using namespace studycards;

namespace {

class TempDataDir {
public:
    TempDataDir() {
        std::random_device device;
        std::mt19937 generator(device());
        const std::string name = "studycards-test-" + std::to_string(generator());
        path_ = (fs::temp_directory_path() / name).string();
        fs::create_directories(path_);
        setenv("STUDYCARDS_DATA_DIR", path_.c_str(), 1);
    }

    ~TempDataDir() {
        unsetenv("STUDYCARDS_DATA_DIR");
        std::error_code error;
        fs::remove_all(path_, error);
    }

    const std::string& path() const { return path_; }

private:
    std::string path_;
};

}  // namespace

SC_TEST(store_slugify_makes_safe_file_names) {
    SC_CHECK_EQ(slugify("Japanese N5"), std::string("japanese-n5"));
    SC_CHECK_EQ(slugify("  spaced   repetition  "), std::string("spaced-repetition"));
    SC_CHECK_EQ(slugify("../../etc/passwd"), std::string("etc-passwd"));
    SC_CHECK_EQ(slugify("C++ / C#"), std::string("c-c"));
    SC_CHECK_EQ(slugify(""), std::string("deck"));
    SC_CHECK_EQ(slugify("---"), std::string("deck"));
}

SC_TEST(store_data_dir_follows_the_override) {
    TempDataDir temp;
    SC_CHECK_EQ(data_dir(), temp.path());
    SC_CHECK_EQ(deck_path("japanese n5"), temp.path() + "/decks/japanese-n5.txt");
}

SC_TEST(store_missing_deck_loads_empty) {
    TempDataDir temp;
    const Deck deck = load_deck("nothing here");
    SC_CHECK_EQ(deck.name, std::string("nothing here"));
    SC_CHECK_EQ(static_cast<int>(deck.cards.size()), 0);
}

SC_TEST(store_round_trip_keeps_every_field) {
    TempDataDir temp;
    Deck deck;
    deck.name = "japanese n5";
    Card first;
    first.id = 7;
    first.front = "こんにちは";
    first.back = "hello\twith a tab\nand a newline \\ backslash";
    first.ef = 2.36;
    first.interval = 17;
    first.reps = 3;
    first.lapses = 1;
    first.due = 20833;
    first.last_review = 20816;
    deck.cards.push_back(first);

    Card second;
    second.id = 8;
    second.front = "front only";
    second.back = "back";
    deck.cards.push_back(second);

    save_deck(deck);
    const Deck loaded = load_deck("japanese n5");
    SC_CHECK_EQ(loaded.name, std::string("japanese n5"));
    SC_CHECK_EQ(static_cast<int>(loaded.cards.size()), 2);
    SC_CHECK_EQ(loaded.cards[0].id, static_cast<long long>(7));
    SC_CHECK_EQ(loaded.cards[0].front, std::string("こんにちは"));
    SC_CHECK_EQ(loaded.cards[0].back, std::string("hello\twith a tab\nand a newline \\ backslash"));
    SC_CHECK_NEAR(loaded.cards[0].ef, 2.36, 1e-9);
    SC_CHECK_EQ(loaded.cards[0].interval, 17);
    SC_CHECK_EQ(loaded.cards[0].reps, 3);
    SC_CHECK_EQ(loaded.cards[0].lapses, 1);
    SC_CHECK_EQ(loaded.cards[0].due, static_cast<int64_t>(20833));
    SC_CHECK_EQ(loaded.cards[0].last_review, static_cast<int64_t>(20816));
    SC_CHECK_EQ(loaded.cards[1].last_review, static_cast<int64_t>(-1));
    SC_CHECK(loaded.cards[1].is_new());
}

SC_TEST(store_save_is_repeatable_and_overwrites) {
    TempDataDir temp;
    Deck deck;
    deck.name = "verbs";
    Card card;
    card.id = 1;
    card.front = "a";
    card.back = "b";
    deck.cards.push_back(card);
    save_deck(deck);
    save_deck(deck);
    SC_CHECK_EQ(static_cast<int>(load_deck("verbs").cards.size()), 1);
    SC_CHECK(!fs::exists(deck_path("verbs") + ".tmp"));
}

SC_TEST(store_lists_decks_sorted) {
    TempDataDir temp;
    for (const char* name : {"zulu", "alpha", "mike"}) {
        Deck deck;
        deck.name = name;
        save_deck(deck);
    }
    const std::vector<std::string> names = list_decks();
    SC_CHECK_EQ(static_cast<int>(names.size()), 3);
    SC_CHECK_EQ(names[0], std::string("alpha"));
    SC_CHECK_EQ(names[1], std::string("mike"));
    SC_CHECK_EQ(names[2], std::string("zulu"));
}

SC_TEST(store_next_card_id_is_max_plus_one) {
    Deck deck;
    SC_CHECK_EQ(next_card_id(deck), static_cast<long long>(1));
    Card a;
    a.id = 4;
    Card b;
    b.id = 9;
    deck.cards.push_back(a);
    deck.cards.push_back(b);
    SC_CHECK_EQ(next_card_id(deck), static_cast<long long>(10));
}

SC_TEST(store_ignores_unknown_lines_and_bad_values) {
    TempDataDir temp;
    const fs::path path = deck_path("manual");
    fs::create_directories(path.parent_path());
    {
        std::ofstream out(path);
        out << "studycards-deck\t1\n";
        out << "deck\tmanual\n";
        out << "garbage line without tab\n";
        out << "card\n";
        out << "id\tnot-a-number\n";
        out << "front\tkept\n";
        out << "back\tkept too\n";
        out << "ef\t2.5\n";
        out << "due\tnot-a-date\n";
    }
    const Deck deck = load_deck("manual");
    SC_CHECK_EQ(static_cast<int>(deck.cards.size()), 1);
    SC_CHECK_EQ(deck.cards[0].front, std::string("kept"));
    SC_CHECK_EQ(deck.cards[0].id, static_cast<long long>(0));
}
