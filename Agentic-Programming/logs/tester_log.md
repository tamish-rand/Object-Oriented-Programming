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

---

# Phase 2: GUI

Input: "Graphical Version (Phase 2)" section of `DevelopmentDoc.md` and the "Phase 2: GUI" section
of `logs/developer_log.md`. New code under test: `src/Rules.*`, `src/BlackjackTable.*`,
`Dealer::mustHit()/drawStep()`, `gui/*`. `src/` and `gui/` were not edited. Nothing committed.

## Summary (Phase 2)

| Suite | Passed | Failed | Total |
|---|---|---|---|
| Builds (console, GUI, unit-test binary, table-test binary; all `-Wall -Wextra`) | 4 | 0 | 4 |
| Regression: existing unit suite `tests/test_blackjack.cpp` (U001-U265) | 265 | 0 | 265 |
| Regression: black-box runs `tests/blackbox.sh` (B01-B36) | 36 | 0 | 36 |
| New: `BlackjackTable` unit tests `tests/test_table.cpp` (T001-T270) | 270 | 0 | 270 |
| New: GUI runs (3 autoplay + 10 bad-argument cases, G01-G13) | 13 | 0 | 13 |
| **Total** | **588** | **0** | **588** |

**No failures.** No regressions after the Rules/Dealer refactor.
Manual visual checks (appearance, layout, colours, card faces, button look, banners, F12
screenshot quality) are **left to the human programmer in the loop**; the tests here check the
model and the autoplay invariants, not how the screen looks.

## Build (Phase 2)

Toolchain: MSYS2 ucrt64 `g++.exe (Rev5, Built by MSYS2 project) 16.1.0`, `PATH=/c/msys64/ucrt64/bin:$PATH`.

| ID | Command | Result |
|---|---|---|
| BLD-P2-1 | `g++ -std=c++17 -Wall -Wextra -o blackjack src/*.cpp` | Compile clean, **link failed: `cannot open output file blackjack.exe: Permission denied`**. A `blackjack.exe` process (PID 14020, the user's, not started by the Tester) is still running and locks the file. Not killed. Environment issue, not a code failure. |
| BLD-P2-1b | `g++ -std=c++17 -Wall -Wextra -o tests/blackjack_console src/*.cpp` | PASS - exit 0, zero warnings. This build is the one the black-box suite ran against. |
| BLD-P2-2 | `g++ -std=c++17 -Wall -Wextra -Isrc -o blackjack_gui gui/*.cpp src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp -lraylib -lopengl32 -lgdi32 -lwinmm` | PASS - exit 0, zero warnings |
| BLD-P2-3 | `g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_tests tests/test_blackjack.cpp <src/*.cpp except main.cpp>` | PASS - exit 0, zero warnings |
| BLD-P2-4 | `g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_table_tests tests/test_table.cpp src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp` (no raylib) | PASS - exit 0, zero warnings |

Windows Application Control did not block any of the fresh executables. Nothing was bypassed.

## Regression rerun

| Suite | Command | Result |
|---|---|---|
| Unit | `./tests/run_tests > tests/unit_output.txt` | **265 passed, 0 failed, 265 total** (exit 0). Same count and IDs as iteration 2; `Game::evaluate/payout` forwarding to `Rules` and `Dealer::playTurn` via `drawStep` changed no result. |
| Black-box | `BLACKJACK_EXE=./tests/blackjack_console.exe bash tests/blackbox.sh > tests/blackbox_output.txt` | **36 passed, 0 failed, 36 total**. B29: 767 bet prompts, 15 reshuffles, no negative bankroll. B30: 35 rounds, 9 doubles. |

Test-script change: `tests/blackbox.sh` now reads the executable from `BLACKJACK_EXE`
(default `./blackjack.exe`, so the old command still works), so it can be pointed at another
build while `blackjack.exe` is locked. No case was changed.
`tests/blackbox_out/B23/B26/B27/B30.txt` differ from the committed copies only because those
runs use a random shuffle or random input by design.

## New `BlackjackTable` unit tests (`tests/test_table.cpp`, T001-T270)

**How the shoe is stacked:** `BlackjackTable` owns its `Shoe` privately and has no test hook
for it (unlike `Game::shoe()` in the console version). To use the existing `Shoe::stackTop()`
without editing `src/`, the test reaches the private `shoe_` member through the standard
"explicit template instantiation ignores access checks" idiom (`ShoeAccess` block at the top of
the file; standard C++, no `#define private public`). Deal order is player, dealer up, player,
dealer hole, then later draws in order. Notation in "setup": `P 10,7 / D 9,8` = player gets
10 and 7, dealer up 9, hole 8.
*Suggestion for the Developer (not a failure):* a `Shoe& shoeForTesting()` or a constructor
taking a `Shoe` would make this hack unnecessary.

**"refused ... nothing changes" tests** take a snapshot of everything observable before and
after the call (state, draw pile, discard pile, bankroll, pending bet, current bet, every
player card, dealer cards, hand count, active hand, hole flag, results, round net). They pass
only if the action returned `false` **and** the snapshot is identical.

**Fuzz tests (T264-T270):** 5 seeds x 2000 rounds = **10,000 rounds, 419,288 random actions**
(every action of the API, including random `placeBet` / `addChips` amounts from -20 to 700, so
most calls are illegal). 356,664 calls were refused with no change; 165 splits, 2,707 doubles,
222 reshuffles and 346 game overs (each followed by Play Again) were exercised. After **every**
action the test checks: 312 cards accounted (and shoe + hands raw count = 312); bankroll >= 0;
`can...()` agrees with what the action returned; a refused action changed nothing; only legal
state transitions (`Betting -> PlayerTurn | RoundOver`, `PlayerTurn -> DealerTurn`,
`DealerTurn -> RoundOver`, `RoundOver -> Betting | GameOver`, `GameOver -> Betting`); hole card
not revealed in Betting or PlayerTurn; chips conserved mid-round (bankroll + bets on table =
bankroll at round start). At each RoundOver: bankroll = start + `roundNet()`, each result's net
= `Rules::payout - bet`, result bets = stake, hole revealed, dealer >= 17 unless all hands bust
or a natural/peek ended the round, dealer drew nothing when all hands bust, dealer never drew a
card while already at >= 17 (hard or soft). At each `nextRound`: all 312 cards back in the shoe,
and a reshuffle leaves all 312 in the draw pile. GameOver only with bankroll < 10; Play Again
resets to 1000.

| ID | Description | Setup | Expected | Actual | Result |
|---|---|---|---|---|---|
| T001 | new table starts in Betting | new table, seed 1 | Betting | Betting | PASS |
| T002 | new table bankroll 1000 | new table, seed 1 | 1000 | 1000 | PASS |
| T003 | new table pending bet 0 | new table, seed 1 | 0 | 0 | PASS |
| T004 | new table 312 cards in shoe | new table, seed 1 | 312 | 312 | PASS |
| T005 | new table totalCardsAccounted 312 | new table, seed 1 | 312 | 312 | PASS |
| T006 | placeBet(100) accepted | stack P 10,8 / D 9,8; bet 100; stand | true | true | PASS |
| T007 | Betting -> PlayerTurn after the deal | stack P 10,8 / D 9,8; bet 100; stand | PlayerTurn | PlayerTurn | PASS |
| T008 | bet taken: bankroll 900 | stack P 10,8 / D 9,8; bet 100; stand | 900 | 900 | PASS |
| T009 | currentBet 100 during PlayerTurn | stack P 10,8 / D 9,8; bet 100; stand | 100 | 100 | PASS |
| T010 | player 2 cards, dealer 2 cards | stack P 10,8 / D 9,8; bet 100; stand | 22 | 22 | PASS |
| T011 | shoe 308 after initial deal | stack P 10,8 / D 9,8; bet 100; stand | 308 | 308 | PASS |
| T012 | 312 accounted during PlayerTurn | stack P 10,8 / D 9,8; bet 100; stand | 312 | 312 | PASS |
| T013 | stand accepted | stack P 10,8 / D 9,8; bet 100; stand | true | true | PASS |
| T014 | PlayerTurn -> DealerTurn after stand | stack P 10,8 / D 9,8; bet 100; stand | DealerTurn | DealerTurn | PASS |
| T015 | dealerStep 1 accepted (flip) | stack P 10,8 / D 9,8; bet 100; stand | true | true | PASS |
| T016 | still DealerTurn after flip | stack P 10,8 / D 9,8; bet 100; stand | DealerTurn | DealerTurn | PASS |
| T017 | dealerStep 2 accepted (dealer 17 settles) | stack P 10,8 / D 9,8; bet 100; stand | true | true | PASS |
| T018 | DealerTurn -> RoundOver | stack P 10,8 / D 9,8; bet 100; stand | RoundOver | RoundOver | PASS |
| T019 | one result, Win | stack P 10,8 / D 9,8; bet 100; stand | Win | Win | PASS |
| T020 | bankroll 1100 after 18 vs 17 | stack P 10,8 / D 9,8; bet 100; stand | 1100 | 1100 | PASS |
| T021 | roundNet +100 | stack P 10,8 / D 9,8; bet 100; stand | 100 | 100 | PASS |
| T022 | nextRound accepted | stack P 10,8 / D 9,8; bet 100; stand | true | true | PASS |
| T023 | RoundOver -> Betting | stack P 10,8 / D 9,8; bet 100; stand | Betting | Betting | PASS |
| T024 | all 312 cards back in shoe (draw+discard) | stack P 10,8 / D 9,8; bet 100; stand | 312 | 312 | PASS |
| T025 | hands empty after nextRound | stack P 10,8 / D 9,8; bet 100; stand | 0 | 0 | PASS |
| T026 | previous bet 100 re-offered as pending | stack P 10,8 / D 9,8; bet 100; stand | 100 | 100 | PASS |
| T027 | results cleared after nextRound | stack P 10,8 / D 9,8; bet 100; stand | 0 | 0 | PASS |
| T028 | lost all-in: bankroll 0 in RoundOver | bankroll 100, stack P 10,7 / D 10,9; bet 100; stand | 0 | 0 | PASS |
| T029 | nextRound accepted | bankroll 100, stack P 10,7 / D 10,9; bet 100; stand | true | true | PASS |
| T030 | RoundOver -> GameOver when bankroll < 10 | bankroll 100, stack P 10,7 / D 10,9; bet 100; stand | GameOver | GameOver | PASS |
| T031 | playAgain accepted | bankroll 100, stack P 10,7 / D 10,9; bet 100; stand | true | true | PASS |
| T032 | GameOver -> Betting after Play Again | bankroll 100, stack P 10,7 / D 10,9; bet 100; stand | Betting | Betting | PASS |
| T033 | hit refused in Betting, nothing changes | new table (Betting), pending 0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T034 | stand refused in Betting, nothing changes | new table (Betting), pending 0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T035 | doubleDown refused in Betting, nothing changes | new table (Betting), pending 0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T036 | split refused in Betting, nothing changes | new table (Betting), pending 0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T037 | dealerStep refused in Betting, nothing changes | new table (Betting), pending 0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T038 | nextRound refused in Betting, nothing changes | new table (Betting), pending 0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T039 | playAgain refused in Betting, nothing changes | new table (Betting), pending 0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T040 | deal with pending 0 refused in Betting, nothing changes | new table (Betting), pending 0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T041 | clearBet with pending 0 refused in Betting, nothing changes | new table (Betting), pending 0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T042 | can* queries all false in Betting | new table (Betting), pending 0 | true | true | PASS |
| T043 | placeBet(100) refused in PlayerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100 (PlayerTurn) | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T044 | addChips(10) refused in PlayerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100 (PlayerTurn) | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T045 | clearBet refused in PlayerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100 (PlayerTurn) | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T046 | deal refused in PlayerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100 (PlayerTurn) | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T047 | dealerStep refused in PlayerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100 (PlayerTurn) | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T048 | nextRound refused in PlayerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100 (PlayerTurn) | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T049 | playAgain refused in PlayerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100 (PlayerTurn) | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T050 | split on 10,6 (not a pair) refused in PlayerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100 (PlayerTurn) | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T051 | canAddChips/canDeal/canClearBet false in PlayerTurn | stack P 10,6 / D 9,7; bet 100 (PlayerTurn) | true | true | PASS |
| T052 | hit refused in DealerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100; stand (DealerTurn, hole hidden) | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T053 | stand refused in DealerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100; stand (DealerTurn, hole hidden) | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T054 | doubleDown refused in DealerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100; stand (DealerTurn, hole hidden) | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T055 | split refused in DealerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100; stand (DealerTurn, hole hidden) | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T056 | placeBet(50) refused in DealerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100; stand (DealerTurn, hole hidden) | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T057 | addChips(25) refused in DealerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100; stand (DealerTurn, hole hidden) | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T058 | nextRound refused in DealerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100; stand (DealerTurn, hole hidden) | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T059 | playAgain refused in DealerTurn, nothing changes | stack P 10,6 / D 9,7; bet 100; stand (DealerTurn, hole hidden) | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, DealerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T060 | hit refused in RoundOver, nothing changes | stack P 10,8 / D 9,8; bet 100; stand; dealer done (RoundOver) | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | PASS |
| T061 | stand refused in RoundOver, nothing changes | stack P 10,8 / D 9,8; bet 100; stand; dealer done (RoundOver) | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | PASS |
| T062 | doubleDown refused in RoundOver, nothing changes | stack P 10,8 / D 9,8; bet 100; stand; dealer done (RoundOver) | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | PASS |
| T063 | split refused in RoundOver, nothing changes | stack P 10,8 / D 9,8; bet 100; stand; dealer done (RoundOver) | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | PASS |
| T064 | dealerStep refused in RoundOver, nothing changes | stack P 10,8 / D 9,8; bet 100; stand; dealer done (RoundOver) | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | PASS |
| T065 | placeBet(100) refused in RoundOver, nothing changes | stack P 10,8 / D 9,8; bet 100; stand; dealer done (RoundOver) | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | PASS |
| T066 | addChips(10) refused in RoundOver, nothing changes | stack P 10,8 / D 9,8; bet 100; stand; dealer done (RoundOver) | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | PASS |
| T067 | deal refused in RoundOver, nothing changes | stack P 10,8 / D 9,8; bet 100; stand; dealer done (RoundOver) | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | PASS |
| T068 | playAgain refused in RoundOver, nothing changes | stack P 10,8 / D 9,8; bet 100; stand; dealer done (RoundOver) | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | false, RoundOver shoe=308 bank=1100 pend=100 cards P2/D2 | PASS |
| T069 | placeBet(10) refused in GameOver, nothing changes | bankroll 100, lose 100 -> nextRound (GameOver) | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | PASS |
| T070 | addChips(10) refused in GameOver, nothing changes | bankroll 100, lose 100 -> nextRound (GameOver) | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | PASS |
| T071 | deal refused in GameOver, nothing changes | bankroll 100, lose 100 -> nextRound (GameOver) | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | PASS |
| T072 | hit refused in GameOver, nothing changes | bankroll 100, lose 100 -> nextRound (GameOver) | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | PASS |
| T073 | stand refused in GameOver, nothing changes | bankroll 100, lose 100 -> nextRound (GameOver) | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | PASS |
| T074 | dealerStep refused in GameOver, nothing changes | bankroll 100, lose 100 -> nextRound (GameOver) | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | PASS |
| T075 | nextRound refused in GameOver, nothing changes | bankroll 100, lose 100 -> nextRound (GameOver) | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | false, GameOver shoe=308 bank=0 pend=0 cards P0/D0 | PASS |
| T076 | placeBet(9) refused in Betting, nothing changes | new table, bankroll 1000 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T077 | placeBet(0) refused in Betting, nothing changes | new table, bankroll 1000 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T078 | placeBet(-50) refused in Betting, nothing changes | new table, bankroll 1000 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T079 | placeBet(501) refused in Betting, nothing changes | new table, bankroll 1000 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T080 | maxBet = 500 with bankroll 1000 | new table, bankroll 1000 | 500 | 500 | PASS |
| T081 | addChips(0) refused in Betting, nothing changes | new table, bankroll 1000 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T082 | addChips(-10) refused in Betting, nothing changes | new table, bankroll 1000 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T083 | addChips(501) refused in Betting, nothing changes | new table, bankroll 1000 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=0 cards P0/D0 | PASS |
| T084 | addChips(500) accepted | new table, bankroll 1000 | true | true | PASS |
| T085 | addChips(10) above 500 refused in Betting, nothing changes | new table, bankroll 1000 | false, Betting shoe=312 bank=1000 pend=500 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=500 cards P0/D0 | PASS |
| T086 | pending stays 500 | new table, bankroll 1000 | 500 | 500 | PASS |
| T087 | clearBet accepted | new table, bankroll 1000 | true | true | PASS |
| T088 | pending 0 after clear | new table, bankroll 1000 | 0 | 0 | PASS |
| T089 | pending 5: canDeal false (below 10) | new table, bankroll 1000 | true | true | PASS |
| T090 | deal with pending 5 refused in Betting, nothing changes | new table, bankroll 1000 | false, Betting shoe=312 bank=1000 pend=5 cards P0/D0 | false, Betting shoe=312 bank=1000 pend=5 cards P0/D0 | PASS |
| T091 | pending 10: canDeal true | new table, bankroll 1000 | true | true | PASS |
| T092 | placeBet(10) accepted (minimum) | fresh table; placeBet(10) | true | true | PASS |
| T093 | bankroll 990 after bet 10 | fresh table; placeBet(10) | 990 | 990 | PASS |
| T094 | placeBet(500) accepted (maximum) | fresh table; placeBet(500) | true | true | PASS |
| T095 | bankroll 500 after bet 500 | fresh table; placeBet(500) | 500 | 500 | PASS |
| T096 | five +100 chips accepted | fresh table; chips 100+100+100+100+100 then deal | true | true | PASS |
| T097 | deal() accepted with pending 500 | fresh table; chips 100+100+100+100+100 then deal | true | true | PASS |
| T098 | deal() takes the pending bet: bankroll 500 | fresh table; chips 100+100+100+100+100 then deal | 500 | 500 | PASS |
| T099 | deal() leaves Betting | fresh table; chips 100+100+100+100+100 then deal | true | true | PASS |
| T100 | maxBet = bankroll 250 | bankroll 250 | 250 | 250 | PASS |
| T101 | placeBet(251) above bankroll refused in Betting, nothing changes | bankroll 250 | false, Betting shoe=312 bank=250 pend=0 cards P0/D0 | false, Betting shoe=312 bank=250 pend=0 cards P0/D0 | PASS |
| T102 | addChips(100) to 300 > bankroll refused in Betting, nothing changes | bankroll 250 | false, Betting shoe=312 bank=250 pend=200 cards P0/D0 | false, Betting shoe=312 bank=250 pend=200 cards P0/D0 | PASS |
| T103 | addChips(25) to 225 accepted | bankroll 250 | true | true | PASS |
| T104 | addChips(25) to 250 accepted | bankroll 250 | true | true | PASS |
| T105 | addChips(10) to 260 > bankroll refused in Betting, nothing changes | bankroll 250 | false, Betting shoe=312 bank=250 pend=250 cards P0/D0 | false, Betting shoe=312 bank=250 pend=250 cards P0/D0 | PASS |
| T106 | deal of the whole 250 bankroll accepted | bankroll 250 | true | true | PASS |
| T107 | bankroll 0 after betting it all | bankroll 250 | 0 | 0 | PASS |
| T108 | re-offered bet reduced to bankroll 200 | bankroll 500, bet 300, lose (P 10,7 / D 10,9) | 200 | 200 | PASS |
| T109 | re-offered bet is dealable | bankroll 500, bet 300, lose (P 10,7 / D 10,9) | true | true | PASS |
| T110 | canDoubleDown on first two cards | P 10,6 / D 9,7, bet 100, next card 5 | true | true | PASS |
| T111 | doubleDown accepted | P 10,6 / D 9,7, bet 100, next card 5 | true | true | PASS |
| T112 | double: exactly one card drawn (3 cards) | P 10,6 / D 9,7, bet 100, next card 5 | 3 | 3 | PASS |
| T113 | double: bet 200 | P 10,6 / D 9,7, bet 100, next card 5 | 200 | 200 | PASS |
| T114 | double: bankroll 800 | P 10,6 / D 9,7, bet 100, next card 5 | 800 | 800 | PASS |
| T115 | double: turn over -> DealerTurn | P 10,6 / D 9,7, bet 100, next card 5 | DealerTurn | DealerTurn | PASS |
| T116 | doubled hand settles with bet 200 | P 10,6 / D 9,7, bet 100, next card 5 | 200 | 200 | PASS |
| T117 | doubleDown after a hit refused in PlayerTurn, nothing changes | P 5,3 / D 9,7, bet 100; hit 2 | false, PlayerTurn shoe=307 bank=900 pend=100 cards P3/D2 | false, PlayerTurn shoe=307 bank=900 pend=100 cards P3/D2 | PASS |
| T118 | canDoubleDown false when unaffordable | bankroll 150, P 5,6 / D 9,7, bet 100 (50 left) | true | true | PASS |
| T119 | doubleDown unaffordable refused in PlayerTurn, nothing changes | bankroll 150, P 5,6 / D 9,7, bet 100 (50 left) | false, PlayerTurn shoe=308 bank=50 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=50 pend=100 cards P2/D2 | PASS |
| T120 | doubleDown with exactly enough accepted | bankroll 200, P 5,6 / D 9,7, bet 100 (exactly 100 left), next 10 | true | true | PASS |
| T121 | bankroll 0 after exact double | bankroll 200, P 5,6 / D 9,7, bet 100 (exactly 100 left), next 10 | 0 | 0 | PASS |
| T122 | canSplit on 8,8 | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | true | true | PASS |
| T123 | split accepted | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | true | true | PASS |
| T124 | two hands after split | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | 2 | 2 | PASS |
| T125 | each split hand has 2 cards | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | 22 | 22 | PASS |
| T126 | each split hand bet 100 | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | 200 | 200 | PASS |
| T127 | bankroll 800 after split | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | 800 | 800 | PASS |
| T128 | currentBet 200 after split | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | 200 | 200 | PASS |
| T129 | active hand 0 after split | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | 0 | 0 | PASS |
| T130 | still PlayerTurn after split | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | PlayerTurn | PlayerTurn | PASS |
| T131 | second split (8,3 hand, split used) refused in PlayerTurn, nothing changes | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | false, PlayerTurn shoe=306 bank=800 pend=100 cards P4/D2 | false, PlayerTurn shoe=306 bank=800 pend=100 cards P4/D2 | PASS |
| T132 | double allowed on fresh split hand (8,3) | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | true | true | PASS |
| T133 | hit hand 1 (8,3 + 8 = 19) | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | true | true | PASS |
| T134 | stand hand 1 | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | true | true | PASS |
| T135 | active hand moves to hand 2 | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | 1 | 1 | PASS |
| T136 | hand 1 untouched after moving on (19) | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | 19 | 19 | PASS |
| T137 | stand hand 2 | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | true | true | PASS |
| T138 | after both hands -> DealerTurn | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | DealerTurn | DealerTurn | PASS |
| T139 | two results after split | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | 2 | 2 | PASS |
| T140 | split round: 312 cards accounted after settle | P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit) | 312 | 312 | PASS |
| T141 | resplit of 8,8 (only one split per round) refused in PlayerTurn, nothing changes | P 8,8 / D 9,7, re-pair: split, next 8 to hand 1 | false, PlayerTurn shoe=306 bank=800 pend=100 cards P4/D2 | false, PlayerTurn shoe=306 bank=800 pend=100 cards P4/D2 | PASS |
| T142 | split K,Q (different ranks) refused in PlayerTurn, nothing changes | P K,Q / D 9,7, bet 100 | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=900 pend=100 cards P2/D2 | PASS |
| T143 | canSplit false when unaffordable | bankroll 150, P 8,8 / D 9,7, bet 100 | true | true | PASS |
| T144 | split unaffordable refused in PlayerTurn, nothing changes | bankroll 150, P 8,8 / D 9,7, bet 100 | false, PlayerTurn shoe=308 bank=50 pend=100 cards P2/D2 | false, PlayerTurn shoe=308 bank=50 pend=100 cards P2/D2 | PASS |
| T145 | split after a hit (3 cards) refused in PlayerTurn, nothing changes | P 8,8 / D 9,7, bet 100; hit 2 | false, PlayerTurn shoe=307 bank=900 pend=100 cards P3/D2 | false, PlayerTurn shoe=307 bank=900 pend=100 cards P3/D2 | PASS |
| T146 | split aces accepted | P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2) | true | true | PASS |
| T147 | split aces: both hands finished | P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2) | true | true | PASS |
| T148 | split aces: one card each (2 cards per hand) | P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2) | 22 | 22 | PASS |
| T149 | split aces: straight to DealerTurn | P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2) | DealerTurn | DealerTurn | PASS |
| T150 | split aces: hit refused | P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2) | true | true | PASS |
| T151 | split aces: A+K is not blackjack | P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2) | true | true | PASS |
| T152 | split aces: A+K vs 17 is Win (1:1, not 3:2) | P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2) | Win | Win | PASS |
| T153 | split aces: A+K net +100 | P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2) | 100 | 100 | PASS |
| T154 | split aces: A+5 (soft 16) vs 17 Lose net -100 | P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2) | -100 | -100 | PASS |
| T155 | split aces: bankroll 1000 (+100 -100) | P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2) | 1000 | 1000 | PASS |
| T156 | placeBet accepted | P 10,7 / D A,K, bet 100 | true | true | PASS |
| T157 | dealer A-up blackjack: round ends at once (RoundOver) | P 10,7 / D A,K, bet 100 | RoundOver | RoundOver | PASS |
| T158 | dealerHadBlackjack true | P 10,7 / D A,K, bet 100 | true | true | PASS |
| T159 | hole revealed on dealer blackjack | P 10,7 / D A,K, bet 100 | true | true | PASS |
| T160 | player loses 100 | P 10,7 / D A,K, bet 100 | -100 | -100 | PASS |
| T161 | outcome Lose | P 10,7 / D A,K, bet 100 | Lose | Lose | PASS |
| T162 | no player action possible | P 10,7 / D A,K, bet 100 | true | true | PASS |
| T163 | player still has 2 cards | P 10,7 / D A,K, bet 100 | 2 | 2 | PASS |
| T164 | dealer 10-up blackjack: RoundOver | P 9,9 / D K,A, bet 100 | RoundOver | RoundOver | PASS |
| T165 | split refused after peek blackjack | P 9,9 / D K,A, bet 100 | true | true | PASS |
| T166 | bankroll 900 | P 9,9 / D K,A, bet 100 | 900 | 900 | PASS |
| T167 | dealer A-up without blackjack: PlayerTurn | P 10,7 / D A,9, bet 100 | PlayerTurn | PlayerTurn | PASS |
| T168 | hole still hidden (silent peek) | P 10,7 / D A,9, bet 100 | true | true | PASS |
| T169 | dealerHadBlackjack false | P 10,7 / D A,9, bet 100 | true | true | PASS |
| T170 | both blackjack: RoundOver | P A,K / D A,Q, bet 100 | RoundOver | RoundOver | PASS |
| T171 | both blackjack: Push | P A,K / D A,Q, bet 100 | Push | Push | PASS |
| T172 | both blackjack: bankroll 1000 | P A,K / D A,Q, bet 100 | 1000 | 1000 | PASS |
| T173 | player natural: RoundOver at once | P A,K / D 9,7, bet 100 | RoundOver | RoundOver | PASS |
| T174 | player natural: Blackjack | P A,K / D 9,7, bet 100 | Blackjack | Blackjack | PASS |
| T175 | player natural: net +150 (3:2) | P A,K / D 9,7, bet 100 | 150 | 150 | PASS |
| T176 | player natural: bankroll 1150 | P A,K / D 9,7, bet 100 | 1150 | 1150 | PASS |
| T177 | player natural: dealer drew nothing | P A,K / D 9,7, bet 100 | 2 | 2 | PASS |
| T178 | blackjack on 15 pays 22 (3:2 rounded down) | P A,J / D 9,7, bet 15 | 22 | 22 | PASS |
| T179 | bankroll 1022 | P A,J / D 9,7, bet 15 | 1022 | 1022 | PASS |
| T180 | hole hidden at start of DealerTurn | P 10,9 / D 2,3; stand; dealer draws 4,5,6 | true | true | PASS |
| T181 | step 1 flips the hole card | P 10,9 / D 2,3; stand; dealer draws 4,5,6 | true | true | PASS |
| T182 | step 1 draws nothing (2 cards) | P 10,9 / D 2,3; stand; dealer draws 4,5,6 | 2 | 2 | PASS |
| T183 | step 2 draws one card (3 cards, total 9) | P 10,9 / D 2,3; stand; dealer draws 4,5,6 | 309 | 309 | PASS |
| T184 | still DealerTurn after step 2 | P 10,9 / D 2,3; stand; dealer draws 4,5,6 | DealerTurn | DealerTurn | PASS |
| T185 | step 3 draws one card (4 cards, total 14) | P 10,9 / D 2,3; stand; dealer draws 4,5,6 | 414 | 414 | PASS |
| T186 | step 4 draws one card (5 cards, total 20) | P 10,9 / D 2,3; stand; dealer draws 4,5,6 | 520 | 520 | PASS |
| T187 | still DealerTurn at 20 until the settle step | P 10,9 / D 2,3; stand; dealer draws 4,5,6 | DealerTurn | DealerTurn | PASS |
| T188 | step 5 settles: RoundOver, no extra card | P 10,9 / D 2,3; stand; dealer draws 4,5,6 | 51 | 51 | PASS |
| T189 | 19 vs 20: Lose | P 10,9 / D 2,3; stand; dealer draws 4,5,6 | Lose | Lose | PASS |
| T190 | hard 17: dealer stands (2 cards) | P 10,9 / D 10,7; stand | 2 | 2 | PASS |
| T191 | hard 17: flip + settle = 2 steps | P 10,9 / D 10,7; stand | 2 | 2 | PASS |
| T192 | A-up 6-hole: PlayerTurn | P 10,9 / D A,6 (soft 17, no BJ); stand | PlayerTurn | PlayerTurn | PASS |
| T193 | soft 17 (A,6): dealer stands, 2 cards | P 10,9 / D A,6 (soft 17, no BJ); stand | 2 | 2 | PASS |
| T194 | 19 vs soft 17: Win | P 10,9 / D A,6 (soft 17, no BJ); stand | Win | Win | PASS |
| T195 | drawn soft 17 (2,4,A): dealer stands at 3 cards | P 10,9 / D 2,4; stand; dealer draws A (soft 17), then 10 available | 3 | 3 | PASS |
| T196 | dealer total 17 soft | P 10,9 / D 2,4; stand; dealer draws A (soft 17), then 10 available | true | true | PASS |
| T197 | dealer 16 must hit: 21 with 3 cards | P 10,9 / D 10,6; stand; dealer draws 5 | 321 | 321 | PASS |
| T198 | player bust -> DealerTurn automatically | P 10,6 / D 5,6; hit 10 (bust) | DealerTurn | DealerTurn | PASS |
| T199 | all hands bust: dealer draws no card (2 cards at 11) | P 10,6 / D 5,6; hit 10 (bust) | 2 | 2 | PASS |
| T200 | all hands bust: shoe unchanged during dealer turn | P 10,6 / D 5,6; hit 10 (bust) | 307 | 307 | PASS |
| T201 | all hands bust: hole still flipped | P 10,6 / D 5,6; hit 10 (bust) | true | true | PASS |
| T202 | all hands bust: outcome Bust | P 10,6 / D 5,6; hit 10 (bust) | Bust | Bust | PASS |
| T203 | all hands bust: flip + settle = 2 steps | P 10,6 / D 5,6; hit 10 (bust) | 2 | 2 | PASS |
| T204 | split hand 1 bust moves to hand 2 | P 8,8 / D 5,6; split; 6,6; hit 10 each (both bust) | 1 | 1 | PASS |
| T205 | both split hands bust -> DealerTurn | P 8,8 / D 5,6; split; 6,6; hit 10 each (both bust) | DealerTurn | DealerTurn | PASS |
| T206 | both split hands bust: dealer draws nothing | P 8,8 / D 5,6; split; 6,6; hit 10 each (both bust) | 2 | 2 | PASS |
| T207 | both split hands bust: net -200 | P 8,8 / D 5,6; split; 6,6; hit 10 each (both bust) | -200 | -200 | PASS |
| T208 | one split hand alive: dealer draws (3 cards, 21) | P 8,8 / D 5,6; split; 6,6; hit 10 on hand 1 (bust), stand hand 2; dealer draws 10 | 321 | 321 | PASS |
| T209 | hand at 21 stands automatically -> DealerTurn | P 10,6 / D 9,7; hit 5 -> 21 | DealerTurn | DealerTurn | PASS |
| T210 | Betting: hole not revealed (no cards) | P 2,3 / D 9,7; hit 2, hit 3 | true | true | PASS |
| T211 | PlayerTurn after deal: hole hidden | P 2,3 / D 9,7; hit 2, hit 3 | true | true | PASS |
| T212 | PlayerTurn after hit 1: hole hidden | P 2,3 / D 9,7; hit 2, hit 3 | true | true | PASS |
| T213 | PlayerTurn after hit 2: hole hidden | P 2,3 / D 9,7; hit 2, hit 3 | true | true | PASS |
| T214 | DealerTurn before first step: hole hidden | P 2,3 / D 9,7; hit 2, hit 3 | true | true | PASS |
| T215 | after first dealerStep: revealed | P 2,3 / D 9,7; hit 2, hit 3 | true | true | PASS |
| T216 | RoundOver: revealed | P 2,3 / D 9,7; hit 2, hit 3 | true | true | PASS |
| T217 | next Betting: hidden again | P 2,3 / D 9,7; hit 2, hit 3 | true | true | PASS |
| T218 | next round PlayerTurn: hidden | P 2,3 / D 9,7; hit 2, hit 3 | true | true | PASS |
| T219 | double on split hand 1 moves to hand 2 | P 8,8 / D 9,7; split; 2,3; double hand 1 (draw 10) | 1 | 1 | PASS |
| T220 | split + double, hand 2 still to play: hole hidden | P 8,8 / D 9,7; split; 2,3; double hand 1 (draw 10) | true | true | PASS |
| T221 | payout: Win 1:1 (19 vs 17) | stack 4 cards, bet 100, actions 'S' | Win net 100 bank 1100 | Win net 100 bank 1100 | PASS |
| T222 | payout: Lose (17 vs 19) | stack 4 cards, bet 100, actions 'S' | Lose net -100 bank 900 | Lose net -100 bank 900 | PASS |
| T223 | payout: Push (18 vs 18) | stack 4 cards, bet 100, actions 'S' | Push net 0 bank 1000 | Push net 0 bank 1000 | PASS |
| T224 | payout: DealerBust 1:1 (12 vs 10,6,10) | stack 5 cards, bet 100, actions 'S' | DealerBust net 100 bank 1100 | DealerBust net 100 bank 1100 | PASS |
| T225 | payout: Bust (10,6,10) | stack 5 cards, bet 100, actions 'H' | Bust net -100 bank 900 | Bust net -100 bank 900 | PASS |
| T226 | payout: Blackjack 3:2 (A,K vs 10,7) | stack 4 cards, bet 100, actions '' | Blackjack net 150 bank 1150 | Blackjack net 150 bank 1150 | PASS |
| T227 | payout: Blackjack 3:2 on odd bet 25 -> +37 | stack 4 cards, bet 25, actions '' | Blackjack net 37 bank 1037 | Blackjack net 37 bank 1037 | PASS |
| T228 | payout: Dealer blackjack beats 20 (peek) | stack 4 cards, bet 100, actions '' | Lose net -100 bank 900 | Lose net -100 bank 900 | PASS |
| T229 | payout: Both blackjack push | stack 4 cards, bet 100, actions '' | Push net 0 bank 1000 | Push net 0 bank 1000 | PASS |
| T230 | payout: Double win (11 + 10 vs 18) +200 | stack 5 cards, bet 100, actions 'D' | Win net 200 bank 1200 | Win net 200 bank 1200 | PASS |
| T231 | payout: Double lose (11 + 2 vs 18) -200 | stack 5 cards, bet 100, actions 'D' | Lose net -200 bank 800 | Lose net -200 bank 800 | PASS |
| T232 | payout: Double vs dealer bust +200 | stack 6 cards, bet 100, actions 'D' | DealerBust net 200 bank 1200 | DealerBust net 200 bank 1200 | PASS |
| T233 | payout: Three-card 21 vs dealer three-card 21 push | stack 6 cards, bet 100, actions 'H' | Push net 0 bank 1000 | Push net 0 bank 1000 | PASS |
| T234 | payout: Player bust loses even if dealer would bust | stack 6 cards, bet 100, actions 'H' | Bust net -100 bank 900 | Bust net -100 bank 900 | PASS |
| T235 | payout: Split: hand1 19 Win, hand2 15 Lose vs 18 -> net 0 | stack 6 cards, bet 100, actions 'PSS' | Win net 0 bank 1000 | Win net 0 bank 1000 | PASS |
| T236 | payout: Split: both win vs dealer bust +200 | stack 7 cards, bet 100, actions 'PSS' | DealerBust net 200 bank 1200 | DealerBust net 200 bank 1200 | PASS |
| T237 | payout: Split 10s: 10+A = 21 is Win (not blackjack) +100 each | stack 6 cards, bet 100, actions 'P' | Win net 200 bank 1200 | Win net 200 bank 1200 | PASS |
| T238 | after first 500 loss: Betting with 500 | default table; lose 500 twice (P 10,7 / D 10,9 x2) | Betting 500 | Betting 500 | PASS |
| T239 | bankroll 0 after second loss | default table; lose 500 twice (P 10,7 / D 10,9 x2) | 0 | 0 | PASS |
| T240 | bankroll 0 -> GameOver | default table; lose 500 twice (P 10,7 / D 10,9 x2) | GameOver | GameOver | PASS |
| T241 | GameOver: 312 cards, all in the shoe | default table; lose 500 twice (P 10,7 / D 10,9 x2) | 312 | 312 | PASS |
| T242 | GameOver: pending bet 0 | default table; lose 500 twice (P 10,7 / D 10,9 x2) | 0 | 0 | PASS |
| T243 | Play Again accepted | default table; lose 500 twice (P 10,7 / D 10,9 x2) | true | true | PASS |
| T244 | Play Again resets bankroll to 1000 | default table; lose 500 twice (P 10,7 / D 10,9 x2) | 1000 | 1000 | PASS |
| T245 | Play Again -> Betting, pending 0 | default table; lose 500 twice (P 10,7 / D 10,9 x2) | Betting 0 | Betting 0 | PASS |
| T246 | Play Again keeps 312 cards | default table; lose 500 twice (P 10,7 / D 10,9 x2) | 312 | 312 | PASS |
| T247 | Play Again: can bet again | default table; lose 500 twice (P 10,7 / D 10,9 x2) | true | true | PASS |
| T248 | second playAgain mid-round refused in PlayerTurn, nothing changes | default table; lose 500 twice (P 10,7 / D 10,9 x2) | false, PlayerTurn shoe=300 bank=900 pend=100 cards P2/D2 | false, PlayerTurn shoe=300 bank=900 pend=100 cards P2/D2 | PASS |
| T249 | bankroll 9 (< 10) -> GameOver | bankroll 19; bet 10 lose -> 9 | GameOver | GameOver | PASS |
| T250 | Play Again resets to starting bankroll 19 | bankroll 19; bet 10 lose -> 9 | true | true | PASS |
| T251 | bankroll exactly 10 -> Betting (not game over) | bankroll 20; bet 10 lose -> 10 | Betting | Betting | PASS |
| T252 | re-offered bet 10 | bankroll 20; bet 10 lose -> 10 | 10 | 10 | PASS |
| T253 | bankroll 5 at start -> GameOver immediately | table constructed with bankroll 5 | GameOver | GameOver | PASS |
| T254 | playAgain when starting bankroll < 10 refused in GameOver, nothing changes | table constructed with bankroll 5 | false, GameOver shoe=312 bank=5 pend=0 cards P0/D0 | false, GameOver shoe=312 bank=5 pend=0 cards P0/D0 | PASS |
| T255 | 300 rounds played | seed 11; 300 rounds bet 10 + stand | 300 | 300 | PASS |
| T256 | reshuffle happened at least 3 times | seed 11; 300 rounds bet 10 + stand | true | true | PASS |
| T257 | draw pile never grows during a round | seed 11; 300 rounds bet 10 + stand | 0 | 0 | PASS |
| T258 | reshuffle flag never set during a round | seed 11; 300 rounds bet 10 + stand | 0 | 0 | PASS |
| T259 | after every reshuffle all 312 cards are in the draw pile | seed 11; 300 rounds bet 10 + stand | 0 | 0 | PASS |
| T260 | reshuffle flag cleared by the next deal | seed 11; 300 rounds bet 10 + stand | 0 | 0 | PASS |
| T261 | shoe never ran far past 75% (no mid-round reshuffle needed) | seed 11; 300 rounds bet 10 + stand | true | true | PASS |
| T262 | 75% dealt while still in RoundOver: no reshuffle yet | seed 12; deal until 234 dealt, check flag only at nextRound | true | true | PASS |
| T263 | nextRound reshuffles: flag set, 312 in draw pile | seed 12; deal until 234 dealt, check flag only at nextRound | true | true | PASS |
| T264 | fuzz seed 101: invariants hold (312 cards, bankroll>=0, refused = no change, legal transitions, chips conserved, dealer rule, hole hidden) | seed 101, 2000 rounds, random legal+illegal actions | 2000 rounds, 0 violations | 2000 rounds, 0 violations; actions 83324, accepted 12598, refused 70726, splits 30, doubles 518, reshuffles 44, game overs 80 | PASS |
| T265 | fuzz seed 202: invariants hold (312 cards, bankroll>=0, refused = no change, legal transitions, chips conserved, dealer rule, hole hidden) | seed 202, 2000 rounds, random legal+illegal actions | 2000 rounds, 0 violations | 2000 rounds, 0 violations; actions 82735, accepted 12465, refused 70270, splits 38, doubles 586, reshuffles 45, game overs 58 | PASS |
| T266 | fuzz seed 303: invariants hold (312 cards, bankroll>=0, refused = no change, legal transitions, chips conserved, dealer rule, hole hidden) | seed 303, 2000 rounds, random legal+illegal actions | 2000 rounds, 0 violations | 2000 rounds, 0 violations; actions 88231, accepted 12554, refused 75677, splits 38, doubles 538, reshuffles 45, game overs 74 | PASS |
| T267 | fuzz seed 404: invariants hold (312 cards, bankroll>=0, refused = no change, legal transitions, chips conserved, dealer rule, hole hidden) | seed 404, 2000 rounds, random legal+illegal actions | 2000 rounds, 0 violations | 2000 rounds, 0 violations; actions 82555, accepted 12491, refused 70064, splits 31, doubles 508, reshuffles 44, game overs 71 | PASS |
| T268 | fuzz seed 505: invariants hold (312 cards, bankroll>=0, refused = no change, legal transitions, chips conserved, dealer rule, hole hidden) | seed 505, 2000 rounds, random legal+illegal actions | 2000 rounds, 0 violations | 2000 rounds, 0 violations; actions 82443, accepted 12516, refused 69927, splits 28, doubles 557, reshuffles 44, game overs 63 | PASS |
| T269 | fuzz total rounds | sum of the 5 fuzz seeds | 10000 | 10000 | PASS |
| T270 | fuzz exercised splits, doubles, reshuffles and game overs | sum of the 5 fuzz seeds | true | true | PASS |

Coverage map of the requested areas: state machine order T001-T032; refused actions in every
state T033-T075 (Betting, PlayerTurn, DealerTurn, RoundOver, GameOver); bet limits 10/500/bankroll
and chip building T076-T109; double and split legality/affordability, one split per round,
split aces T110-T155; dealer peek and naturals T156-T179; dealerStep one card at a time, hard 17,
soft 17 (dealt and drawn), dealer 16, no draw when all hands bust, auto-stand at 21 T180-T209;
hole card hidden until DealerTurn T210-T220; every payout type T221-T237; game over below 10,
exactly 10, Play Again reset T238-T254; reshuffle only between rounds T255-T263; random fuzz
T264-T270.

## GUI runs (`blackjack_gui.exe`)

Each run wrapped in `timeout 300` (exit 124 would mean a hang). The autoplay runs opened a
window on screen for their duration (about 40 s for 50 rounds, about 160-170 s for 200 rounds).

| ID | Command | Expected | Exit code | Output line | Result |
|---|---|---|---|---|---|
| G01 | `blackjack_gui --autoplay 50` | exit 0, AUTOPLAY PASS | 0 | `AUTOPLAY PASS: 50 rounds, 2469 frames checked, 133 illegal actions probed and refused, final bankroll 605, cards 312/312.` | PASS |
| G02 | `blackjack_gui --autoplay 200 --seed 7` | exit 0, AUTOPLAY PASS | 0 | `AUTOPLAY PASS: 200 rounds, 9582 frames checked, 484 illegal actions probed and refused, final bankroll 307, cards 312/312.` | PASS |
| G03 | `blackjack_gui --autoplay 200 --seed 2026` | exit 0, AUTOPLAY PASS | 0 | `AUTOPLAY PASS: 200 rounds, 9972 frames checked, 532 illegal actions probed and refused, final bankroll 635, cards 312/312.` | PASS |
| G04 | `blackjack_gui --autoplay` (missing N) | usage line, exit 2 | 2 | `Usage: blackjack_gui [--autoplay N] [--seed S \| S]` | PASS |
| G05 | `blackjack_gui --autoplay 0` | usage, exit 2 | 2 | usage line (same) | PASS |
| G06 | `blackjack_gui --autoplay abc` | usage, exit 2 | 2 | usage line | PASS |
| G07 | `blackjack_gui --autoplay -5` | usage, exit 2 | 2 | usage line | PASS |
| G08 | `blackjack_gui --seed` (missing S) | usage, exit 2 | 2 | usage line | PASS |
| G09 | `blackjack_gui --seed xyz` | usage, exit 2 | 2 | usage line | PASS |
| G10 | `blackjack_gui --bogus` | usage, exit 2 | 2 | usage line | PASS |
| G11 | `blackjack_gui abc` | usage, exit 2 | 2 | usage line | PASS |
| G12 | `blackjack_gui --autoplay 1234567890` (10 digits, over the 9-digit limit) | usage, exit 2 | 2 | usage line | PASS |
| G13 | `blackjack_gui 12.5` | usage, exit 2 | 2 | usage line | PASS |

The bad-argument cases print the usage line on stderr and exit before any window is opened.

## Failures for the Developer (Phase 2)

None. All 588 checks passed.

Observations (not failures):
1. `BlackjackTable` has no test hook to stack its shoe (see above). Tests work around it without touching `src/`.
2. The console executable could not be relinked in place because the user's `blackjack.exe`
   (PID 14020) holds the file. Rebuild `blackjack.exe` once that process is closed.

## Not covered here (left to the human programmer in the loop)

- Visual appearance and layout: felt colour, card faces and suit shapes, red/black suits,
  face-down pattern, soft/BUST/BLACKJACK labels, side-by-side split hands and active-hand
  highlight, greyed-out buttons, result banners, reshuffle notice, game-over screen.
- Mouse clicks, keyboard shortcuts (H/S/D/P/Enter/C/1-4/Q), F12 screenshot output in `images/`,
  closing the window mid-game, and the 0.6 s dealer pacing in normal (non-autoplay) play.
  Autoplay exercises the model actions and the hole-card drawing rule, but not real input events.

## How to re-run (Phase 2)

```
export PATH=/c/msys64/ucrt64/bin:$PATH
# table tests (no window)
g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_table_tests tests/test_table.cpp src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp
./tests/run_table_tests > tests/table_output.txt
# regression
./tests/run_tests > tests/unit_output.txt
BLACKJACK_EXE=./tests/blackjack_console.exe bash tests/blackbox.sh   # or plain bash tests/blackbox.sh
# GUI
timeout 300 ./blackjack_gui --autoplay 50; echo $?
timeout 300 ./blackjack_gui --autoplay 200 --seed 7; echo $?
timeout 300 ./blackjack_gui --bogus; echo $?    # expect usage, 2
```

---

# Phase 2, Iteration 2

Input: the "Phase 2, Iteration 2" section of `logs/developer_log.md`. The changes are: the critical Play Again
reshuffle fix through a single `enterBetting()`; `canDealerStep()`, `canNextRound()` and
`canPlayAgain()`; `Dealer::upCardText()`; autoplay moved to `gui/AutoPlayer.*` and screenshots
to `gui/ScreenshotSaver.*`; label and card-spacing layout; and the `BlackjackTable::shoeForTesting()`
test seam. `src/` and `gui/` were not edited. Nothing committed.

## Summary (Phase 2, iteration 2)

| Suite | Passed | Failed | Total |
|---|---|---|---|
| Builds (GUI, console, unit-test binary, table-test binary; all `-Wall -Wextra`, 0 warnings) | 4 | 0 | 4 |
| Regression: `tests/test_blackjack.cpp` U001-U265 | 265 | 0 | 265 |
| Regression: `tests/test_table.cpp` T001-T270 (fuzz T264-T270 now extended, see below) | 270 | 0 | 270 |
| New: `tests/test_table.cpp` T271-T365 | 95 | 0 | 95 |
| Regression: `tests/blackbox.sh` B01-B36 (against `tests/blackjack_console.exe`) | 36 | 0 | 36 |
| GUI runs: 3 autoplay + 4 bad-argument rechecks (G21-G27) | 7 | 0 | 7 |
| **Total** | **677** | **0** | **677** |

**No failures in the game code.** The critical fix is verified. The new Play Again test fails on
the iteration-1 code and passes on the fixed code (see "How the Play Again test catches the bug").
One new test (T293) failed on its first run because of **my own setup error**, not the product.
229 simulated dealt cards plus a 4-card round gives 233, which is below the 234 threshold, so no reshuffle was
due. I changed the setup to 231 dealt cards, and it passes. The game code was not involved.

Manual visual checks are again **left to the human programmer in the loop**. These are the measured label
widths (fix 2), the split-hand and long-hand card spacing (fix 6), the "showing A" / "BUST 23" /
"BLACKJACK!" wording on screen, button appearance and F12 screenshots. Autoplay does not check how anything looks.

## Build (Phase 2, iteration 2)

| ID | Command | Result |
|---|---|---|
| BLD-I2-1 | `g++ -std=c++17 -Wall -Wextra -Isrc -o blackjack_gui gui/*.cpp src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp -lraylib -lopengl32 -lgdi32 -lwinmm` (gui/*.cpp now includes AutoPlayer.cpp and ScreenshotSaver.cpp) | PASS - exit 0, 0 warnings |
| BLD-I2-2 | `g++ -std=c++17 -Wall -Wextra -o tests/blackjack_console src/*.cpp` | PASS - exit 0, 0 warnings. The user's `blackjack.exe` was not touched or killed. |
| BLD-I2-3 | `g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_tests tests/test_blackjack.cpp <src/*.cpp except main.cpp>` | PASS - exit 0, 0 warnings |
| BLD-I2-4 | `g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_table_tests tests/test_table.cpp <model files, no raylib>` | PASS - exit 0, 0 warnings. Before and after adding the new tests. |

Application Control blocked nothing.

## Regression rerun

| Suite | Result |
|---|---|
| `tests/run_tests` | **265 passed, 0 failed, 265 total** |
| `tests/run_table_tests`, unchanged iteration-1 file, before any edit | **270 passed, 0 failed, 270 total** |
| `BLACKJACK_EXE=./tests/blackjack_console.exe bash tests/blackbox.sh` | **36 passed, 0 failed, 36 total**. B23-B36 console output, including "(showing A)" / "(showing 10)" via the new `upCardText()`, still matches. |

## Changes to the test file

- **Test seam:** `tests/test_table.cpp` now stacks the shoe through `BlackjackTable::shoeForTesting()`.
  The iteration-1 private-access idiom was removed. T001-T270 keep their IDs and all still pass.
- **Fuzz extended (T264-T268):**
  - `dealerStep`, `nextRound` and `playAgain` now get their expected legality from `canDealerStep()`, `canNextRound()` and `canPlayAgain()`. Each query is also cross-checked against the state rule.
  - Play Again was already among the random actions and is now counted.
  - **New invariant:** every time the table *enters* Betting (from RoundOver or GameOver), the shoe must not need a reshuffle and must hold more than 78 cards.
  - Over 5 seeds x 2000 rounds there were 425,153 actions, 352 game overs and 352 Play Agains. **8 of those game overs were reached with an over-dealt shoe, and all 8 Play Agains reshuffled.** There were 0 violations.
  - **Gap in my iteration-1 fuzz:** it also exercised Play Again 346 times, but it had no Betting-entry invariant, so it did not catch the Evaluator's critical bug. The new invariant closes that gap.

## How the Play Again test catches the bug (T272-T288)

Setup:
- Starting bankroll 100.
- 232 cards are "dealt" by moving them draw pile -> discard pile through `shoeForTesting()` (no card is lost, so 312 still holds).
- A stacked 100-chip losing round (P 10,7 vs D 10,9) brings the total to **236 dealt (> 234)** with bankroll 0.
- `nextRound()` -> GameOver, then `playAgain()`.

- **Old code (HEAD before iteration 2):** `nextRound()` returned to GameOver before its
  reshuffle check, and `playAgain()` never checked. Play Again therefore entered Betting with
  **76 cards** in the draw pile, `reshuffledThisRound() == false`, and `needsReshuffle() == true`.
  The first round after Play Again was dealt from a 72-card shoe. T278 (notice set), T279 (312 in the draw
  pile), T281 (no reshuffle needed), T285 (> 78 cards in the first round) and T286 (308 cards) would
  all fail.
- **Proof by execution:** a scratch driver ran the same scenario against `git show HEAD` copies of
  `BlackjackTable.*`/`Dealer.*`. It used the old private-access idiom, because the old header has no
  `shoeForTesting()`. It lives in the scratchpad, not in the repo.
  - Old code output: `after playAgain: reshuffled=0 cardsInShoe=76 needsReshuffle=1`, `first round after Play Again: cardsInShoe=72`, **FAIL** (exit 1).
  - Same driver against the current code: `reshuffled=1 cardsInShoe=312 needsReshuffle=0`, first round 308, **PASS** (exit 0).
- **New code:** all of T272-T288 pass.
- **Boundary checks:**
  - T292: exactly 234 dealt also reshuffles on Play Again.
  - T289-T291: Play Again from a barely used shoe does *not* reshuffle.
  - T293: the normal `nextRound()` path still reshuffles.

## New tests (T271-T365)

Groups:
- T271: fuzz summary for the over-dealt Play Again scenario.
- T272-T293: Play Again reshuffle.
- T294-T349: `canDealerStep()` / `canNextRound()` / `canPlayAgain()`. Each query is checked against its action's actual result (run on a copy of the table) and against the state rule, in 9 table states: Betting; PlayerTurn; DealerTurn before and after the flip; RoundOver; RoundOver with bankroll 0; GameOver with starting bankroll 100; GameOver with starting bankroll 5 and with 9. Starting bankroll 10 is also checked.
- T350-T357: `Dealer::upCardText()` for an Ace, 10, J, Q, K, a 7, and an empty hand; also its use in the console `showHand`.
- T358-T365: `shoeForTesting()`.

| ID | Description | Setup | Expected | Actual | Result |
|---|---|---|---|---|---|
| T271 | fuzz reached GameOver with an over-dealt shoe and Play Again reshuffled it | sum of the 5 fuzz seeds | true | true | PASS |
| T272 | precondition: GameOver | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | GameOver | GameOver | PASS |
| T273 | precondition: 236 dealt since shuffle (> 234) | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | 236 | 236 | PASS |
| T274 | precondition: shoe needs a reshuffle at GameOver | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | true | true | PASS |
| T275 | GameOver itself does not reshuffle (draw pile 76) | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | 76 | 76 | PASS |
| T276 | playAgain accepted | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | true | true | PASS |
| T277 | Play Again -> Betting | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | Betting | Betting | PASS |
| T278 | Play Again from over-dealt shoe sets the reshuffle notice | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | true | true | PASS |
| T279 | Play Again reshuffled: 312 cards in the draw pile | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | 312 | 312 | PASS |
| T280 | Play Again reshuffled: discard pile empty | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | 0 | 0 | PASS |
| T281 | Play Again: shoe no longer needs a reshuffle | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | true | true | PASS |
| T282 | Play Again: bankroll reset to starting 100 | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | 100 | 100 | PASS |
| T283 | Play Again: pending bet 0 | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | 0 | 0 | PASS |
| T284 | first round after Play Again: deal accepted | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | true | true | PASS |
| T285 | first round after Play Again: more than 78 cards in the shoe | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | true | true | PASS |
| T286 | first round after Play Again: 308 cards in the shoe | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | 308 | 308 | PASS |
| T287 | reshuffle notice cleared by the first deal | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | true | true | PASS |
| T288 | 312 accounted in the first round after Play Again | bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 lose -> 236 dealt; nextRound | 312 | 312 | PASS |
| T289 | playAgain accepted | bankroll 100; 10 cards simulated dealt; lose 100 -> 14 dealt; nextRound; playAgain | true | true | PASS |
| T290 | Play Again from a fresh shoe: no reshuffle, no notice | bankroll 100; 10 cards simulated dealt; lose 100 -> 14 dealt; nextRound; playAgain | true | true | PASS |
| T291 | Play Again from a fresh shoe: draw pile keeps 298 | bankroll 100; 10 cards simulated dealt; lose 100 -> 14 dealt; nextRound; playAgain | 298 | 298 | PASS |
| T292 | exactly 234 dealt: Play Again reshuffles (>= 75%) | bankroll 100; 230 cards simulated dealt; lose 100 -> 234 dealt (exactly 75%); nextRound; playAgain | true | true | PASS |
| T293 | normal nextRound path still reshuffles at >= 75% | bankroll 1000 table; 231 simulated dealt; one bet-10 stand round (>= 4 cards -> >= 235 dealt); nextRound | true | true | PASS |
| T294 | canDealerStep() == dealerStep() result | Betting (fresh) | false | false | PASS |
| T295 | canNextRound() == nextRound() result | Betting (fresh) | false | false | PASS |
| T296 | canPlayAgain() == playAgain() result | Betting (fresh) | false | false | PASS |
| T297 | canDealerStep() true only in DealerTurn | Betting (fresh) | false | false | PASS |
| T298 | canNextRound() true only in RoundOver | Betting (fresh) | false | false | PASS |
| T299 | canPlayAgain() true only in GameOver with starting bankroll >= 10 | Betting (fresh) | false | false | PASS |
| T300 | canDealerStep() == dealerStep() result | PlayerTurn | false | false | PASS |
| T301 | canNextRound() == nextRound() result | PlayerTurn | false | false | PASS |
| T302 | canPlayAgain() == playAgain() result | PlayerTurn | false | false | PASS |
| T303 | canDealerStep() true only in DealerTurn | PlayerTurn | false | false | PASS |
| T304 | canNextRound() true only in RoundOver | PlayerTurn | false | false | PASS |
| T305 | canPlayAgain() true only in GameOver with starting bankroll >= 10 | PlayerTurn | false | false | PASS |
| T306 | canDealerStep() == dealerStep() result | DealerTurn, hole hidden | true | true | PASS |
| T307 | canNextRound() == nextRound() result | DealerTurn, hole hidden | false | false | PASS |
| T308 | canPlayAgain() == playAgain() result | DealerTurn, hole hidden | false | false | PASS |
| T309 | canDealerStep() true only in DealerTurn | DealerTurn, hole hidden | true | true | PASS |
| T310 | canNextRound() true only in RoundOver | DealerTurn, hole hidden | false | false | PASS |
| T311 | canPlayAgain() true only in GameOver with starting bankroll >= 10 | DealerTurn, hole hidden | false | false | PASS |
| T312 | canDealerStep() == dealerStep() result | DealerTurn, hole shown | true | true | PASS |
| T313 | canNextRound() == nextRound() result | DealerTurn, hole shown | false | false | PASS |
| T314 | canPlayAgain() == playAgain() result | DealerTurn, hole shown | false | false | PASS |
| T315 | canDealerStep() true only in DealerTurn | DealerTurn, hole shown | true | true | PASS |
| T316 | canNextRound() true only in RoundOver | DealerTurn, hole shown | false | false | PASS |
| T317 | canPlayAgain() true only in GameOver with starting bankroll >= 10 | DealerTurn, hole shown | false | false | PASS |
| T318 | canDealerStep() == dealerStep() result | RoundOver | false | false | PASS |
| T319 | canNextRound() == nextRound() result | RoundOver | true | true | PASS |
| T320 | canPlayAgain() == playAgain() result | RoundOver | false | false | PASS |
| T321 | canDealerStep() true only in DealerTurn | RoundOver | false | false | PASS |
| T322 | canNextRound() true only in RoundOver | RoundOver | true | true | PASS |
| T323 | canPlayAgain() true only in GameOver with starting bankroll >= 10 | RoundOver | false | false | PASS |
| T324 | canDealerStep() == dealerStep() result | RoundOver, bankroll 0 | false | false | PASS |
| T325 | canNextRound() == nextRound() result | RoundOver, bankroll 0 | true | true | PASS |
| T326 | canPlayAgain() == playAgain() result | RoundOver, bankroll 0 | false | false | PASS |
| T327 | canDealerStep() true only in DealerTurn | RoundOver, bankroll 0 | false | false | PASS |
| T328 | canNextRound() true only in RoundOver | RoundOver, bankroll 0 | true | true | PASS |
| T329 | canPlayAgain() true only in GameOver with starting bankroll >= 10 | RoundOver, bankroll 0 | false | false | PASS |
| T330 | canDealerStep() == dealerStep() result | GameOver, starting bankroll 100 | false | false | PASS |
| T331 | canNextRound() == nextRound() result | GameOver, starting bankroll 100 | false | false | PASS |
| T332 | canPlayAgain() == playAgain() result | GameOver, starting bankroll 100 | true | true | PASS |
| T333 | canDealerStep() true only in DealerTurn | GameOver, starting bankroll 100 | false | false | PASS |
| T334 | canNextRound() true only in RoundOver | GameOver, starting bankroll 100 | false | false | PASS |
| T335 | canPlayAgain() true only in GameOver with starting bankroll >= 10 | GameOver, starting bankroll 100 | true | true | PASS |
| T336 | canDealerStep() == dealerStep() result | GameOver, starting bankroll 5 | false | false | PASS |
| T337 | canNextRound() == nextRound() result | GameOver, starting bankroll 5 | false | false | PASS |
| T338 | canPlayAgain() == playAgain() result | GameOver, starting bankroll 5 | false | false | PASS |
| T339 | canDealerStep() true only in DealerTurn | GameOver, starting bankroll 5 | false | false | PASS |
| T340 | canNextRound() true only in RoundOver | GameOver, starting bankroll 5 | false | false | PASS |
| T341 | canPlayAgain() true only in GameOver with starting bankroll >= 10 | GameOver, starting bankroll 5 | false | false | PASS |
| T342 | canDealerStep() == dealerStep() result | GameOver, starting bankroll 9 | false | false | PASS |
| T343 | canNextRound() == nextRound() result | GameOver, starting bankroll 9 | false | false | PASS |
| T344 | canPlayAgain() == playAgain() result | GameOver, starting bankroll 9 | false | false | PASS |
| T345 | canDealerStep() true only in DealerTurn | GameOver, starting bankroll 9 | false | false | PASS |
| T346 | canNextRound() true only in RoundOver | GameOver, starting bankroll 9 | false | false | PASS |
| T347 | canPlayAgain() true only in GameOver with starting bankroll >= 10 | GameOver, starting bankroll 9 | false | false | PASS |
| T348 | starting bankroll 10 is playable (Betting) | table with starting bankroll 10 | Betting | Betting | PASS |
| T349 | canPlayAgain false in Betting with starting 10 | table with starting bankroll 10 | true | true | PASS |
| T350 | upCardText for an Ace | P 10,7 / D A,9 (A up, no blackjack) | showing A | showing A | PASS |
| T351 | console showHand uses it: '(showing A)' and '[?]' | P 10,7 / D A,9 (A up, no blackjack) | true | true | PASS |
| T352 | upCardText for a 10 (10-value) | P 9,7 / D 10,8 | showing 10 | showing 10 | PASS |
| T353 | upCardText for a J (10-value) | P 9,7 / D J,8 | showing 10 | showing 10 | PASS |
| T354 | upCardText for a Q (10-value) | P 9,7 / D Q,8 | showing 10 | showing 10 | PASS |
| T355 | upCardText for a K (10-value) | P 9,7 / D K,8 | showing 10 | showing 10 | PASS |
| T356 | upCardText for a 7 | P 9,7 / D 7,8 | showing 7 | showing 7 | PASS |
| T357 | upCardText with no cards is empty (no crash) | fresh table, dealer has no cards |  |  | PASS |
| T358 | shoeForTesting returns the same shoe every call | fresh table seed 41 | true | true | PASS |
| T359 | shoeForTesting draw pile == cardsInShoe() | fresh table seed 41 | 312 | 312 | PASS |
| T360 | stackTop through the seam succeeds | fresh table seed 41 | true | true | PASS |
| T361 | 312 still accounted after stacking | fresh table seed 41 | 312 | 312 | PASS |
| T362 | stacked cards are dealt: player 8,8 | fresh table seed 41 | true | true | PASS |
| T363 | stacked cards are dealt: dealer up 3 | fresh table seed 41 | showing 3 | showing 3 | PASS |
| T364 | stacked pair can be split | fresh table seed 41 | true | true | PASS |
| T365 | draw+discard via seam keeps 312 accounted | fresh table seed 41 | 312 | 312 | PASS |

## GUI runs (Phase 2, iteration 2)

Run from Git Bash with `PATH=/c/msys64/ucrt64/bin:$PATH`. Each run is wrapped in `timeout 300`; exit 124 would mean
the run was cut off. The autoplay window was visible on screen during each run.

| ID | Command | Expected | Exit | Wall time | Output line | Result |
|---|---|---|---|---|---|---|
| G21 | `blackjack_gui --autoplay 50` | exit 0, PASS | 0 | 49 s | `AUTOPLAY PASS: 50 rounds, 1488 frames checked, 135 illegal actions probed and refused, final bankroll 850, cards 312/312.` | PASS |
| G22 | `blackjack_gui --autoplay 300 --seed 7` | exit 0, PASS | 0 | 281 s | `AUTOPLAY PASS: 300 rounds, 8731 frames checked, 712 illegal actions probed and refused, final bankroll 540, cards 312/312.` | PASS |
| G23 | `blackjack_gui --autoplay 300 --seed 2026` | exit 0, PASS | 0 | 257 s | `AUTOPLAY PASS: 300 rounds, 12356 frames checked, 744 illegal actions probed and refused, final bankroll 1995, cards 312/312.` | PASS |
| G24 | `blackjack_gui --autoplay` | usage, exit 2 | 2 | - | `Usage: blackjack_gui [--autoplay N] [--seed S \| S]` | PASS |
| G25 | `blackjack_gui --autoplay 0` | usage, exit 2 | 2 | - | usage line | PASS |
| G26 | `blackjack_gui --bogus` | usage, exit 2 | 2 | - | usage line | PASS |
| G27 | `blackjack_gui --seed xyz` | usage, exit 2 | 2 | - | usage line | PASS |

These runs include the Developer's new per-frame autoplay check, which fails a run that begins Betting with 78 or fewer cards ("missed reshuffle").

Notes on the GUI runs (not failures):
1. The PASS line does not report how many game overs and Play Agains happened, so this log
   cannot show how often those paths ran in G22/G23. The model-level fuzz above counts them:
   352 Play Agains, 8 of them from an over-dealt shoe. *Suggestion:* add the game-over and
   Play Again counts to the AUTOPLAY PASS line.
2. The 300-round runs took 257-281 s, close to the 300 s timeout. Future runs should use a
   larger timeout (for example `timeout 600`) or fewer rounds, so that a slow machine is not
   reported as a hang.

## Failures for the Developer (Phase 2, iteration 2)

None. All 677 checks passed. The critical Play Again fix is verified by both the unit tests and execution.

## How to re-run (Phase 2, iteration 2)

```
export PATH=/c/msys64/ucrt64/bin:$PATH
g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_table_tests tests/test_table.cpp src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp
./tests/run_table_tests > tests/table_output.txt      # 365 checks
./tests/run_tests > tests/unit_output.txt             # 265 checks
BLACKJACK_EXE=./tests/blackjack_console.exe bash tests/blackbox.sh
timeout 600 ./blackjack_gui --autoplay 300 --seed 7; echo $?
```
