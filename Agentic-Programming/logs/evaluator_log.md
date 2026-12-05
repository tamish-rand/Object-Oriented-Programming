# Evaluator Log - Blackjack (iteration 1)

Method: careful code reading of every file in `src/` against `DevelopmentDoc.md` and
`logs/developer_log.md`. Every claim below was traced through the code paths. I tried to
compile/run once to confirm a suspicion, but Windows Application Control blocked the
executable ("Permission denied"), so this review is based on reading the code only, as the
spec asks.

## 1. Summary verdict

**READY. No critical issues; 6 minor issues, all optional.**

| Category | Count |
|---|---|
| Checklist items | 47 |
| MET | 45 |
| PARTIAL | 2 (dealer peek "silently" wording; class-diagram signature deviations, both justified) |
| NOT MET | 0 |
| Critical issues | 0 |
| Minor issues | 6 |
| Developer assumptions reviewed | 10 (agree 9, agree with a reservation 1) |

The rules, scoring, payouts, bankroll safety, 312-card conservation, hole-card hiding,
dealer draw rule and EOF handling all hold on every path I traced, including split and
double-after-split.

---

## 2. Requirement-by-requirement checklist

### Card Requirement
| # | Requirement | Status | Evidence | Reasoning |
|---|---|---|---|---|
| C1 | 6 x 52 = 312 cards, shuffled at start | MET | Shoe.h:16-17, Shoe.cpp:15-27 | The constructor builds 6 decks x 4 suits x 13 ranks and then calls `shuffleDrawPile()`. |
| C2 | Reshuffle only between rounds, once 75% dealt | MET | Shoe.cpp:42-44, Game.cpp:97-100 | The only call to `reshuffle()` is at the start of `playRound`, before the bet. At that point every card is in the draw or discard pile. The threshold is `312 - drawPile >= 234`. |
| C3 | Cards never created or lost (always 312) | MET | Shoe.cpp:29-50, Hand.cpp:68-81, Player.cpp:47-70, Participant.cpp:13-16, Game.cpp:22-24 | Cards only move: draw goes to a hand, release goes to the discard pile, and reshuffle moves discard back to draw. Split moves the second card into the new hand. `returnCards` releases every hand, including both split hands, before it resets. `totalCardsAccounted()` exposes the invariant. |
| C4 | Shoe never runs out mid-round | MET | Shoe.h:18, Game.cpp:97 | Each round starts with at least 79 cards in the draw pile. A worst-case round (two split hands plus the dealer) uses about 35 cards at most. `draw()` throws only as a defensive check, and `main` catches it (main.cpp:23). |

### Hand Requirement
| # | Requirement | Status | Evidence | Reasoning |
|---|---|---|---|---|
| H1 | Number cards = pip, J/Q/K = 10 | MET | Card.cpp:8-12, Card.h:7 | `Rank::Two..Ten` are numbered 2..10, and J/Q/K return 10. |
| H2 | Ace 11 unless it busts, then 1 | MET | Hand.cpp:12-30 | The hard sum counts aces as 1, then adds 10 if there is an ace and the result stays at or below 21. This is correct for multiple aces (A+A = 12, A+A+9 = 21, A+K+5 = 16). |
| H3 | Soft hands shown as "soft 17" | MET | Hand.cpp:32-35, 92-98 | `isSoft()` is true exactly when the +10 was applied, and `totalString()` then prints "soft N". |
| H4 | Over 21 is bust | MET | Hand.cpp:37 | |
| H5 | A + 10-value as first two cards is blackjack | MET | Hand.cpp:39-41 | A two-card 21 can only be A + 10-value. Split hands are excluded (rule 4). |

### Betting Requirement
| # | Requirement | Status | Evidence | Reasoning |
|---|---|---|---|---|
| B1 | Start with 1,000 chips | MET | Player.h:12-14, Game.cpp:16 | |
| B2 | Min bet 10, max bet 500 | MET | Game.h:22-23, Game.cpp:103-104, InputHandler.cpp:65 | The range offered is `[10, min(500, bankroll)]`. |
| B3 | Cannot bet or double more than they have | MET | Game.cpp:103, Player.cpp:10, 23, 44 | The bet is capped by the bankroll. Double and split need `bankroll >= hand bet`, where the bankroll already excludes chips on the table. |
| B4 | Bankroll never negative | MET | Player.cpp:9-15, 26-35, 47-53, 72-74 | Every deduction is guarded by a check that the bankroll covers it. `collect` only adds amounts of 0 or more. See the trace in section 4. |
| B5 | BJ 3:2, win 1:1, push returns bet, loss takes bet | MET | Game.cpp:41-51, 223-239 | The payout is the total returned (stake + winnings). The net shown to the player is the payout minus the bet. A doubled hand carries its doubled bet, so the same formula applies. |
| B6 | Game over when fewer than 10 chips, or on quit | MET | Game.cpp:75-90 | Checked before and after each round. Q or EOF at the play-again prompt also ends the game. |

### Dealer Functionalities
| # | Requirement | Status | Evidence | Reasoning |
|---|---|---|---|---|
| D1 | Deal order: player, dealer up, player, dealer hole | MET | Game.cpp:109-112 | |
| D2 | Hole card hidden until the player's turn is over | MET | Dealer.h:32, Dealer.cpp:29-41, 43-46, Game.cpp:122, 130, 210 | `holeHidden_` starts true and is reset in `returnCards`. It is revealed in only three places: peek finds blackjack, player natural (no player turn exists), and `dealerTurn` (after `playerTurn` returns). Every `showTable()` during the player turn, including after a split, prints `[up] [?]` and "showing X" with no total. |
| D3 | Draws until 17 or more, then stands | MET | Dealer.cpp:18-27 | `while (total < 17) hit`. Because `total()` counts a soft ace as 11, the dealer stands on soft 17. |
| D4 | Does not draw if the player has busted | MET | Game.cpp:212-216, Player.cpp:99-104 | With split hands the dealer skips drawing only when every hand busted, which is the correct reading for two hands. |

### Player Functionalities
| # | Requirement | Status | Evidence | Reasoning |
|---|---|---|---|---|
| P1 | Hit: take one card | MET | Participant.cpp:5-7, Game.cpp:179-181 | |
| P2 | Stand: end the turn | MET | Participant.cpp:9-11, Game.cpp:182-184 | |
| P3 | Double: first two cards only, doubles the bet, exactly one card, then stands | MET | Player.cpp:17-35, Game.cpp:167, 185-188 | Requires `size() == 2`, an unfinished hand, no split aces and enough chips. Then it deducts, doubles the bet, draws one card and finishes the hand. |
| P4 | Split: same rank, once per round, each hand gets the original bet, split aces get one card each | MET | Hand.cpp:43-45, Player.cpp:37-70, 92-95 | Requires identical rank, `splitUsed_` false, one hand and enough chips. The new hand gets `Hand(bet)`. Split aces are finished right after receiving one card each. `splitUsed_` is reset each round. |

### Rule Clarifications
| # | Rule | Status | Evidence | Reasoning |
|---|---|---|---|---|
| R1 | Dealer peek on A/10 up card. On blackjack, reveal and end the round (player BJ pushes, otherwise only the original bet is lost). If not, nothing is revealed. | PARTIAL | Dealer.cpp:11-16, Game.cpp:116-127, 28-39 | The logic is correct. On dealer blackjack the round ends before any double or split, and `evaluate` returns Push for player BJ and Lose otherwise. The hole card stays hidden when there is no blackjack. However, the game prints "Dealer checks the hole card... no blackjack." (Game.cpp:126), which is not "silent" in the literal sense (see minor issue 3). The message reveals only what a real dealer's peek reveals. |
| R2 | Dealer stands on all 17s, including soft 17 | MET | Dealer.cpp:21 | |
| R3 | Same rank means identical rank; enough chips to cover the second bet | MET | Hand.cpp:44, Player.cpp:44 | Compares `Rank`, not value, so K+Q cannot split. |
| R4 | A+10 after a split is 21 (pays 1:1); double after split allowed except on split aces; split aces get one card and cannot be hit | MET | Hand.cpp:40, Player.cpp:20-23, 65-68, Game.cpp:153 | `fromSplit_` blocks blackjack. Split-ace hands are finished, so the action loop never prompts for them. `canDoubleDown` excludes `isSplitAces`. |
| R5 | 3:2 in whole chips, rounded down (bet 15 wins 22) | MET | Game.cpp:43 | `bet + bet*3/2` with positive ints. Bet 15 returns 37, net +22. Bet 11 gives net +16. |
| R6 | Player natural paid immediately, no action | MET | Game.cpp:128-132 | No `playerTurn`, no dealer draw. `settle` pays 3:2. |
| R7 | No insurance, no surrender | MET | InputHandler.cpp:10-18 | Neither is implemented or offered. |
| R8 | Reshuffle returns the discard pile, total stays 312 | MET | Shoe.cpp:46-50 | |

### Inputs and Outputs
| # | Requirement | Status | Evidence | Reasoning |
|---|---|---|---|---|
| I1 | Inputs: bet number, H/S/D/P, Y/Q | MET | InputHandler.cpp:44-116 | All three are case-insensitive. |
| I2 | Outputs: both hands with totals, hole shown as ?, result per hand, chips won/lost, bankroll | MET | Dealer.cpp:29-41, Player.cpp:76-90, Game.cpp:223-239 | Results are printed per hand, with a round total for splits, and the bankroll is printed afterwards. |
| I3 | Invalid input re-asks without crashing or changing the game | MET | InputHandler.cpp:44-116 | Uses `getline`, then trim and validate. Non-digits are rejected before `stoll` runs, and the 9-digit cap rules out overflow. Illegal D/P get a specific message. Game state is only touched after a valid letter is returned. |
| I4 | EOF is treated as quit, never loops forever | MET | InputHandler.cpp:48, 82, 106, Game.cpp:105, 171-176, 80-89 | Every read returns `nullopt` on getline failure, and every caller handles that case. EOF mid-turn stands every hand and settles, then `run` exits. |

### Failure Conditions
| # | Failure condition | Status | Evidence | Reasoning |
|---|---|---|---|---|
| F1 | Wrong hand total or wrong payout | MET (not triggered) | Hand.cpp:26-30, Game.cpp:28-51 | Totals and every outcome-to-payout mapping were verified (bust beats dealer bust, BJ vs BJ push, dealer BJ beats a non-BJ 21). |
| F2 | Hole card revealed early, or draw-to-17 broken | MET (not triggered) | See D2, D3 | |
| F3 | Cards duplicated or missing, or shoe runs out | MET (not triggered) | See C3, C4 | |
| F4 | Bankroll negative or illegal move allowed | MET (not triggered) | Player.cpp:17-70, Game.cpp:166-168 | The allowed-move string is rebuilt from `canDoubleDown`/`canSplit` before every prompt, and `Player` re-checks. Hit is not offered on finished hands. |
| F5 | Crash or freeze on any input | MET (not triggered) | InputHandler.cpp, main.cpp:20-27 | No path throws on user input. `main`'s catch is a backstop. |

### Class design / SRP / ISP / inheritance
| # | Item | Status | Evidence | Reasoning |
|---|---|---|---|---|
| S1 | `Card`: rank, suit, value, print | MET | Card.h | Immutable. Ace softening lives in `Hand`, which is correct for SRP. |
| S2 | `Shoe`: owns 312 cards (draw + discard), the only creator of Cards | MET | Shoe.cpp:22 | This is the only constructor call in game code. The constructor is public for tests (see the assumptions review). |
| S3 | `Hand`: cards + bet, total/soft/bust/BJ/can-split | MET | Hand.h | It also holds per-hand flags (fromSplit, doubled, finished). These describe the hand, so they are reasonable here. |
| S4 | `Participant` abstract: hit, stand, showHand, returnCards | MET | Participant.h:15-38 | Abstract because of the pure virtual `showHand`. |
| S5 | `Bettor` interface, implemented only by `Player` | MET | Bettor.h, Player.h:10, Dealer.h:9 | |
| S6 | `Player : Participant, Bettor` | MET | Player.h:10 | |
| S7 | `Dealer : Participant`, automated, hole hidden, draw to 17 | MET | Dealer.h | No input and no betting methods. |
| S8 | `InputHandler`: all console input, re-asks, never crashes | MET | InputHandler.h | It is the only class that reads `istream`. |
| S9 | `Game`: round flow, owns Shoe/Player/Dealer | MET | Game.h:58-62 | |
| S10 | Logic separated from I/O (istream/ostream injected, seedable Shoe) | MET | Game.h:25, Shoe.h:21 | |
| S11 | Matches the class diagram | PARTIAL (justified) | Participant.h:37, InputHandler.h:20-28, Game.h:35 | Three intentional deviations: `vector<Hand>` instead of `Hand` (needed for split), `optional<>` returns instead of `int/char/bool` (needed for EOF), and `playRound` public instead of private (for tests). All three are documented and reasonable. |

---

## 3. Review of the Developer's assumptions

| # | Assumption | Verdict | Why |
|---|---|---|---|
| 1 | EOF mid-turn: remaining hands stand, the round settles, then the program exits | Agree | No chips are created or forfeited arbitrarily, the 312 cards are collected, and the dealer plays by its normal rule. The code matches (Game.cpp:171-176, then `dealerTurn`, `settle`, `collectCards`). |
| 2 | Auto-stand on exactly 21 | Agree | Hitting on 21 can only bust, and the spec does not require the option. The message makes it visible (Game.cpp:160-164). |
| 3 | Both split hands get their second card immediately (hand 1, then hand 2) | Agree | This is fair with a shuffled shoe and makes stacked tests deterministic. Implemented at Player.cpp:62-63. |
| 4 | No re-split | Agree | This follows directly from "split once per round" (Player.cpp:40-41). |
| 5 | "no blackjack" message after a peek | Agree with reservation | It is real casino behaviour and leaks nothing about the hole card's rank. But Rule 1 says "silently" and "nothing is revealed", so the programmer should confirm (minor issue 3). |
| 6 | Hole card shown after a player natural | Agree | The player's turn is over (there is none), so D2 is not violated. |
| 7 | Max bet = min(500, bankroll) | Agree | This is the cleanest way to enforce "cannot bet more than they have", and the prompt shows the real limit. |
| 8 | Double/split allowed with exactly enough chips (bankroll reaches 0) | Agree | 0 is not negative. Afterwards `run` shows GAME OVER if the hand loses. |
| 9 | Card constructor public | Agree | In the game code only `Shoe::Shoe` constructs Cards (grep-verified). Tests need to build Hands. |
| 10 | `vector<Hand>` in Participant | Agree | Needed for split, and it keeps hit/stand in the base class as the design asks. For the Dealer it is a small cost (see thoughts). |

---

## 4. Issues for the Developer

No critical issues found. Traces performed for the focus areas:

- **3:2 rounding**: bet 15 returns 37 (net +22), bet 11 returns 27 (net +16). Integer division on positive ints floors. OK.
- **Double**: bet 100, bankroll 900. Double: bankroll 800, bet 200. Win returns 400, bankroll 1200 (net +200). Loss: bankroll 800. OK.
- **Push**: returns the bet, net 0. Both blackjacks via peek push. OK.
- **Bankroll at 0, split then double both**: bankroll 300, bet 100 (200 left). Split (`200 >= 100`) leaves 100. Double hand 1 (`100 >= 100`) leaves 0. Hand 2's `canDoubleDown` is `0 >= 100`, false, so D is not offered. Minimum bankroll is 0. OK.
- **312 conservation across a split**: `removeSecondCard` pops the card from hand 1 and adds it to the new hand. Two draws follow. `returnCards` releases both hands. Reshuffle moves every discard. OK.
- **Hole card during split play**: every `showTable` before `dealerTurn` sees `holeHidden_ == true` with 2 cards, and prints `[up] [?] (showing X)`. OK.
- **Dealer when all hands bust**: a split where both hands bust gives `allHandsBust()` true, so no draw. If only one busts, the dealer plays. OK.
- **Legality of D/P**: the letters offered and the checks in `Player` share the same `canDoubleDown`/`canSplit` functions. The fresh `allowed` string blocks a split after a split, a double after a hit, and a double on split aces. OK.
- **EOF**: every `readX` returns `nullopt`, and every caller exits or stands. There is no `while(true)` without a getline-failure exit. OK.
- **Dangling reference after a split** (Game.cpp:154 `const Hand& h`): `h` is not used after `player_.split()` reallocates `hands_`. The code re-fetches with `player_.hand(i)`. OK.

Minor issues (none breaks a rule reachable through `run()`):

1. **minor - Game.cpp:106 (with Game.h:35, Game.cpp:103-104):** the return value of `player_.placeBet(*bet)` is ignored, and `playRound()` is public with no bankroll precondition.
   *Scenario:* a test (or a future caller) calls `playRound()` directly when the bankroll is below 10. `readBet(10, bankroll)` then asks for an impossible range such as "10-5" and rejects every line until EOF. If `placeBet` ever returned false, the round would deal with a hand whose bet is 0.
   *Fix:* in `playRound`, return early when `bankroll < kMinBet`, and assert or handle a false `placeBet`. Not reachable from `run()`, which checks first.

2. **minor (design / defence in depth) - Participant.cpp:5-7:** `hit()` does not refuse a finished hand. So "split aces cannot be hit" and "after a double the hand stands" are enforced only by Game's loop (Game.cpp:153), not by the model. This is unlike double/split, which `Player` re-checks.
   *Scenario:* `player.hit(shoe, 0)` called directly on a split-ace hand or a doubled hand adds a card. Unreachable through the UI.
   *Fix:* have `Participant::hit` (or a Player override) do nothing, or return false, when `hands_[i].isFinished()`.

3. **minor (spec interpretation) - Game.cpp:126:** "Dealer checks the hole card... no blackjack." is printed, but Rule 1 says the check is silent and "nothing is revealed".
   *Scenario:* any round with an A or 10-value up card and no dealer blackjack.
   *Fix:* the programmer should decide. Either remove the line, or update Rule 1 to allow the casino-style announcement. The hole card itself is not leaked.

4. **minor (display) - Player.cpp:79-80 vs 87-88:** a doubled hand is labelled "(doubled)" only when the player has split. A single doubled hand shows only the larger bet.
   *Scenario:* bet 100 then D, no split. The table shows "bet 200" with no "(doubled)" tag, which is inconsistent with the split display.

5. **minor (style / comment accuracy) - Player.cpp:55-59:** the comment says the card "moves, never copied into existence", but `hands_.push_back(second)` copies the whole local `Hand`. For a moment the card exists in both the local `second` and the vector, until the function returns. This is not observable and the 312 count is unaffected.
   *Fix:* `hands_.push_back(std::move(second));`.

6. **minor (input message) - InputHandler.cpp:62-67, 37:** a valid bet written with leading zeros longer than 9 characters (e.g. `0000000050`) is reported as "Bet must be between 10 and 500", which is misleading.
   *Scenario:* type `0000000050` at the bet prompt. It is rejected with the range message, then the game re-asks (no crash). Could strip leading zeros before the length check.

---

## 5. Evaluator's thoughts

**Overall quality:** high. The code is small, consistent and clearly commented, and the
developer log matches the code. Every claim in its rule table pointed to the right
lines when I checked. The priorities in the doc (rules, then robustness, then display) are
reflected: the rule functions (`evaluate`, `payout`) are pure static functions, which makes
them easy to test. The "money on the table" chip model, with a guarded deduction at
`placeBet`, `doubleDown` and `split`, makes the "bankroll never negative" rule hold by
construction rather than by a later check. Returning `std::optional` from every input
method is a good way to make "EOF = quit" impossible to forget.

**SRP:** each class keeps to its row in the design table. `Card` does not know about ace
softening. `Hand` owns every computation about cards. `Player` owns chip legality but not
input or outcomes. `Dealer` owns only its draw rule and hole-card visibility. `Game` owns
flow and settlement. `InputHandler` is the only reader. The one blurred line is display:
`showHand` lives in Participant subclasses and writes formatted console text, while the
results text lives in `Game`. That is what the design table asks for, so it is acceptable.

**ISP:** done correctly. `Dealer` never sees `Bettor`, so asking the dealer to bet or split
fails at compile time. A small leak in the other direction: because `Participant` holds a
`vector<Hand>`, the Dealer inherits a `handIndex` parameter on `hit`/`stand`/`hand` that it
never uses. That is a reasonable price for keeping hit/stand in the base class.

**Relation to the Developer's purpose:** the stated intent was a rules-correct, testable,
crash-proof single-player blackjack with a clean console. The code delivers that. The
seedable `Shoe`, `stackTop` hook, `totalCardsAccounted()` and the injected streams give
the Tester everything needed. The issues above are polish, plus one spec-interpretation
question (issue 3) for the programmer in the loop. None blocks moving on to the Tester.
