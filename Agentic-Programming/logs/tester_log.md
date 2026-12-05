# Tester Log - Blackjack (iteration 1)

Agent: Tester. Input: `DevelopmentDoc.md`, `src/`, `logs/developer_log.md` (for test hooks only).
Game code in `src/` was NOT modified. Test artefacts written: `tests/test_blackjack.cpp`,
`tests/blackbox.sh`, raw outputs `tests/unit_output.txt`, `tests/blackbox_output.txt`,
per-case transcripts in `tests/blackbox_out/`.

## Summary

| Suite | Passed | Failed | Total |
|---|---|---|---|
| Build (game, `-Wall -Wextra`) | 1 | 0 | 1 |
| Unit / integration tests (`tests/run_tests.exe`) | 229 | 0 | 229 |
| Black-box scripted runs of `blackjack.exe` | 30 | 0 | 30 |
| **Total** | **260** | **0** | **260** |

**No failures found against the development document.** No crash, hang, negative bankroll,
lost/duplicated card, early hole-card reveal or illegal move was observed.

## 1. Build

Toolchain: `g++.exe (Rev5, Built by MSYS2 project) 16.1.0` at `/c/msys64/ucrt64/bin`, Git Bash.

| ID | Command | Result |
|---|---|---|
| BLD1 | `g++ -std=c++17 -Wall -Wextra -o blackjack src/*.cpp` | PASS - exit 0, **zero warnings, zero errors** |

Test program build (all `src/*.cpp` except `main.cpp`):
`g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_tests tests/test_blackjack.cpp src/Bettor.cpp src/Card.cpp src/Dealer.cpp src/Game.cpp src/Hand.cpp src/InputHandler.cpp src/Participant.cpp src/Player.cpp src/Shoe.cpp`
-> exit 0, zero warnings (after removing a stray `\` in my own test comment).

Environment note (not a game defect): Windows Application Control intermittently refused to
launch freshly compiled executables in this OneDrive folder (`Permission denied` from Git
Bash; PowerShell reported "An Application Control policy has blocked this file"). This hit
both `tests/run_tests.exe` and `blackjack.exe` at different times. A plain rebuild of the same
source was allowed to run each time; no security control was bypassed or changed. Both test
suites were fully executed.

## 2. Unit / integration tests (`tests/test_blackjack.cpp`)

Self-contained (no framework). `CHECK` / `CHECK_EQ` count pass/fail and print
`[PASS|FAIL] Uxxx name | expected | actual`. Every check is wrapped so an exception counts as
a failure instead of aborting the run. Run: `./tests/run_tests` -> `SUMMARY: 229 passed, 0 failed, 229 total`, exit 0.

### Deterministic round scenarios (setup for U142-U223)

All use `Game g(in, out, 1)`, `g.shoe().stackTop({...})`, then `g.playRound()` (or `run()`).
Deal order: player, dealer up, player, dealer hole; after a split hand 1 draws first, then hand 2.

| Scenario | IDs | stackTop | stdin | Checks |
|---|---|---|---|---|
| Win, hole hidden | U142-U148 | 10,10,9,7 | `100 S` | 1100, "You win (+100 chips)", `[?]` before move, 312 cards |
| Loss | U149-U150 | 10,10,7,9 | `100 S` | 900 |
| Push | U151-U152 | 10,10,8,8 | `100 S` | 1000 |
| Natural BJ bet 15 | U153-U158 | A,9,K,7 | `15` | 1022 (+22), no prompt, dealer no draw |
| Natural BJ vs 10-up no BJ | U159 | A,10,K,9 | `100` | 1150 |
| BJ vs dealer BJ | U160-U161 | A,A,K,Q | `100` | push 1000, no prompt |
| Dealer peek A-up BJ | U162-U165 | 10,A,9,K | `100` | 900, round ends, no prompt |
| Dealer peek 10-up, A hole | U166 | 9,K,9,A | `100` | 900, no prompt |
| A-up no BJ / soft 17 | U167-U170 | 10,A,8,6 | `100 S` | "no blackjack", hole still `[?]`, dealer stands soft 17, 1100 |
| Dealer hits 16 | U171-U172 | 10,10,9,6,5 | `100 S` | draws 1, 900 |
| Dealer hard 17 | U173-U174 | 10,10,8,7 | `100 S` | no draw, 1100 |
| Dealer bust | U175-U176 | 10,10,7,6,K | `100 S` | 1100 |
| Player bust | U177-U179 | 10,10,6,6,K | `100 H` | dealer does not draw, 900 |
| Multiple hits | U180 | 2,10,3,7,6,A | `100 H H` | settles |
| Double win / loss / bust | U181-U185 | 5,10,6,7,10 / 5,10,6,9,2 / 10,10,6,7,K | `100 D` | 1200 / 800 / 800, one prompt only |
| Double after hit | U186-U187 | 5,10,3,7,2 | `100 H D S` | D rejected, 900 |
| No chips to double/split | U188-U191 | round1 10,10,7,9; round2 8,10,8,7 | `500 S 300 D P S` | D,P rejected, 200 |
| Split K+K | U192-U196 | K,10,K,7,9,8 | `100 P S S` | 1200, "Round total: +200" |
| Split K+Q refused | U197-U198 | K,10,Q,7 | `100 P S` | rejected, 1100 |
| Re-split refused | U199-U200 | 8,10,8,7,8,3 | `100 P P S S` | 2nd P rejected, 800 |
| Split aces | U201-U204 | A,10,A,7,K,5 | `100 P` | 1 prompt only, A+K pays +100 (not 3:2), 1000 |
| Split 10s -> 21 | U205-U206 | 10,9,10,8,A,9 | `100 P S` | 21 auto-stands, 1:1, 1200 |
| Double after split | U207-U208 | 8,10,8,7,3,10,10 | `100 P D S` | 1300 |
| A pair vs dealer BJ | U209 | A,10,A,A | `100 P` | no split, 900 |
| EOF at bet | U210-U212 | - | (empty) | false, 1000, 312 in draw pile |
| EOF at action | U213-U215 | 10,10,6,7 | `100` | stands, 900, 312 cards |
| EOF mid split | U216 | 8,10,8,7,10,10 | `100 P` | both stand, 1200 |
| run() EOF / Q | U217-U218 | 10,10,9,7 | `100 S` / `100 S q` | clean exit, 1100 |
| Game over | U219-U221 | 10,10,7,9 twice | `500 S 495 S Y` | bankroll 5, "GAME OVER", no play-again prompt |
| Exactly 10 chips | U222 | 10,10,7,9 twice | `500 S 490 S` then run() | asks "(10-10)", not game over |
| Max bet = min(500, bankroll) | U223 | 10,10,7,9 | `500 S 300 S` | prompt "(10-500)" at bankroll 500 (clamp below 500 shown by U132, U222, B10) |

### All unit test results

| ID | Description | Input / setup | Expected | Actual | Result |
|---|---|---|---|---|---|
| U001 | Card value of 2 | Card(rank,suit) built directly | 2 | 2 | PASS |
| U002 | Card value of 3 | Card(rank,suit) built directly | 3 | 3 | PASS |
| U003 | Card value of 4 | Card(rank,suit) built directly | 4 | 4 | PASS |
| U004 | Card value of 5 | Card(rank,suit) built directly | 5 | 5 | PASS |
| U005 | Card value of 6 | Card(rank,suit) built directly | 6 | 6 | PASS |
| U006 | Card value of 7 | Card(rank,suit) built directly | 7 | 7 | PASS |
| U007 | Card value of 8 | Card(rank,suit) built directly | 8 | 8 | PASS |
| U008 | Card value of 9 | Card(rank,suit) built directly | 9 | 9 | PASS |
| U009 | Card value of 10 | Card(rank,suit) built directly | 10 | 10 | PASS |
| U010 | Card value J | Card(rank,suit) built directly | 10 | 10 | PASS |
| U011 | Card value Q | Card(rank,suit) built directly | 10 | 10 | PASS |
| U012 | Card value K | Card(rank,suit) built directly | 10 | 10 | PASS |
| U013 | Card value A (11 before hand adjustment) | Card(rank,suit) built directly | 11 | 11 | PASS |
| U014 | K is ten-value, A is not | Card(rank,suit) built directly | true | true | PASS |
| U015 | Card toString 10H | Card(rank,suit) built directly | "10H" | "10H" | PASS |
| U016 | Card toString AS | Card(rank,suit) built directly | "AS" | "AS" | PASS |
| U017 | Hand 10+7 = 17 | Hand built from Cards (split flag via markFromSplit) | 17 | 17 | PASS |
| U018 | Hand A+6 = 17 | Hand built from Cards (split flag via markFromSplit) | 17 | 17 | PASS |
| U019 | Hand A+6 is soft | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U020 | Hand A+6 text 'soft 17' | Hand built from Cards (split flag via markFromSplit) | "soft 17" | "soft 17" | PASS |
| U021 | Hand A+A = 12 (soft) | Hand built from Cards (split flag via markFromSplit) | 12 | 12 | PASS |
| U022 | Hand A+A+9 = 21 | Hand built from Cards (split flag via markFromSplit) | 21 | 21 | PASS |
| U023 | Hand A+A+A+A = 14 | Hand built from Cards (split flag via markFromSplit) | 14 | 14 | PASS |
| U024 | Hand A+6+10 = 17 hard | Hand built from Cards (split flag via markFromSplit) | 17 | 17 | PASS |
| U025 | Hand A+6+10 not soft | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U026 | Hand A+6+10 text '17' | Hand built from Cards (split flag via markFromSplit) | "17" | "17" | PASS |
| U027 | Hand 10+6+A+A = 18 hard | Hand built from Cards (split flag via markFromSplit) | 18 | 18 | PASS |
| U028 | Hand A+9+A (soft 21) | Hand built from Cards (split flag via markFromSplit) | 21 | 21 | PASS |
| U029 | Hand 9+9+A+A+A = 21 | Hand built from Cards (split flag via markFromSplit) | 21 | 21 | PASS |
| U030 | Hand K+Q+5 = 25 | Hand built from Cards (split flag via markFromSplit) | 25 | 25 | PASS |
| U031 | Hand K+Q+5 is bust | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U032 | Hand K+Q+A = 21 not bust | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U033 | Hand K+Q+2 bust text contains 'bust' | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U034 | Hand A+K is blackjack | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U035 | Hand 10+A is blackjack | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U036 | Hand A+K text 'Blackjack!' | Hand built from Cards (split flag via markFromSplit) | "Blackjack!" | "Blackjack!" | PASS |
| U037 | Hand 7+7+7 = 21 is NOT blackjack | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U038 | Hand A+5+5 = 21 is NOT blackjack | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U039 | Split hand A+K is NOT blackjack | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U040 | Split hand A+K total 21 | Hand built from Cards (split flag via markFromSplit) | 21 | 21 | PASS |
| U041 | Split hand A+K text is 'soft 21' (not Blackjack!) | Hand built from Cards (split flag via markFromSplit) | "soft 21" | "soft 21" | PASS |
| U042 | canSplit K+K | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U043 | canSplit 8+8 | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U044 | cannot split K+Q | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U045 | cannot split 10+J | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U046 | cannot split three cards 8+8+8 | Hand built from Cards (split flag via markFromSplit) | true | true | PASS |
| U047 | payout Win bet 100 -> 200 returned | static Game::payout / Game::evaluate | 200 | 200 | PASS |
| U048 | payout DealerBust bet 100 -> 200 | static Game::payout / Game::evaluate | 200 | 200 | PASS |
| U049 | payout Lose bet 100 -> 0 | static Game::payout / Game::evaluate | 0 | 0 | PASS |
| U050 | payout Bust bet 100 -> 0 | static Game::payout / Game::evaluate | 0 | 0 | PASS |
| U051 | payout Push bet 100 -> 100 | static Game::payout / Game::evaluate | 100 | 100 | PASS |
| U052 | payout Blackjack bet 10 -> 25 (net +15) | static Game::payout / Game::evaluate | 25 | 25 | PASS |
| U053 | payout Blackjack bet 15 -> 37 (net +22, rounded down) | static Game::payout / Game::evaluate | 37 | 37 | PASS |
| U054 | payout Blackjack bet 25 -> 62 (net +37) | static Game::payout / Game::evaluate | 62 | 62 | PASS |
| U055 | payout Blackjack bet 500 -> 1250 | static Game::payout / Game::evaluate | 1250 | 1250 | PASS |
| U056 | payout doubled bet 200 Win -> 400 | static Game::payout / Game::evaluate | 400 | 400 | PASS |
| U057 | evaluate player BJ vs dealer BJ = Push | static Game::payout / Game::evaluate | true | true | PASS |
| U058 | evaluate player BJ vs dealer 3-card 21 = Blackjack | static Game::payout / Game::evaluate | true | true | PASS |
| U059 | evaluate player 3-card 21 vs dealer BJ = Lose | static Game::payout / Game::evaluate | true | true | PASS |
| U060 | evaluate 20 vs 19 = Win | static Game::payout / Game::evaluate | true | true | PASS |
| U061 | evaluate 17 vs 19 = Lose | static Game::payout / Game::evaluate | true | true | PASS |
| U062 | evaluate 19 vs 19 = Push | static Game::payout / Game::evaluate | true | true | PASS |
| U063 | evaluate 17 vs dealer bust = DealerBust | static Game::payout / Game::evaluate | true | true | PASS |
| U064 | evaluate player bust vs dealer bust = Bust (player loses) | static Game::payout / Game::evaluate | true | true | PASS |
| U065 | evaluate split A+K vs 20 = Win (1:1, not Blackjack) | static Game::payout / Game::evaluate | true | true | PASS |
| U066 | payout split A+K vs 20 bet 100 -> 200 | static Game::payout / Game::evaluate | 200 | 200 | PASS |
| U067 | Fresh shoe has 312 cards | Shoe(seed) direct draw/discard/reshuffle/stackTop | 312 | 312 | PASS |
| U068 | Fresh shoe draw pile 312 | Shoe(seed) direct draw/discard/reshuffle/stackTop | 312 | 312 | PASS |
| U069 | Fresh shoe has each of 52 cards exactly 6 times | Shoe(seed) direct draw/discard/reshuffle/stackTop | true | true | PASS |
| U070 | Same seed -> same order, different seed -> different order | Shoe(seed) direct draw/discard/reshuffle/stackTop | true | true | PASS |
| U071 | needsReshuffle false after 233 dealt | Shoe(seed) direct draw/discard/reshuffle/stackTop | true | true | PASS |
| U072 | needsReshuffle true after 234 dealt (75%) | Shoe(seed) direct draw/discard/reshuffle/stackTop | true | true | PASS |
| U073 | After reshuffle draw pile is 312 | Shoe(seed) direct draw/discard/reshuffle/stackTop | 312 | 312 | PASS |
| U074 | After reshuffle discard pile is 0 | Shoe(seed) direct draw/discard/reshuffle/stackTop | 0 | 0 | PASS |
| U075 | After reshuffle needsReshuffle false | Shoe(seed) direct draw/discard/reshuffle/stackTop | true | true | PASS |
| U076 | stackTop places A,2,K in draw order | Shoe(seed) direct draw/discard/reshuffle/stackTop | true | true | PASS |
| U077 | stackTop keeps 312 cards (309 + 3 drawn) | Shoe(seed) direct draw/discard/reshuffle/stackTop | 312 | 312 | PASS |
| U078 | Dealer stands on soft 17 (A+6): draws 0 | Dealer + Shoe::stackTop; U090 seeds 1-2000 | 0 | 0 | PASS |
| U079 | Dealer soft 17 total stays 17 | Dealer + Shoe::stackTop; U090 seeds 1-2000 | 17 | 17 | PASS |
| U080 | Dealer stands on hard 17: draws 0 | Dealer + Shoe::stackTop; U090 seeds 1-2000 | 0 | 0 | PASS |
| U081 | Dealer hits 16: draws 1 | Dealer + Shoe::stackTop; U090 seeds 1-2000 | 1 | 1 | PASS |
| U082 | Dealer 16 + 5 = 21 | Dealer + Shoe::stackTop; U090 seeds 1-2000 | 21 | 21 | PASS |
| U083 | Dealer hits soft 16 then stands on soft 17 | Dealer + Shoe::stackTop; U090 seeds 1-2000 | true | true | PASS |
| U084 | Dealer hole hidden after deal | Dealer + Shoe::stackTop; U090 seeds 1-2000 | true | true | PASS |
| U085 | Dealer showHand hides hole as [?] | Dealer + Shoe::stackTop; U090 seeds 1-2000 | true | true | PASS |
| U086 | Dealer peek detects K up + A hole blackjack | Dealer + Shoe::stackTop; U090 seeds 1-2000 | true | true | PASS |
| U087 | Peek does not reveal the hole card | Dealer + Shoe::stackTop; U090 seeds 1-2000 | true | true | PASS |
| U088 | Dealer showHand after reveal shows hole card | Dealer + Shoe::stackTop; U090 seeds 1-2000 | true | true | PASS |
| U089 | Dealer peek false without blackjack (9+7) | Dealer + Shoe::stackTop; U090 seeds 1-2000 | true | true | PASS |
| U090 | Dealer draw-to-17 rule holds for 2000 random deals | Dealer + Shoe::stackTop; U090 seeds 1-2000 | never below 17, never draws on 17+ | held | PASS |
| U091 | placeBet rejects 0 | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U092 | placeBet rejects negative | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U093 | placeBet rejects more than bankroll | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U094 | bankroll unchanged after rejected bets | Player(150/200/1000) + Shoe::stackTop | 150 | 150 | PASS |
| U095 | placeBet 100 accepted | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U096 | bet deducted from bankroll | Player(150/200/1000) + Shoe::stackTop | 50 | 50 | PASS |
| U097 | canDoubleDown false with 50 chips on a 100 bet | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U098 | doubleDown refused without enough chips | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U099 | canSplit false with 50 chips on a 100 bet (8+8) | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U100 | split refused without enough chips | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U101 | bankroll still 50, never negative | Player(150/200/1000) + Shoe::stackTop | 50 | 50 | PASS |
| U102 | still one hand of two cards | Player(150/200/1000) + Shoe::stackTop | 12 | 12 | PASS |
| U103 | canDoubleDown true with exactly enough chips (100 for 100) | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U104 | canSplit true with exactly enough chips | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U105 | canDoubleDown false after third card | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U106 | canSplit false after third card | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U107 | split A+A succeeds | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U108 | split A+A: two hands | Player(150/200/1000) + Shoe::stackTop | 2 | 2 | PASS |
| U109 | split aces: each hand exactly 2 cards | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U110 | split aces: both hands finished (no hit) | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U111 | split aces: hand 1 A+K is not blackjack | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U112 | split aces: hand 2 A+A cannot be re-split | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U113 | split aces: no double on split aces | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U114 | split aces: bankroll 1000-200 = 800 | Player(150/200/1000) + Shoe::stackTop | 800 | 800 | PASS |
| U115 | split aces: each hand has original bet 100 | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U116 | K+Q cannot be split (needs identical rank) | Player(150/200/1000) + Shoe::stackTop | true | true | PASS |
| U117 | trim spaces/tabs | InputHandler on istringstream | "a b" | "a b" | PASS |
| U118 | trim empty | InputHandler on istringstream | "" | "" | PASS |
| U119 | parseWholeNumber '42' = 42 | InputHandler on istringstream | true | true | PASS |
| U120 | parseWholeNumber ' 42 ' = 42 | InputHandler on istringstream | true | true | PASS |
| U121 | parseWholeNumber '' = none | InputHandler on istringstream | true | true | PASS |
| U122 | parseWholeNumber '-5' = none | InputHandler on istringstream | true | true | PASS |
| U123 | parseWholeNumber '+5' = none | InputHandler on istringstream | true | true | PASS |
| U124 | parseWholeNumber '1.5' = none | InputHandler on istringstream | true | true | PASS |
| U125 | parseWholeNumber '50abc' = none | InputHandler on istringstream | true | true | PASS |
| U126 | parseWholeNumber '5 0' = none | InputHandler on istringstream | true | true | PASS |
| U127 | parseWholeNumber huge 20 digits = none (no overflow) | InputHandler on istringstream | true | true | PASS |
| U128 | readBet skips 9 bad inputs then returns 100 | InputHandler on istringstream | true | true | PASS |
| U129 | readBet prompted 10 times | InputHandler on istringstream | 10 | 10 | PASS |
| U130 | readBet out-of-range message for 0, 9, 501, huge | InputHandler on istringstream | 4 | 4 | PASS |
| U131 | readBet accepts boundary 10 in [10,10] | InputHandler on istringstream | true | true | PASS |
| U132 | readBet rejects 301 when max is bankroll 300 | InputHandler on istringstream | true | true | PASS |
| U133 | readBet returns nullopt on EOF | InputHandler on istringstream | true | true | PASS |
| U134 | readAction rejects d, P, x, hh, empty then accepts lowercase s -> 'S' | InputHandler on istringstream | true | true | PASS |
| U135 | readAction gives double-specific message | InputHandler on istringstream | true | true | PASS |
| U136 | readAction gives split-specific message | InputHandler on istringstream | true | true | PASS |
| U137 | readAction lowercase h -> 'H' | InputHandler on istringstream | true | true | PASS |
| U138 | readAction returns nullopt on EOF | InputHandler on istringstream | true | true | PASS |
| U139 | readPlayAgain rejects 'maybe','yes' then y -> true | InputHandler on istringstream | true | true | PASS |
| U140 | readPlayAgain q -> false | InputHandler on istringstream | true | true | PASS |
| U141 | readPlayAgain EOF -> nullopt | InputHandler on istringstream | true | true | PASS |
| U142 | Round win: playRound returns true | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U143 | Round win 19 vs 17: bankroll 1100 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1100 | 1100 | PASS |
| U144 | Round win: output 'You win (+100 chips)' | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U145 | Round win: dealer line before player acts shows [?] and not the 7 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U146 | Round win: hole-card discipline | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | "" | "" | PASS |
| U147 | Round win: 312 cards accounted | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 312 | 312 | PASS |
| U148 | Round win: all cards back in shoe between rounds | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 312 | 312 | PASS |
| U149 | Round loss 17 vs 19: bankroll 900 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 900 | 900 | PASS |
| U150 | Round loss: output 'Dealer wins (-100 chips)' | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U151 | Round push 18 vs 18: bankroll 1000 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1000 | 1000 | PASS |
| U152 | Round push: output 'Push' | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U153 | Natural blackjack bet 15: bankroll 1022 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1022 | 1022 | PASS |
| U154 | Natural blackjack: output '+22 chips' | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U155 | Natural blackjack: player takes no action (no 'Your move') | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U156 | Natural blackjack: dealer does not draw | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U157 | Natural blackjack: playRound true | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U158 | Natural blackjack: hole-card discipline | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | "" | "" | PASS |
| U159 | Natural BJ vs dealer 10-up (no dealer BJ) bet 100: 1150 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1150 | 1150 | PASS |
| U160 | Player BJ vs dealer BJ: push, bankroll 1000 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1000 | 1000 | PASS |
| U161 | Player BJ vs dealer BJ: no action prompt | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U162 | Dealer peek A-up BJ: lose original bet, bankroll 900 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 900 | 900 | PASS |
| U163 | Dealer peek A-up BJ: round ends, no player action | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U164 | Dealer peek A-up BJ: announces dealer blackjack | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U165 | Dealer peek: hole-card discipline | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | "" | "" | PASS |
| U166 | Dealer peek 10-up + A hole BJ: bankroll 900, no action | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 9000 | 9000 | PASS |
| U167 | Dealer A-up no BJ: 'no blackjack', player acts | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U168 | Dealer A-up no BJ: hole card not revealed by peek | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U169 | Dealer soft 17 in game: shows 'soft 17' and does not draw | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U170 | Dealer soft 17 vs player 18: bankroll 1100 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1100 | 1100 | PASS |
| U171 | Dealer 16 hits in game: 'Dealer draws 1 card' | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U172 | Dealer 16+5=21 vs 19: bankroll 900 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 900 | 900 | PASS |
| U173 | Dealer hard 17 stands in game | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U174 | Dealer hard 17 vs 18: bankroll 1100 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1100 | 1100 | PASS |
| U175 | Dealer busts 16+K: 'Dealer busts - you win' | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U176 | Dealer bust: bankroll 1100 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1100 | 1100 | PASS |
| U177 | Player bust: dealer does not draw | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U178 | Player bust: bankroll 900 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 900 | 900 | PASS |
| U179 | Player bust: 312 cards | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 312 | 312 | PASS |
| U180 | Multiple hits allowed then round settles | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U181 | Double win 21 vs 17: bankroll 1200 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1200 | 1200 | PASS |
| U182 | Double: output 'bet is now 200' | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U183 | Double: exactly one action prompt (stands after one card) | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1 | 1 | PASS |
| U184 | Double loss 13 vs 19: bankroll 800 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 800 | 800 | PASS |
| U185 | Double bust 26: bankroll 800, dealer does not draw | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 8000 | 8000 | PASS |
| U186 | Double after hit rejected with message | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U187 | Double after hit: bet not doubled, 10 vs 17 -> 900 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 900 | 900 | PASS |
| U188 | Setup: lose 500 -> 500 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 500 | 500 | PASS |
| U189 | Double refused without enough chips (game) | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U190 | Split refused without enough chips (game) | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U191 | No double/split happened: 16 vs 17 loses 300 -> 200 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 200 | 200 | PASS |
| U192 | Split K+K: two hands played | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U193 | Split K+K 19 & 18 vs 17: bankroll 1200 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1200 | 1200 | PASS |
| U194 | Split K+K: round total +200 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U195 | Split: hole-card discipline | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | "" | "" | PASS |
| U196 | Split: 312 cards | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 312 | 312 | PASS |
| U197 | Split K+Q rejected | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U198 | Split K+Q: plays as one hand 20 vs 17 -> 1100 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1100 | 1100 | PASS |
| U199 | Re-split 8+8 after split rejected (once per round) | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U200 | Re-split rejected: two hands only, 16 & 11 vs 17 -> 800 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 800 | 800 | PASS |
| U201 | Split aces: only one prompt (no actions after split) | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1 | 1 | PASS |
| U202 | Split aces: hand 1 A+K pays 1:1 (+100), not 3:2 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U203 | Split aces: hand 2 soft 16 loses | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U204 | Split aces: bankroll 1000 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1000 | 1000 | PASS |
| U205 | Split 10s, hand 1 gets A = 21 auto-stands, paid 1:1 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U206 | Split 10s: 21 & 19 vs 17 -> 1200 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1200 | 1200 | PASS |
| U207 | Double after split (non-aces) allowed | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U208 | Double after split: 21(200) & 18(100) vs 17 -> 1300 | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | 1300 | 1300 | PASS |
| U209 | Pair of aces vs dealer BJ: no split possible, lose 100 only | Game(stringstream, ostringstream, seed 1) + stackTop + playRound(); see scenario table | true | true | PASS |
| U210 | EOF at bet prompt: playRound returns false | Game EOF / run() / game-over; see scenario table | true | true | PASS |
| U211 | EOF at bet prompt: bankroll 1000 | Game EOF / run() / game-over; see scenario table | 1000 | 1000 | PASS |
| U212 | EOF at bet prompt: no cards dealt (draw pile 312) | Game EOF / run() / game-over; see scenario table | 312 | 312 | PASS |
| U213 | EOF at action prompt: playRound returns false | Game EOF / run() / game-over; see scenario table | true | true | PASS |
| U214 | EOF at action: stands, 16 vs 17 -> 900 | Game EOF / run() / game-over; see scenario table | 900 | 900 | PASS |
| U215 | EOF at action: 312 cards | Game EOF / run() / game-over; see scenario table | 312 | 312 | PASS |
| U216 | EOF mid split: both hands stand, settles 18 & 18 vs 17 -> 1200 | Game EOF / run() / game-over; see scenario table | true | true | PASS |
| U217 | run(): EOF at play-again quits cleanly | Game EOF / run() / game-over; see scenario table | true | true | PASS |
| U218 | run(): Q quits | Game EOF / run() / game-over; see scenario table | true | true | PASS |
| U219 | Game over: bankroll 5 after losing 500 then 495 | Game EOF / run() / game-over; see scenario table | 5 | 5 | PASS |
| U220 | Game over: prints GAME OVER | Game EOF / run() / game-over; see scenario table | true | true | PASS |
| U221 | Game over: no play-again prompt once under 10 chips | Game EOF / run() / game-over; see scenario table | true | true | PASS |
| U222 | Exactly 10 chips is not game over: asks bet (10-10) | Game EOF / run() / game-over; see scenario table | true | true | PASS |
| U223 | Max bet clamps to bankroll: prompt shows (10-500) at 500 | Game EOF / run() / game-over; see scenario table | true | true | PASS |
| U224 | Long sessions: no exception / shoe never runs out (1226 rounds, 19 splits, 352 doubles, 15 reshuffles) | 30 seeds x up to 400 rounds, random bets + random H/S/D/P/h/s/d/p/x | no exception | none | PASS |
| U225 | Long sessions: bankroll never negative | 30 seeds x up to 400 rounds, random bets + random H/S/D/P/h/s/d/p/x | true | true | PASS |
| U226 | Long sessions: 312 cards after every round, each card exactly 6x at end | 30 seeds x up to 400 rounds, random bets + random H/S/D/P/h/s/d/p/x | true | true | PASS |
| U227 | Long sessions: reshuffle only at round start and only when >=234 dealt | 30 seeds x up to 400 rounds, random bets + random H/S/D/P/h/s/d/p/x | true | true | PASS |
| U228 | Long sessions: hole card hidden until reveal in every round | 30 seeds x up to 400 rounds, random bets + random H/S/D/P/h/s/d/p/x | true | true | PASS |
| U229 | Long sessions: splits, doubles and reshuffles all exercised | 30 seeds x up to 400 rounds, random bets + random H/S/D/P/h/s/d/p/x | all > 0 | 1226 rounds, 19 splits, 352 doubles, 15 reshuffles | PASS |

## 3. Black-box scripted runs (`tests/blackbox.sh`)

`printf '<input>' | timeout 10 ./blackjack.exe <seed>`. A case FAILS on exit code 124 (hang),
any non-zero exit (crash), a missing `Final bankroll` line (unclean exit), a missing expected
message, or an unexpected one. Transcripts: `tests/blackbox_out/Bxx.txt`.
Result: `BLACKBOX SUMMARY: 30 passed, 0 failed, 30 total`.

Seed 1 deals player J+K (20) vs dealer 4 up, seed 2 deals 10+5 vs K+A (dealer blackjack),
seed 7 deals 8+6 vs 7 up then a 2 on hit.

| ID | Description | Input / setup (seed: stdin) | Expected | Actual | Result |
|---|---|---|---|---|---|
| B01 | Letters for bet | 1: `abc`,`100`,`S`,`Q` | "'abc' is not a valid whole number", re-ask, then plays | as expected, ends 1100, exit 0 | PASS |
| B02 | Empty line for bet | 1: ``,`100`,`S`,`Q` | "Please enter a bet amount", re-ask | as expected, exit 0 | PASS |
| B03 | Negative bet | 1: `-50`,`100`,`S`,`Q` | "'-50' is not a valid whole number" | as expected, exit 0 | PASS |
| B04 | Bet 0 | 1: `0`,`100`,`S`,`Q` | "Bet must be between 10 and 500" | as expected, exit 0 | PASS |
| B05 | Bet 9 | 1: `9`,... | range message | as expected, exit 0 | PASS |
| B06 | Bet 501 | 1: `501`,... | range message | as expected, exit 0 | PASS |
| B07 | Huge number | 1: `99999999999999999999`,... | range message, no overflow/crash | as expected, exit 0 | PASS |
| B08 | Trailing junk | 1: `100abc`,`100 50`,`1.5`,`100`,`S`,`Q` | each rejected as not a whole number | as expected, exit 0 | PASS |
| B09 | Boundary bets | 1: `10`,`S`,`Y`,`500`,`S`,`Q` | 10 and 500 accepted, no range message | as expected, exit 0 | PASS |
| B10 | Bet more than bankroll | 2: `500`,`S`,`Y`,`490`,`H`x4,`Y`,`11`,`10`,... | at 10 chips prompt "(10-10)"; 11 rejected "between 10 and 10" | as expected, exit 0 | PASS |
| B11 | P without a pair | 1: `100`,`P`,`S`,`Q` | "can't split", no split | as expected, ends 1100 | PASS |
| B12 | D after hit | 7: `100`,`H`,`D`,`S`,`Q` | "can't double down", no double | as expected | PASS |
| B13 | Lowercase actions | 7: `100`,`h`,`s`,`y`,`10`,`s`,`q` | h/s/y/q accepted | `[8D] [6H] [2S]` after `h`, no "not a valid move" | PASS |
| B14 | Multi-letter action | 1: `100`,`hit`,`S`,`Q` | "Please enter one letter" | as expected | PASS |
| B15 | Unknown letter | 1: `100`,`x`,`S`,`Q` | "'x' is not a valid move" | as expected | PASS |
| B16 | EOF at bet prompt | 1: (empty) | "Input ended", 1000, no cards dealt | as expected, exit 0 | PASS |
| B17 | EOF after junk bets | 1: `abc`,``,`-1`, EOF | re-asks then quits cleanly | as expected, exit 0 | PASS |
| B18 | EOF at action prompt | 7: `100`, EOF | stands, dealer plays, round settles | "End of input - standing...", Results, 900 | PASS |
| B19 | EOF at play-again | 1: `100`,`S`, EOF | quits, final 1100 | as expected | PASS |
| B20 | Bad play-again answers | 1: `100`,`S`,`maybe`,`yes`,``,`Q` | "Please enter Y ... or Q" re-asks | as expected | PASS |
| B21 | CRLF input | 1: `100\r`,`S\r`,`Q\r` | accepted | as expected, 1100 | PASS |
| B22 | Whitespace around bet | 1: `   100   `,`S`,`Q` | accepted | as expected | PASS |
| B23 | Invalid seed argv | `abc`: `100`,`Q` | "Ignoring invalid seed", still runs | as expected, exit 0 | PASS |
| B24 | Dealer peek BJ | 2: `100`,`Q` | round ends without a move prompt, -100 | as expected (excerpt below) | PASS |
| B25 | Hole card as `?` | 1: `100`,`S`,`Q` | `Dealer : [4H] [?]` before the move | as expected | PASS |
| B26 | 300 KB random binary | 3: `/dev/urandom` bytes | no crash/hang, clean exit | exit 0, "Final bankroll" | PASS |
| B27 | 300 KB printable garbage | 4: random `A-Za-z0-9 +-.` lines | no crash/hang | exit 0, ~2.3k re-asks handled | PASS |
| B28 | One 1,000,000-digit line, no newline | 5 | range message, clean exit at EOF | exit 0 | PASS |
| B29 | Long session | 6: 3000 x (`10`,`S`,`Y`) | no crash, reshuffles, bankroll >= 0 | 767 rounds, 15 reshuffles, GAME OVER at 5 chips, exit 0 | PASS |
| B30 | Random-action session | 8: 1500 x (bet 10-60, 6 random H/S/D/P/h/s/d/p/x, S padding, Y) | no crash, bankroll >= 0 | 37 rounds, 10 doubles, GAME OVER at 7 chips, exit 0 | PASS |

All 30 runs finished well within the 10 s timeout (no hangs).

## 4. Failures for the Developer

None. All 260 checks passed; there is nothing to reproduce or fix.

## 5. Observations (not failures, for the human / Evaluator)

1. **Split A+K displays as "soft 21".** `Hand::totalString()` shows `soft 21` for a split
   A+K (not `Blackjack!`) and it pays 1:1 (U041, U202). This is consistent with the spec
   ("show soft hands as soft 17", rule 4). My first draft of U041 expected plain `21`; that
   was a test error and was corrected, not a game failure.
2. **Auto-stand at 21** ("21 - standing automatically.") is a Developer assumption not stated
   in the spec. It never hurts the player (any hit would lower/keep or bust a 21).
3. **Piped-input cosmetics:** because piped input is not echoed, re-ask messages appear on
   the same line as the prompt (`Place your bet (10-500):   Bet must be between...`).
   Interactive use is unaffected.
4. **Game over reachable black-box:** B29/B30 both ended with
   `You have fewer than 10 chips. GAME OVER.` and odd final bankrolls (5, 7) from 3:2 payouts,
   never negative.
5. The random long-session unit test (U224-U229) covered 1226 rounds, 19 splits, 352 doubles
   and 15 reshuffles; after every round 312 cards were accounted for, and at the end of each
   seed the whole shoe was drawn and every one of the 52 cards appeared exactly 6 times.

## 6. Output excerpts

Dealer peek blackjack (B24, seed 2):
```
  Dealer : [KS] [?]                    (showing 10)
  You    : [10S] [5H]                  (15)   bet 100
Dealer checks the hole card... Dealer has BLACKJACK!

  Dealer : [KS] [AS]                   (Blackjack!)
  You    : [10S] [5H]                  (15)   bet 100

Results:
  Dealer wins (-100 chips)
Bankroll: 900 chips
```

Double after hit rejected (B12, seed 7):
```
  You    : [8D] [6H] [2S]              (16)   bet 100
Your move: [H]it  [S]tand >   You can't double down right now (only on your first two cards, with enough chips).
```

Bet above bankroll (B10, seed 2):
```
Place your bet (10-10):   Bet must be between 10 and 10.
Place your bet (10-10):
  Dealer : [7S] [?]                    (showing 7)
  You    : [8D] [2H]                   (10)   bet 10
```

EOF during the player's turn (B18, seed 7):
```
End of input - standing on all remaining hands.

Dealer reveals the hole card.
Dealer draws 2 cards.
Dealer stands.

  Dealer : [7H] [6D] [2S] [3H]         (18)
  You    : [8D] [6H]                   (14)   bet 100

Results:
  Dealer wins (-100 chips)
Bankroll: 900 chips
Input ended. Leaving the table.
```

Reshuffle between rounds (B29):
```
Play another round? [Y]es / [Q]uit:
*** 75% of the shoe has been dealt - reshuffling all 312 cards ***
```

## 7. How to re-run

```
export PATH=/c/msys64/ucrt64/bin:$PATH
cd Agentic-Programming
g++ -std=c++17 -Wall -Wextra -o blackjack src/*.cpp
g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_tests tests/test_blackjack.cpp $(ls src/*.cpp | grep -v main.cpp)
./tests/run_tests          # 229 checks
bash tests/blackbox.sh     # 30 scripted runs
```

---

# Iteration 2 - retest after the Developer's six fixes

Input: "Iteration 2" section of `logs/developer_log.md` (silent peek, `hit()` returns bool and
refuses finished/doubled/split-ace/bust hands, `playRound()` guard under 10 chips + `placeBet`
check, "(doubled)" on a single hand, `std::move` in `split()`, leading zeros in bets).
`src/` not edited; nothing committed. Iteration 1 content above is kept unchanged except
that the unit/black-box output files in `tests/` were overwritten by this rerun.

## Summary (iteration 2)

| Suite | Passed | Failed | Total |
|---|---|---|---|
| Build (game, `-Wall -Wextra`) | 1 | 0 | 1 |
| Unit / integration tests (229 existing incl. updated U167, + 36 new U230-U265) | 265 | 0 | 265 |
| Black-box runs (30 existing + 6 new B31-B36) | 36 | 0 | 36 |
| **Total** | **302** | **0** | **302** |

**No failures.** No regressions in any iteration 1 test.

## Build (iteration 2)

| ID | Command | Result |
|---|---|---|
| BLD2 | `g++ -std=c++17 -Wall -Wextra -o blackjack src/*.cpp` (old exe deleted first) | PASS - exit 0, zero warnings, zero errors |
| BLD2-T | `g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_tests tests/test_blackjack.cpp <src/*.cpp except main.cpp>` | PASS - exit 0, zero warnings |

Application Control did not block either executable during this rerun (the Developer
reported a block on their build; the fresh rebuild here ran first time). Nothing was bypassed.
So unlike the Developer, I could run piped `blackjack.exe` sessions this iteration, and fixes 3, 4 and 6 are
now verified by execution, not only code reading.

## Changed test

| ID | Change | Old expectation | New expectation | Actual | Result |
|---|---|---|---|---|---|
| U167 | **Changed (intentional, spec-driven - NOT a regression)** | output contains "no blackjack" and the player is prompted | output does NOT contain "no blackjack" and the player IS prompted (stack 10,A,8,6, `100 S`) | silent peek, prompt shown | PASS |

Reason: Rule Clarification 1 says the peek is silent and "nothing is revealed" when the
dealer has no blackjack; the Developer removed the message in fix 3 to match the spec.
The iteration 1 test encoded the old (spec-deviating) message. The Developer's own run of
the old suite reported U167 failing for exactly this reason (228/229); after the update it passes.

## New unit tests (U230-U265, function `testIteration2()`, appended so iteration 1 IDs are stable)

| ID | Type | Description | Input / setup | Expected | Actual | Result |
|---|---|---|---|---|---|---|
| U230 | New | parseWholeNumber '0000000050' = 50 | static InputHandler::parseWholeNumber (fix 6) | true | true | PASS |
| U231 | New | parseWholeNumber '000' = 0 | static InputHandler::parseWholeNumber (fix 6) | true | true | PASS |
| U232 | New | parseWholeNumber '0' = 0 | static InputHandler::parseWholeNumber (fix 6) | true | true | PASS |
| U233 | New | parseWholeNumber 30-digit zero-padded 50 = 50 | static InputHandler::parseWholeNumber (fix 6) | true | true | PASS |
| U234 | New | parseWholeNumber '000999999999' = 999999999 (9 significant digits) | static InputHandler::parseWholeNumber (fix 6) | true | true | PASS |
| U235 | New | parseWholeNumber '1000000000' (10 significant digits) = none | static InputHandler::parseWholeNumber (fix 6) | true | true | PASS |
| U236 | New | parseWholeNumber '1' + 20 zeros = none | static InputHandler::parseWholeNumber (fix 6) | true | true | PASS |
| U237 | New | parseWholeNumber 99999999999999999999 still none | static InputHandler::parseWholeNumber (fix 6) | true | true | PASS |
| U238 | New | parseWholeNumber '-050' still none | static InputHandler::parseWholeNumber (fix 6) | true | true | PASS |
| U239 | New | parseWholeNumber '0050abc' still none | static InputHandler::parseWholeNumber (fix 6) | true | true | PASS |
| U240 | New | readBet rejects 000 and 0000000005 (range), accepts 0000000050 -> 50 | readBet on `000`,`0000000005`,`0000000050` (fix 6) | true | true | PASS |
| U241 | New | hit() refused on a doubled hand | Player(1000) bet 100, stack 5,6,10 + double; then hit(0) (fix 2) | true | true | PASS |
| U242 | New | doubled hand still 3 cards | Player(1000) bet 100, stack 5,6,10 + double; then hit(0) (fix 2) | 3 | 3 | PASS |
| U243 | New | 312 cards unchanged after refused hit (doubled) | Player(1000) bet 100, stack 5,6,10 + double; then hit(0) (fix 2) | 312 | 312 | PASS |
| U244 | New | 312 total (doubled) | Player(1000) bet 100, stack 5,6,10 + double; then hit(0) (fix 2) | 312 | 312 | PASS |
| U245 | New | hit() refused on both split-ace hands | Player bet 100, stack A,A,K,5, split; then hit(0), hit(1) (fix 2) | true | true | PASS |
| U246 | New | split-ace hands still 2 cards each | Player bet 100, stack A,A,K,5, split; then hit(0), hit(1) (fix 2) | true | true | PASS |
| U247 | New | draw pile unchanged after refused hits (split aces) | Player bet 100, stack A,A,K,5, split; then hit(0), hit(1) (fix 2) | 308 | 308 | PASS |
| U248 | New | 312 total (split aces) | Player bet 100, stack A,A,K,5, split; then hit(0), hit(1) (fix 2) | 312 | 312 | PASS |
| U249 | New | hit() refused on a bust hand | Player bet 100, stack 10,K,5 (bust 25); then hit(0) (fix 2) | true | true | PASS |
| U250 | New | draw pile unchanged after refused hit (bust) | Player bet 100, stack 10,K,5 (bust 25); then hit(0) (fix 2) | 309 | 309 | PASS |
| U251 | New | 312 total (bust) | Player bet 100, stack 10,K,5 (bust 25); then hit(0) (fix 2) | 312 | 312 | PASS |
| U252 | New | hit() refused on a stood hand | Player stack 10,2, stand(0); hit(0); hit(5) (fix 2) | true | true | PASS |
| U253 | New | hit() with invalid hand index returns false (no throw) | Player stack 10,2, stand(0); hit(0); hit(5) (fix 2) | true | true | PASS |
| U254 | New | 312 total (stood / invalid index) | Player stack 10,2, stand(0); hit(0); hit(5) (fix 2) | 312 | 312 | PASS |
| U255 | New | hit() still allowed on a normal hand | Player stack 2,3: second hit on live hand (fix 2 regression) | true | true | PASS |
| U256 | New | setup: bankroll 5 | Game: lose 500, lose 495 (stack 10,10,7,9 x2) -> 5 chips; playRound() with `100` still queued (fix 1) | 5 | 5 | PASS |
| U257 | New | playRound() with 5 chips returns false | Game: lose 500, lose 495 (stack 10,10,7,9 x2) -> 5 chips; playRound() with `100` still queued (fix 1) | true | true | PASS |
| U258 | New | playRound() with 5 chips prints no bet prompt | Game: lose 500, lose 495 (stack 10,10,7,9 x2) -> 5 chips; playRound() with `100` still queued (fix 1) | true | true | PASS |
| U259 | New | playRound() with 5 chips deals nothing | Game: lose 500, lose 495 (stack 10,10,7,9 x2) -> 5 chips; playRound() with `100` still queued (fix 1) | true | true | PASS |
| U260 | New | playRound() with 5 chips: bankroll unchanged | Game: lose 500, lose 495 (stack 10,10,7,9 x2) -> 5 chips; playRound() with `100` still queued (fix 1) | 5 | 5 | PASS |
| U261 | New | playRound() with 5 chips consumed no input | Game: lose 500, lose 495 (stack 10,10,7,9 x2) -> 5 chips; playRound() with `100` still queued (fix 1) | "100" | "100" | PASS |
| U262 | New | single doubled hand shows 'bet 200 (doubled)' | Game stack 5,10,6,7,10 `100 D` / stack 10,10,9,7 `100 S` (fix 4) | true | true | PASS |
| U263 | New | non-doubled hand has no '(doubled)' label | Game stack 5,10,6,7,10 `100 D` / stack 10,10,9,7 `100 S` (fix 4) | true | true | PASS |
| U264 | New | dealer 10-up no BJ: silent peek, player prompted, hole hidden | Game stack 10,K,8,7 `100 S` (fix 3) | true | true | PASS |
| U265 | New | dealer 10-up 17 vs 18: bankroll 1100 | Game stack 10,K,8,7 `100 S` (fix 3) | 1100 | 1100 | PASS |

## New black-box runs (`tests/blackbox.sh`)

| ID | Description | Input / setup (seed: stdin) | Expected | Actual | Result |
|---|---|---|---|---|---|
| B31 | Leading zeros accepted | 1: `0000000050`,`S`,`Q` | bet 50, no rejection, ends 1050 | `You    : [JD] [KC]  (20)   bet 50`, final 1050, exit 0 | PASS |
| B32 | `000` = 0 rejected by range | 1: `000`,`100`,`S`,`Q` | "Bet must be between 10 and 500", then 1100 | as expected, exit 0 | PASS |
| B33 | Huge still rejected; zero-padded 50 accepted | 1: `1`+20 zeros, 30 zeros+`50`, `S`,`Q` | first rejected (range), second = bet 50, 1050 | as expected, exit 0 | PASS |
| B34 | Silent peek, dealer A-up no BJ | 6: `100`,`S`,`Q` | `Dealer : [AC] [?]`, move prompt, no "no blackjack"/"checks the hole" | as expected | PASS |
| B35 | Silent peek, dealer K-up no BJ | 10: `100`,`S`,`Q` | `Dealer : [KS] [?]`, move prompt, no peek text | as expected | PASS |
| B36 | Single doubled hand label | 7: `100`,`D`,`Q` | `bet 200 (doubled)` | `You    : [8D] [6H] [2S]   (16)   bet 200 (doubled)` | PASS |

## Full rerun results

- Unit suite: `SUMMARY: 265 passed, 0 failed, 265 total` (exit 0). U001-U229 identical results to
  iteration 1 except U167's new wording; the seeded long-session stats are unchanged
  (1226 rounds, 19 splits, 352 doubles, 15 reshuffles, 312 cards after every round).
- Black-box suite: `BLACKBOX SUMMARY: 36 passed, 0 failed, 36 total`. B01-B30 all still pass
  (B29: 767 rounds, 15 reshuffles, GAME OVER at 5; no hangs, no non-zero exits).

## Failures for the Developer (iteration 2)

None. Nothing to reproduce.

## Excerpts (iteration 2)

Silent peek with a 10-value up card (B35, seed 10) - no peek message, hole still hidden:
```
Place your bet (10-500):
  Dealer : [KS] [?]                    (showing 10)
  You    : [10S] [5S]                  (15)   bet 100
Your move: [H]it  [S]tand  [D]ouble >
```

Single doubled hand (B36, seed 7):
```
  You    : [8D] [6H] [2S]              (16)   bet 200 (doubled)
```

Leading zeros (B31, seed 1, input `0000000050`):
```
  Dealer : [4H] [?]                    (showing 4)
  You    : [JD] [KC]                   (20)   bet 50
```
