# Agentic Programming Lab: Blackjack in C++

**Repository folder:** https://github.com/tamish-rand/Object-Oriented-Programming/tree/main/Agentic-Programming

A single-player blackjack game against a computer dealer, playable in a graphical window (raylib) or in the console, built by three AI coding agents (Developer, Evaluator, Tester) working from a development document. I acted as the architect and programmer in the loop. The rules follow [Bicycle Cards](https://bicyclecards.com/how-to-play/blackjack), and [247blackjack.com](https://www.247blackjack.com/) is an example of the game.

## How to Run

Requires MSYS2 UCRT64 with g++ (C++17) and raylib (`pacman -S mingw-w64-ucrt-x86_64-raylib`).

```
cd Agentic-Programming
bash build.sh             # builds blackjack_gui.exe and blackjack.exe, and copies the DLLs the GUI needs
./blackjack_gui.exe       # graphical version (or double-click it in File Explorer)
./blackjack.exe           # console version
```

**Graphical version:** click chip buttons (+10, +25, +100, +500) to build a bet, then **Deal**. Use the **Hit / Stand / Double / Split** buttons, or the keys **H / S / D / P**. **Enter** deals or starts the next round. Buttons are greyed out when a move is illegal. **F12** saves a screenshot to `images/`. `./blackjack_gui.exe --autoplay 50` plays 50 rounds by itself while checking the rules every frame.

**Console version:** enter a bet (10-500), then **H** hit, **S** stand, **D** double down, **P** split. After each round, **Y** plays again and **Q** quits. An optional seed (`./blackjack 7`) gives a repeatable shuffle.

To run the tests:
```
g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_tests tests/test_blackjack.cpp src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp src/InputHandler.cpp src/Game.cpp
g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_table_tests tests/test_table.cpp src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp
./tests/run_tests
./tests/run_table_tests
bash tests/blackbox.sh
```

## Folder Contents

| Path | What it is |
|---|---|
| [DevelopmentDoc.md](DevelopmentDoc.md) | Development document: purpose, design, UML class diagram, requirements, failure conditions, priorities, agent specifications |
| [src/](src/) | Game model and console version, one `.h`/`.cpp` pair per class |
| [gui/](gui/) | Graphical version (raylib): `GuiGame`, `TableView`, `CardRenderer`, `Button`, `AutoPlayer`, `ScreenshotSaver` |
| [build.sh](build.sh) | Builds both versions and copies the GUI's DLLs |
| [tests/](tests/) | Tester agent's unit tests, black-box script, and output transcripts |
| [logs/developer_log.md](logs/developer_log.md) | Developer agent: why each design decision was made |
| [logs/evaluator_log.md](logs/evaluator_log.md) | Evaluator agent: requirement-by-requirement checklist and issues |
| [logs/tester_log.md](logs/tester_log.md) | Tester agent: every test with PASS/FAIL |
| [images/](images/) | Screenshots of the game running |

## OOP Design (SRP and ISP)

Each class has one responsibility: `Card`, `Shoe` (owns all 312 cards), `Hand` (scoring), `InputHandler` (all input validation), and `Game` (round flow). `Player` and `Dealer` both inherit from the abstract `Participant`, which gives them a hand plus hit and stand.

Betting, doubling and splitting are in a separate `Bettor` interface that only `Player` implements. This is Interface Segregation: the dealer can't bet, so it never depends on betting methods. The full UML diagram is in the [development doc](DevelopmentDoc.md#class-design-srp--isp).

The graphical version reuses all of these classes. `BlackjackTable` is a UI-independent state machine (Betting → Player Turn → Dealer Turn → Round Over) that calls the same `Hand`, `Player`, `Dealer` and `Rules` code as the console version. The GUI classes only draw (`TableView`, `CardRenderer`, `Button`) or turn clicks into actions (`GuiGame`). No game rules live in the GUI code, so the rules are written once and tested once.

## Agent Pipeline

```
Implement -> Evaluate <-> Test
    ^-------------------------|
```

| Agent | Responsibility | Never does |
|---|---|---|
| Developer | Writes the code from the development doc and logs WHY | Grades its own work or writes tests |
| Evaluator | Reads the code and checks every requirement against the doc | Edits code |
| Tester | Compiles, writes and runs the tests, logs PASS/FAIL | Fixes game code |

Giving each agent a single job is the Single Responsibility Principle applied to agents.

### What happened

| Iteration | Developer | Evaluator | Tester |
|---|---|---|---|
| 1 | Built all classes; compiles with zero warnings | READY: 45/47 requirements met, 2 partial, 0 critical issues, 6 minor issues | 260/260 checks passed |
| 2 | Fixed all 6 minor issues | All 6 resolved, no regressions | 302/302 checks passed (one test intentionally updated for the silent dealer peek, 42 new tests) |
| GUI 1 | Built the raylib GUI, `BlackjackTable` state machine, shared `Rules` | Nearly ready: 38/40 met, **1 critical** (Play Again skipped the 75% reshuffle), 5 minor | 588/588 checks passed (270 new `BlackjackTable` tests, 10,000-round fuzz, GUI autoplay) |
| GUI 2 | Fixed all 6 issues; split autoplay and screenshots into their own classes | READY: all resolved, no regressions, console output byte-identical | 677/677 checks passed; new test proven to fail on the old code and pass on the fix |

The Phase 2 critical bug is a good example of the loop working: the Evaluator found it by reading the code, the Tester's first fuzz test had missed it, so the Tester added an invariant that catches it, and the Developer fixed it by routing every path into a new round through one method.

The tests cover scoring, every payout type, the dealer's draw-to-17 rule, hole card visibility, legal and illegal moves, 312-card conservation over 1,226 random rounds with splits, doubles and reshuffles, and bad input (letters, empty lines, huge numbers, 300 KB of random bytes, end of input at every prompt).

## Screenshots

<!-- Press F12 in the game to save screenshots to images/, then link them here, e.g.: -->
<!-- ![Gameplay](images/gameplay.png) -->

## Question: How does MCP relate to OOP?

The [Model Context Protocol](https://modelcontextprotocol.io/) lets an AI agent connect to outside tools and data through a standard interface. Each MCP server publishes a list of tools, each with a name, a description and an input schema. The agent calls those tools without knowing how they work inside.

This matches OOP closely:
- **Interfaces and abstraction:** an MCP server is like a class that exposes public methods (tools) and hides its implementation. The agent only depends on the published interface, the same way `Game` only uses `Participant`'s public methods.
- **Encapsulation:** the server keeps its own state and credentials private, like private member variables.
- **Polymorphism:** any server that follows the protocol can be plugged in, the same way any `Participant` (Player or Dealer) can be used where a `Participant` is expected.
- **SRP and ISP:** good MCP servers are small and focused (one for files, one for GitHub, one for a database). A client only connects to the servers it needs, just as `Dealer` doesn't implement `Bettor`.
