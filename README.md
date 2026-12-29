# studycards

A small spaced repetition flashcard tool for the terminal, written in C++17 with
no external dependencies. Cards live in plain text files, reviews follow the
SM-2 algorithm, and every deck has a stats view.

- Add cards one at a time or import them from a text file
- Review what is due today, grade each card 0-5
- SM-2 scheduling with an easiness factor per card
- Stats per deck: new, learning, mature, due, average ease, lapses
- Data in `~/.local/share/studycards`, one readable file per deck
- Unit tests for the scheduling logic, storage and import parsing

## Requirements

- A C++17 compiler (GCC 8+ or Clang 7+)
- CMake 3.16 or newer
- No third-party libraries

## Build

```sh
git clone https://github.com/auxdev2/studycards.git
cd studycards
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
```

The binary is `build/studycards`. Try it:

```sh
./build/studycards help
```

To install it system wide:

```sh
sudo cmake --install build
```

or, without root, into your home directory:

```sh
cmake --install build --prefix "$HOME/.local"
```

## Test

```sh
ctest --test-dir build --output-on-failure
```

The same tests run directly, which prints one line per test:

```sh
./build/studycards_tests
```

The suite covers the SM-2 scheduler (easiness formula, interval sequence,
failure reset, grade boundaries), the date helpers, deck storage round trips,
card file parsing and the stats counters.

## Usage

```text
studycards add <deck> <front> <back>     Add one card to a deck
studycards import <deck> <file>          Import cards from a text file
studycards review <deck> [--limit N]     Review the cards due today
studycards due [deck]                    Show how many cards are due
studycards stats [deck]                  Show statistics
studycards decks                         List decks
studycards export <deck>                 Print a deck as tab separated text
studycards help                          Show this help
```

A short session:

```sh
studycards add spanish "la casa" "the house"
studycards import spanish examples/spanish.txt
studycards review spanish
studycards stats spanish
```

`review` walks through the cards that are due today, oldest due date first. Press
Enter to reveal the answer, then grade your recall:

| Grade | Meaning | Effect |
| --- | --- | --- |
| 0 | total blackout | repeat tomorrow, ease drops sharply |
| 1 | wrong, familiar | repeat tomorrow |
| 2 | wrong, almost | repeat tomorrow |
| 3 | correct, with effort | interval grows |
| 4 | correct | interval grows, ease unchanged |
| 5 | perfect | interval grows, ease rises |

Type `s` to skip a card and `q` to end the session. Each grade is saved
immediately, so quitting halfway loses nothing.

## Card files

One card per line, with the front and back separated by a tab or by ` :: `:

```text
la casa	the house
el perro	the dog
la ciudad :: the city
```

Blank lines and lines starting with `#` are ignored. Lines without a separator,
or with an empty side, are skipped and counted in the import summary.

## Where the data lives

Decks are stored under `~/.local/share/studycards/decks/`, one file per deck,
named after a slug of the deck name (`spanish n5` becomes `spanish-n5.txt`).
The format is tab separated key/value lines with `\t`, `\n` and `\\` escaped, so
the files stay readable and diff friendly. Saves are atomic: the file is written
to a temporary file and renamed.

Two environment variables change the location:

- `XDG_DATA_HOME`: the base directory, `studycards` is appended (default
  `~/.local/share`)
- `STUDYCARDS_DATA_DIR`: the directory itself, used as is

## How the scheduling works

The scheduler implements SM-2, the algorithm behind early SuperMemo:

1. Every card has an easiness factor `EF`, starting at 2.5 and never dropping
   below 1.3.
2. A grade of 3 or more counts as a successful recall. The first success
   schedules the card 1 day out, the second 6 days, and every later success
   multiplies the previous interval by the updated `EF`.
3. A grade below 3 is a lapse: repetitions restart, the card comes back
   tomorrow, and the lapse counter goes up.
4. After every grade the easiness factor moves by
   `EF' = EF + (0.1 - (5-q) * (0.08 + (5-q) * 0.02))`, clamped at 1.3.

So a card you keep rating 5 stretches out quickly, while a card you keep failing
comes back every day with a lower ease.

## Arch Linux

Install the build tools:

```sh
sudo pacman -S --needed base-devel cmake git
```

Then build and install from source:

```sh
git clone https://github.com/auxdev2/studycards.git
cd studycards
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
sudo cmake --install build
```

`cmake --install` puts the binary in `/usr/local/bin`. To build a pacman package
instead, use the included `PKGBUILD`:

```sh
cd packaging
makepkg -si
```

The `PKGBUILD` downloads the `v1.0.0` release tarball, builds with CMake and runs
the test suite with `ctest` in `check()`. Remove the package later with
`sudo pacman -R studycards`.

## Layout

```text
src/date.*     civil date <-> days since the epoch, local today
src/sm2.*      card state and the SM-2 scheduler
src/store.*    deck files, data directory, atomic saves
src/stats.*    per deck counters
src/import.*   card file parsing
src/cli.*      commands and the review loop
tests/         unit tests with a small built-in harness
```

## License

MIT. See [LICENSE](LICENSE).
