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

---
---

# Iteration 2 - verification of the Developer's fixes

Method: I read the changed code (commit a2b1733, `logs/developer_log.md` "Iteration 2")
and traced the callers of every changed function. I did not run anything.

## Updated summary verdict

**READY. 6/6 issues RESOLVED, 0 regressions in `src/`, 0 new critical issues, 1 new minor note.**

| Category | Iteration 1 | Iteration 2 |
|---|---|---|
| Checklist MET | 45 | 46 |
| Checklist PARTIAL | 2 | 1 (S11 class-diagram deviations, unchanged and still justified) |
| Checklist NOT MET | 0 | 0 |
| Critical issues | 0 | 0 |
| Minor issues open | 6 | 0 (+1 new minor note, N1) |

## Fix-by-fix verification

| # | Issue | Status | Evidence | Reasoning |
|---|---|---|---|---|
| 1 | `placeBet` result ignored; `playRound()` has no bankroll guard | RESOLVED | Game.cpp:99-102, 113-119 | When the bankroll is below 10, `playRound` returns false before any reshuffle, prompt or deal. A failed `placeBet` now returns false before dealing, so a hand with a bet of 0 can no longer be dealt. |
| 2 | `hit()` does not refuse a finished hand | RESOLVED | Participant.h:20-23, Participant.cpp:5-13 | `hit` returns false for an invalid index, a finished hand or a bust hand. The check happens before `shoe.draw()`, so a refused hit moves no card. Split aces, doubled hands and stood hands are now protected in the model itself. |
| 3 | "no blackjack" message conflicts with Rule 1 "silent" | RESOLVED | Game.cpp:130-148 | The no-blackjack branch prints nothing about the peek. `peekForBlackjack()` already requires an A or 10-value up card (Dealer.cpp:11-16), so removing `dealerCanPeek` does not change the logic. On dealer blackjack the hole card is still revealed (Game.cpp:135-137). |
| 4 | Single doubled hand not labelled "(doubled)" | RESOLVED | Player.cpp:80-82 | Same label as the split-hand display at Player.cpp:89-90. |
| 5 | `push_back(second)` copies the Hand | RESOLVED | Player.cpp:4, 60 | Now `hands_.push_back(std::move(second))`, so the code matches its comment. |
| 6 | Leading-zero bets rejected with a misleading message | RESOLVED | InputHandler.cpp:35-47, 67-75 | Leading zeros are stripped after the all-digits check (`000` stays `0`), and the 9-digit limit now counts only significant digits. `0000000050` parses as 50. Any string reaching `stoll` has at most 9 digits, so overflow is still impossible. Input of more than 9 significant digits gets the range message, which is accurate. |

## Checklist items re-marked

| # | Item | Iteration 1 | Iteration 2 | Reasoning |
|---|---|---|---|---|
| R1 | Dealer peek, silent; nothing revealed if no blackjack | PARTIAL | **MET** | The peek is silent when there is no blackjack (Game.cpp:130-132). The reveal and the round-end on blackjack are unchanged. |
| S11 | Matches the class diagram | PARTIAL (justified) | PARTIAL (justified), unchanged | The three intentional deviations (`vector<Hand>`, `optional<>` input returns, public `playRound`) are still there. Iteration 2 adds a fourth: `hit` returns `bool` where the diagram has `+hit(Shoe&)`. All four are documented and none harms the design. Only the programmer can turn this MET, by updating the diagram. |

## Regression checks requested by the coordinator

1. **Does `Dealer::playTurn` still draw to 17 and terminate?** Yes (Dealer.cpp:18-27).
   - The loop condition `total() < 17` is unchanged, so the dealer still stands on all 17s, including soft 17.
   - Inside the loop, `hit` cannot be refused. The total is below 17, so the hand is not bust. The dealer's hand is never finished at that point, because the only `stand()` is after the loop and `returnCards` resets the hand to a fresh `Hand{}` each round (Participant.cpp:19-22).
   - Each iteration draws one card, and the total cannot go down, so the loop ends. The new `if (!hit(shoe)) break;` is a backstop that also rules out an endless loop.
   - `drawn` is incremented only after a successful hit, so the "Dealer draws N cards" message stays accurate.
2. **Other `hit` callers.** I checked every caller.
   - The four deal calls (Game.cpp:122-125) act on fresh, unfinished, empty hands, so they always succeed. They ignore the return value, which is safe.
   - The player 'H' call (Game.cpp:191) is reached only inside `while (!isFinished())`, after the bust and 21 checks, so it always succeeds.
   - No caller needed to change behaviour.
3. **Is 312-card conservation intact?** Yes.
   - The refusal in `hit` happens before `shoe.draw()`, so a refused hit moves no card.
   - The split change replaces a copy with a move, so the card count is the same and the temporary duplicate is gone.
   - `doubleDown` (Player.cpp:27-35) still draws directly into the hand. It is guarded by `canDoubleDown`, which requires an unfinished 2-card hand, so it cannot draw into a finished hand.
   - No other path that moves cards changed (Shoe, Hand, `returnCards`).
4. **Does the `playRound()` early return leave state inconsistent?** No.
   - *Bankroll guard (Game.cpp:99-102):* it runs before the reshuffle check, the bet and the deal. No chips move, no cards leave the shoe, and the hands are still the empty ones `collectCards` left. Skipping the reshuffle is correct, because the next round that can be played will run the check.
   - *`placeBet` failure (Game.cpp:114-119):* `placeBet` changes nothing when it fails (Player.cpp:11-12), and the return comes before the first `hit`. So the bankroll is unchanged, the hands are empty and all 312 cards are in the shoe.
   - *Both cases:* returning false ends the caller's loop. In `run()` neither path can be reached, because `run` checks the bankroll first and `readBet` caps the bet at the bankroll.

## New issues (verified)

- **N1 - minor (test suite, not `src/`) - tests/test_blackjack.cpp:559 (U167):** the test still asserts that the output contains "no blackjack". Fix 3 correctly removed that text to satisfy Rule 1, so this test now fails (the Developer reports 228/229).
  - This is not a code defect. The test encodes the old, non-compliant behaviour.
  - *For the Tester:* assert that the player is prompted ("Your move") and that the output before that prompt contains neither "no blackjack" nor the hole card.
  - *Also for the Tester:* tests for the new behaviour of fixes 2 and 6, such as `hit` on a finished, split-ace or doubled hand returning false with the shoe count unchanged, and `parseWholeNumber("0000000050") == 50`.

No other new issues. In particular I found no new crash, freeze, payout, bankroll or hole-card problem in the iteration 2 changes.

## Thoughts (iteration 2)

The fixes are small, targeted and match the developer log line for line. Fix 2 improves
the SRP/defence-in-depth story: the "no further cards" rules for split aces and doubles
are now enforced by the model, consistent with how `Player` already guards double and
split. The guard comes before any shoe access, so it cannot break card conservation.
Fix 3 brings the code into line with the spec, which is the source of truth. The only
follow-up is on the Tester's side (N1). The code is ready.

---
---

# Phase 2: GUI - evaluation of the raylib version

Method: I read `DevelopmentDoc.md` ("Graphical Version (Phase 2)" plus all earlier rules),
the "Phase 2: GUI" section of `logs/developer_log.md`, all new code (`src/Rules.*`,
`src/BlackjackTable.*`, `gui/*`) and the changed code (`src/Dealer.*`, `src/Game.*`, through
`git diff 7c3033a~1 7c3033a`). I traced every action against every state. I compiled twice,
only to confirm suspicions, using throwaway files in the scratchpad and nothing in the repo:
(a) a small raylib program that measured label widths with `MeasureText` (for issue 2);
(b) a small driver for `BlackjackTable` (for issue 1). I did not edit `src/`, `gui/` or `tests/`.

## 1. Summary verdict

**NEARLY READY. 1 critical issue (a rule deviation with low impact, no crash), 5 minor issues.**
The state machine is sound. Every action re-checks its own legality. The GUI has no rule
logic. I found no input sequence that fires an action in the wrong state, and no path where
the hole card is drawn face up early.

| Category | Count |
|---|---|
| Checklist items | 40 (24 Phase 2 + 16 re-checks of earlier rules) |
| MET | 38 |
| PARTIAL | 1 (R11 reshuffle at 75%, see issue 1) |
| NOT MET | 1 (V2, `BlackjackTable` unit tests: a Tester deliverable that does not exist yet, not a Developer defect) |
| Critical issues | 1 |
| Minor issues | 5 |

## 2. Checklist

### Library and build
| # | Requirement | Status | Evidence | Reasoning |
|---|---|---|---|---|
| G1 | raylib 5.5, no other dependencies, no image/sound assets | MET | CardRenderer.cpp:53-83, 109-124; no `Load*` call in gui/ | Suits are drawn with primitives and the built-in font is used, so there are no files to load. Only the standard library, `raylib.h` and `rlgl.h` are included. |
| G2 | Build command: gui/*.cpp + src/*.cpp minus main and console-only files | MET | developer_log.md:345-348 | The GUI needs only Card, Shoe, Hand, Participant, Bettor, Player, Dealer, Rules and BlackjackTable. Game.cpp and InputHandler.cpp are not needed, because Rules was moved out of Game. |
| G3 | GUI source in gui/, UI-independent model in src/ | MET | file layout | BlackjackTable and Rules include no raylib and no iostream. The only "raylib" match in src/ is a comment at BlackjackTable.h:19. |

### GUI class design (SRP / ISP)
| # | Requirement | Status | Evidence | Reasoning |
|---|---|---|---|---|
| G4 | No duplicated rule logic; reuses Card/Shoe/Hand/Participant/Bettor/Player/Dealer and evaluate/payout | MET | BlackjackTable.cpp:47, 96, 113, 118, 124, 129, 156, 166-167; Game.cpp:30-36 | See section 3. There are two display-only duplications (minor issue 4). |
| G5 | `BlackjackTable`: state machine Betting->PlayerTurn->DealerTurn->RoundOver->(Betting/GameOver); actions return legality; read-only queries; no raylib/I/O | MET | BlackjackTable.h:25, 38-86 | Every action starts with `if (!canX()) return false` or a state check, and changes nothing when it refuses. Queries include `totalCardsAccounted()` (=312). Small gap: dealerStep/nextRound/playAgain have no `can...()` query (minor issue 3). |
| G6 | `CardRenderer` draws one card face up/down, knows no rules | MET | CardRenderer.h:12-26 | Takes only a `Card` and a position. |
| G7 | `Button`: rectangle, label, hover/disabled looks, shortcut | MET | Button.cpp:31-39, 41-73 | `pressed()` returns false when the button is hidden or disabled, for both mouse and key. |
| G8 | `TableView` draws from read-only state, never changes it | MET | TableView.h:31 (`const BlackjackTable&`) | The compiler enforces it. Its own mutable members are only the per-frame audit flags `holeFaceUp_` and `holeGuard_`. |
| G9 | `GuiGame` owns the loop, turns input into actions, paces the dealer | MET | GuiGame.cpp:89-118, 289-335 | It also hosts the autoplay driver and the screenshots. That is acceptable, but it dilutes SRP (minor issue 5). |

### Screen and interaction requirements
| # | Requirement | Status | Evidence | Reasoning |
|---|---|---|---|---|
| S1 | ~1280x720, green felt, dealer top, player bottom, controls along the bottom | MET | TableView.h:27-29; TableView.cpp:20-21, 89-91, 97-104 | Dealer y=70, player y=378, control bar from y=612. |
| S2 | White rounded cards with rank and suit; hearts/diamonds red, clubs/spades black | MET | CardRenderer.cpp:49-51, 89-107 | |
| S3 | Hole card face down (patterned) until the player's turn is over, never early | MET | TableView.cpp:131-146; BlackjackTable.cpp:56-69, 142-153 | Two layers. The model reveals only on a peek blackjack, on a natural (both go straight to RoundOver in the same call) or on the first `dealerStep()`. The view draws the card face up only when it is revealed and the state is not Betting/PlayerTurn. While the card is hidden, the pill shows "showing X", never the total. Traced for the peek, split, split-aces and all-bust paths. |
| S4 | Totals with "soft 17", BUST, BLACKJACK; split hands side by side, active one highlighted, each with its own bet | MET | TableView.cpp:36-41, 181-208 | Centres at 30% and 70% of the width, a gold glow on the active hand, a bet pill on each hand. Small overlap in one case (minor issue 2). |
| S5 | Bankroll, current bet and cards left always visible | MET | TableView.cpp:106-122 | The HUD is drawn every frame. In GameOver it is under the 170-alpha overlay but still drawn. |
| S6 | Chips +10/+25/+100/+500, Clear, Deal; bet never above 500 or the bankroll; Deal disabled below 10 | MET | BlackjackTable.cpp:16-38; GuiGame.cpp:65-70 | `canAddChips` caps the bet at min(500, bankroll), and `canDeal` requires at least 10. The re-offered previous bet is also clamped (BlackjackTable.cpp:195-196). |
| S7 | Hit/Stand/Double/Split greyed out and inert when illegal; H/S/D/P and Enter | MET | GuiGame.cpp:73-77, 92-104; Button.cpp:35-39 | Enabled flags come from `can...()` every frame, and the model re-checks. |
| S8 | Hole card flips, then one card per ~0.6 s | MET | GuiGame.cpp:15, 107-118; BlackjackTable.cpp:149-160 | The first step flips the card, each later step draws one, and the last step settles. |
| S9 | Result banner per hand (Win/Lose/Push/Blackjack/Bust) with chips, then Next Round | MET | TableView.cpp:47-58, 210-215; GuiGame.cpp:79-80 | `next_` exists only in RoundOver, which is set only by `settle()`. |
| S10 | Reshuffle notice between rounds | MET | BlackjackTable.cpp:190-193; TableView.cpp:226-228 | Shown whenever a reshuffle happens. The one round where a reshuffle is missing is issue 1. |
| S11 | Game over below 10, Play Again (reset to 1,000), Quit | MET | BlackjackTable.cpp:184-188, 201-211; TableView.cpp:247-255; GuiGame.cpp:81-84, 104 | The bankroll and hands reset correctly. The shoe is not re-checked for reshuffle (issue 1). |
| S12 | F12 screenshot into images/ | MET | GuiGame.cpp:258-287, 303, 330 | Uses the non-throwing `create_directories`, and a failure shows a toast. The path is relative to the working directory (assumption 5). |
| S13 | Closing exits cleanly; clicks, mashing or disabled buttons never crash, freeze or act illegally | MET | GuiGame.cpp:89-105, 301, 335; main.cpp:46-52 | One action per frame (if/else chain). Disabled or hidden buttons cannot fire. `CloseWindow()` always runs. See the interaction trace below. |

### GUI validation
| # | Requirement | Status | Evidence | Reasoning |
|---|---|---|---|---|
| V1 | `--autoplay N`: random legal actions, visible; checks 312, bankroll >= 0 and the hole rule every frame; exit 0, or 1 with a message | MET | GuiGame.cpp:166-245, 333, 337-351; main.cpp:31-34 | It also probes illegal actions (30% of ticks), and checks what was actually drawn (`holeDrawnFaceUp`), not only the model's flag. Note: autoplay cannot catch issue 1, because it has no reshuffle check. |
| V2 | `BlackjackTable` unit tested directly | NOT MET (Tester) | tests/test_blackjack.cpp has no reference to `BlackjackTable` | The class is testable (no window needed). The tests are the Tester's job, so this is not a Developer defect. |

### Re-check of earlier critical rules as implemented by BlackjackTable
| # | Rule | Status | Evidence | Reasoning |
|---|---|---|---|---|
| R1 | Payouts (win 1:1, push returns the bet, loss takes it) | MET | Rules.cpp:16-26; BlackjackTable.cpp:162-172 | Shared with the console. `net = returned - bet`. |
| R2 | 3:2 rounded down | MET | Rules.cpp:18 | `bet + bet*3/2` in integer arithmetic. |
| R3 | Double: first two cards, one card then stand, affordable, not on split aces | MET | Player.cpp:18-36; BlackjackTable.cpp:112-121 | |
| R4 | Split: identical rank, once, affordable, each hand gets the bet | MET | Player.cpp:38-71; Hand.cpp:43-45 | |
| R5 | Split aces: one card each, no further action; A+10 after a split is 21, not blackjack | MET | Player.cpp:66-69; Hand.cpp:39-41; BlackjackTable.cpp:130, 134-145 | Both hands are finished, so `advanceTurn` goes straight to DealerTurn. |
| R6 | Dealer peek: silent; on blackjack, reveal and end the round (player BJ pushes, otherwise only the original bet is lost) | MET | BlackjackTable.cpp:56-60; Dealer.cpp:11-16 | No double or split can happen before settlement, so only the original bet is at stake. |
| R7 | Dealer stands on all 17s including soft 17 | MET | Dealer.cpp:18-21 | `total() < 17` is written once, and `total()` already counts the soft ace as 11. |
| R8 | Dealer doesn't draw when every hand busted | MET | BlackjackTable.cpp:156 | The flip still happens (assumption 3). |
| R9 | Hole card hidden until the player's turn is over | MET | see S3 | |
| R10 | 312 conservation | MET | BlackjackTable.cpp:73-79, 176-179, 237-239 | Cards only move (draw/hit/split/returnCards). `playAgain`'s second `returnCards` runs on empty hands. |
| R11 | Reshuffle only between rounds, at 75% | PARTIAL | BlackjackTable.cpp:184-193, 201-211 | It only happens between rounds, which is correct. But the GameOver -> Play Again path skips the 75% check (issue 1, confirmed). |
| R12 | Game over below 10 | MET | BlackjackTable.cpp:7, 184-188 | |
| R13 | Bankroll never negative | MET | Player.cpp:11, 24, 45; BlackjackTable.cpp:16 | Every debit is guarded by `<= bankroll`. |
| R14 | Deal order: player, dealer up, player, dealer hole | MET | BlackjackTable.cpp:73-79 | |
| R15 | Natural paid immediately, no player action | MET | BlackjackTable.cpp:61-64 | |
| R16 | Hand at 21 / bust ends the hand (console policy) | MET | BlackjackTable.cpp:134-145 | |

### Interaction trace (what I specifically checked)
- **Double-click Deal / Enter twice:** after the first deal the state is PlayerTurn (or RoundOver after a peek/natural). `deal_` is hidden then (GuiGame.cpp:64), and `deal()` re-checks Betting (BlackjackTable.cpp:37). The second press does nothing. On a natural, a second Enter goes to Next Round, which is legal in RoundOver.
- **Keys during the dealer's draw:** in DealerTurn, Hit/Stand/Double/Split are visible but disabled, because every `can...()` requires PlayerTurn. Deal, Next and Play Again are hidden. Only `paceDealer` can change state.
- **Next Round before results:** `next_` is visible and enabled only in RoundOver (GuiGame.cpp:79-80), and `nextRound()` refuses any other state (BlackjackTable.cpp:177).
- **Shared Enter key** (Deal / Next Round / Play Again): those three buttons are never visible in the same state. Button flags are computed once before `handleInput`, and `IsKeyPressed` is edge-triggered, so one Enter cannot cascade through RoundOver -> Betting -> deal.
- **Overlapping button rectangles across states** (chips vs Hit, Clear vs Split, Next vs Stand/Double): only the current state's buttons are visible, and a click on a hidden button does nothing. A stray click can only reach a legal action of the new state.
- **Hole card during peek and split:** the peek never reveals unless there is a blackjack, and that case ends the round in the same call. Split and split-aces go through `advanceTurn` to DealerTurn with the card still hidden. The first frame of DealerTurn still draws it face down until the first step.
- **GameOver -> Play Again:** gives a fresh `Player(1000)`, empty hands, pending bet 0 and Betting. Deal stays disabled until chips are added. 312 is preserved. The shoe is not re-checked (issue 1).
- **Long split hands:** see issue 6 (thresholds measured).

## 3. Rule duplication and refactor check

- **gui/ contains no rule logic.** There is no total, bust, 17, payout or legality computation. All legality comes from `BlackjackTable::can...()` (GuiGame.cpp:65-84, 146-163). The only rule-like code in gui/ is:
  - the hole-card guard at TableView.cpp:131-134. This is a deliberate second safety layer that never relaxes the rule, so it is acceptable.
  - display formatting that copies existing model text (minor issue 4).
  - state-based legality for dealerStep/nextRound/playAgain (minor issue 3).
- **BlackjackTable reuses the model.** It uses `Player::placeBet/canDoubleDown/doubleDown/canSplit/split/collect/allHandsBust`, `Participant::hit/stand/returnCards`, `Dealer::peekForBlackjack/revealHole/drawStep/mustHit` and `Rules::evaluate/payout`. Its own logic covers only sequencing (`advanceTurn`, the dealer stepping) and chip accumulation.
- **The console behaviour is identical.**
  - `Rules::evaluate`/`payout` are a byte-for-byte move of the old `Game` bodies (diff checked), and `Game::evaluate`/`payout` forward to them.
  - `Game::kMinBet`/`kMaxBet` are aliases with the same values.
  - `Outcome` moved headers, and Game.h includes Rules.h, so every user still sees it.
  - `Dealer::playTurn` changed from `while (total < 17) { if (!hit) break; ++drawn; }` to `while (drawStep(shoe)) ++drawn;`. `drawStep` adds two guards. The hole check is moot because `playTurn` reveals first. The `!isFinished()` check is also moot, because the dealer's hand is fresh each round and its only `stand()` comes after the loop. So the cards drawn and the returned count are the same.
  - No other line of Game.cpp changed.

## 4. Developer assumptions

The task brief mentions 8 assumptions, but the log lists 7 (developer_log.md:515-533). I reviewed those 7.

1. **Strict chip limits (disable, not clamp): agree.** This makes "never above 500 or bankroll" literally true and testable. A side effect is that some amounts can't be reached with chips (e.g. bankroll 30 allows only 10, 20 or 25). That is acceptable.
2. **Previous bet re-offered: agree.** It is clamped to min(last, 500, bankroll) and dropped below 10, so it can never be illegal. It may be an amount that chips can't build (e.g. 337), which is still a legal bet.
3. **Hole flip when every hand busts: agree.** The spec says "does not draw", not "does not reveal". Showing the card is fair, and it is shown only after the player's turn.
4. **Esc closes the window: agree.** This is raylib's default and it exits cleanly. Optionally, `SetExitKey(KEY_NULL)` would prevent closing by accident.
5. **raylib's own F12 `screenshot000.png`: agree.** It is harmless, and .gitignore covers `screenshot*.png`. The cwd-relative `images/` path is a fair limit, since it is documented.
6. **Autoplay closed early exits 0 with STOPPED: agree.** The spec reserves exit 1 for invariant failures.
7. **Play Again keeps the shoe: partly agree.** Card conservation holds. But keeping a shoe that is past 75% without running the reshuffle check breaks "reshuffle once 75% has been dealt" for the next round (issue 1).

## 5. Issues (verified)

1. **CRITICAL (rule deviation, low impact, no crash): Play Again skips the 75% reshuffle check.** BlackjackTable.cpp:184-188 and 201-211.
   - `nextRound()` goes to GameOver *before* the `needsReshuffle()` check. `playAgain()` then goes to Betting without checking either.
   - *Scenario:* the shoe has had 234 or more cards dealt when the bankroll drops below 10. Press Play Again, and the next round is dealt from the over-penetrated shoe, with no reshuffle and no notice.
   - *Confirmed:* a throwaway driver (seed 7, starting bankroll 20, 5000 rounds) found 7 rounds started past 75%, all reached through Play Again.
   - *Impact:* the shoe cannot run out. The previous round began with at most 233 cards dealt, so at least about 50 remain. The next `nextRound()` reshuffles.
   - *Fix:* run the reshuffle check in `playAgain()` (and set `reshuffled_`), or move the check above the GameOver branch in `nextRound()`.
2. **MINOR (display): total pill and bet pill overlap on a doubled, busted hand.** TableView.cpp:201, 204.
   - The pills are placed at fixed offsets of cx-70 and cx+70.
   - Measured with `MeasureText`: the "BUST  2x" pill is 132 px wide, so its right edge is at cx-4. The "bet 1000 (x2)" pill is 158 px wide (left edge cx-9), and "bet 200 (x2)" to "bet 990 (x2)" are 152 px wide (left edge cx-6).
   - *Scenario:* double down with a bet of 50 or more and bust. The pills overlap by 2-5 px, in single and split layouts alike. This is cosmetic, and the text stays readable.
   - *Fix:* place the pills from their measured widths, e.g. with a gap of 8 px.
3. **MINOR (design/documentation): no `can...()` queries for `dealerStep`, `nextRound`, `playAgain`.**
   - Instead, GuiGame.cpp:80-84 and 158-160 work out their legality from `state()`.
   - `legalNow(A_PLAY_AGAIN)` leaves out the `startingBankroll_ >= 10` condition at BlackjackTable.cpp:202. This is harmless with the default 1000, but it is a second copy of a legality rule.
   - The developer log ("Each has a matching can...() query") overstates the code.
   - *Fix:* add `canDealerStep`, `canNextRound` and `canPlayAgain`, and use them.
4. **MINOR (duplication of display text, not rules):**
   - TableView.cpp:36-41 `handLabel` re-implements `Hand::totalString()` (Hand.cpp:92-98) with different wording.
   - TableView.cpp:150-151 re-implements the "showing X" label from Dealer.cpp:44.
   - The output is correct, but there are now two sources for the same text. One option is a shared formatting helper in the model, or reusing `totalString()` and uppercasing it.
5. **MINOR (SRP): GuiGame also carries the whole autoplay driver and the screenshot code.**
   - The autoplay driver is `autoplayTick`, `attempt`, `legalNow`, `checkInvariants` and 5 bookkeeping fields. The screenshot code is `saveScreenshot` and the toast.
   - The spec gives GuiGame "window loop + input + dealer pacing". An `AutoPlayer` class that owns the bookkeeping and calls the same table would keep GuiGame focused.
   - This is a design point only. The behaviour is correct.
6. **MINOR (display, practically unreachable): split hands overlap only with very long hands.** TableView.cpp:182-191.
   - With 96 px cards at a 38 px offset, centred at x=384 and x=896, the two card rows overlap once a split hand has 12 or more cards. The active-hand glow overlaps from 11 cards.
   - A single hand runs off-screen only from 24 cards. The dealer row and its pill stay on screen up to about 19 cards.
   - Such hands need about 8 or more aces and 2s in one split hand. This is listed for completeness. Normal split hands (up to about 8 cards) never overlap.

I found no other issue. In particular I found nothing that can crash or freeze, no input sequence that fires an action in the wrong state, no early hole-card draw, no wrong payout and no path to a negative bankroll.

## 6. Thoughts on quality and OOP design

This is a well-structured Phase 2.
- **Rules moved, not copied.** Moving `evaluate`/`payout` into `Rules`, and splitting the dealer loop into `mustHit()`/`drawStep()`, is exactly the right refactor. Both front ends now run the same rule code. The console diff is minimal and its behaviour is the same.
- **BlackjackTable** is a clean, UI-free state machine. Each action guards itself, an illegal call changes nothing, and the `can...()`/action pairs make the GUI's enabled flags a direct reflection of the model.
- **Defence in depth.** Illegal input is blocked three times: disabled buttons, `pressed()` refusing, and the model re-checking. The hole card is guarded twice: the model and the view's guard, plus an autoplay audit of what was actually drawn. This goes beyond the spec in a useful way.
- **SRP/ISP of the view layer** is good. `TableView` gets a `const&`, and `CardRenderer`/`Button` know nothing about the game.
- **Weak spots:**
  - GuiGame is the one class doing several jobs (issue 5).
  - A few legality and label strings exist in two places (issues 3 and 4).
  - The only rule gap is a boundary case on a path that autoplay cannot see (issue 1). It is a one-line fix in `playAgain()`.
- **For the Tester:**
  - Add direct `BlackjackTable` unit tests (V2), including a test for issue 1: reach GameOver with 234 or more cards dealt, then Play Again, and expect a reshuffle.
  - Add tests that every action is refused in every wrong state, with 312 cards and an unchanged bankroll afterwards.

---
---

# Phase 2, Iteration 2 - verification of the GUI fixes

Method: I read the "Phase 2, Iteration 2" section of `logs/developer_log.md` and the
uncommitted changes (`git diff` of `src/BlackjackTable.*` and `src/Dealer.*`, plus the full
`gui/TableView.cpp`, `gui/GuiGame.*`, `gui/AutoPlayer.*` and `gui/ScreenshotSaver.*`).
I compiled only to confirm, using throwaway files in the scratchpad and nothing in the repo:
- (a) a `BlackjackTable` driver: 20 seeds x 3000 rounds, starting bankroll 20, so Game Over and Play Again happen often;
- (b) the console built from HEAD and from the working tree, fed the same 4000-round scripted input with 8 seeds, and the outputs compared byte for byte;
- (c) `MeasureText` on the new labels;
- (d) the GUI build command, which gave 0 warnings.

## Updated verdict

**READY. All 6 issues RESOLVED, 0 regressions, 0 new issues.**

| Category | Phase 2 iter 1 | Phase 2 iter 2 |
|---|---|---|
| Checklist MET | 38 | 39 (R11 now MET) |
| PARTIAL | 1 | 0 |
| NOT MET | 1 (V2, Tester) | 0 (the Developer reports `tests/test_table.cpp` with 270 passing table tests; I did not audit that file) |
| Critical issues | 1 | 0 |
| Minor issues open | 5 | 0 |

## Fix-by-fix verification

| # | Issue | Status | Evidence | Reasoning |
|---|---|---|---|---|
| 1 | Play Again skipped the 75% reshuffle check | RESOLVED | BlackjackTable.cpp `nextRound` (calls `enterBetting()` after the GameOver branch), `playAgain` (calls `enterBetting()`), `enterBetting()` | Both transitions into Betting now run the same reshuffle check, and both run it after every card is back in the shoe. Driver (a) found **0** Betting phases started past 75% (it was 7 before the fix). Play Again reshuffled 111 times and set `reshuffledThisRound()`, so the notice shows. The 312 count held on every round. |
| 2 | Total and bet pills overlapped | RESOLVED | TableView.cpp:29-34, 221-231 (player), 175-176 (dealer) | The pills are laid out from their measured widths with a 10 px gap, centred as a pair, so they cannot overlap for any text. |
| 3 | No `can...()` for dealerStep/nextRound/playAgain | RESOLVED | BlackjackTable.h `canDealerStep`, `canNextRound`, `canPlayAgain`; BlackjackTable.cpp (each action starts with `if (!canX()) return false`); GuiGame.cpp:67, 69, 93; AutoPlayer.cpp:38-40 | `canPlayAgain` now includes `startingBankroll_ >= 10`. The GUI and autoplay no longer work out legality from `state()`. The only exception is `quit_` (GuiGame.cpp:71), which is a window action, not a game rule, and that is correct. |
| 4 | Display text duplicated in TableView | RESOLVED | Dealer.cpp `upCardText()`, used by `Dealer::showHand` and TableView.cpp:172; TableView.cpp:44-52 `handLabel` = `Hand::totalString()` with bust/blackjack upper-cased | The wording now lives once in the model. The GUI only changes the case. |
| 5 | GuiGame had three jobs | RESOLVED | GuiGame.h:31-50; AutoPlayer.h/.cpp; ScreenshotSaver.h/.cpp | See the regression checks below. |
| 6 | Long split hands overlapped | RESOLVED | TableView.cpp:58-67, 158, 205-209 | The fan shrinks so each split row is at most 540 px (centres at x=320 and x=960, so rows fit in 50-590 and 690-1230, a 100 px gap). Single hand: at most 1000 px. Dealer: at most 760 px. |

## Regression checks requested by the coordinator

1. **Does `enterBetting()` cover every path into Betting? Yes, for every transition.**
   - Betting can be reached in three ways:
     - (i) construction, where `state_` defaults to Betting (BlackjackTable.h member initialiser);
     - (ii) `nextRound()`;
     - (iii) `playAgain()`.
   - (ii) and (iii) both call `enterBetting()`. No other code assigns `State::Betting` (checked by reading every `state_ =` assignment).
   - (i) does not call `enterBetting()`. It doesn't need to: a freshly built shoe has 0 cards dealt, `lastBet_` is 0 and `pendingBet_` is 0, which is exactly what `enterBetting()` would produce.
   - The first round is therefore covered in effect. The comment "the ONLY way into a new Betting phase" is accurate for new phases.
2. **Do the new `can...()` queries match their actions exactly? Yes.**
   - `dealerStep()` returns true on every branch inside DealerTurn and false outside it, so `canDealerStep()` == `state_ == DealerTurn` matches exactly.
   - `nextRound()` returns true on both branches (GameOver and Betting) in RoundOver, so `canNextRound()` matches exactly.
   - `canPlayAgain()` is exactly the old inline condition.
   - Driver (a) asserted `canDealerStep()` and `canNextRound()` before every call: **0 mismatches**. A table built with a starting bankroll of 5 gives `canPlayAgain()` == false and `playAgain()` == false.
3. **Is `Dealer::upCardText()` safe before cards are dealt? Yes.**
   - It returns `""` when the hand is empty (Dealer.cpp `if (hands_[0].empty()) return "";`). Driver (a) confirmed this on a fresh table.
   - TableView calls it only after its own `h.empty()` early return (TableView.cpp:149).
   - The older `upCard()` still uses `card(0)`, which throws on an empty hand. That is unchanged from before, and no GUI code calls it.
4. **Does the console output stay identical? Yes.**
   - `showHand` prints `"(" + upCardText() + ")"`, which builds the same string as before. The empty guard can't trigger there, because the branch requires `h.size() >= 2`.
   - Test (b): 8 seeds x the same scripted 4000-round input, HEAD vs the working tree, **0 differing outputs**. The output includes 28 "(showing X)" lines for seed 42.
   - `Game.*` did not change in this iteration.
5. **Does the AutoPlayer / ScreenshotSaver split leave GuiGame with one job? Yes.**
   - GuiGame is now the interactive controller: the window loop, mapping button and key input to table actions, dealer pacing, and showing the toast.
   - `AutoPlayer` has no window code. It only calls the table's actions and `can...()` queries, reads the view's hole-card record, and owns all autoplay bookkeeping and the report and exit code.
   - `ScreenshotSaver` owns the folder, the counter and the capture.
   - GuiGame only selects AutoPlayer when it exists (GuiGame.cpp:128) and passes the screenshot result to the toast (GuiGame.cpp:148-151). That is coordination, not a second job.
   - The behaviour is the same as iteration 1: one action per frame, buttons enabled from the model, and the invariants checked after drawing. AutoPlayer adds a new "no Betting phase from an over-dealt shoe" check (AutoPlayer.cpp:142-145). Its threshold `cardsInShoe() <= 312 - 234` matches `Shoe::needsReshuffle()` exactly.
6. **Can the label layout still overlap? No case found.**
   - *Total and bet pills:* placed side by side from measured widths, so they cannot overlap. The widest pair, "BUST 26" (123 px) + 10 px + "bet 1000 (x2)" (158 px), is 291 px. At the split centres that gives 174-466 and 814-1106.
   - *Split rows:* each row is at most 540 px (+16 px of glow each side), with a gap of at least 68 px even with the glow.
   - *Result banners:* the widest is "WIN  +1000  (dealer bust)" at 349 px. At x=320 and x=960 they span 146-494 and 786-1134.
   - *Dealer:* the row ends at x≤1020, then a 20 px gap, then a pill of at most 162 px ("BLACKJACK!"). The right edge is at most 1202 px, inside 1280.
   - *Vertical bands are unchanged:* dealer 70-206, centre message 216-254, felt text 264-318, banner 332-370, cards 378-514, pills 528-562, toast 572-604, controls from 612.
   - Note, not an issue: past the thresholds (split hand of 13 or more cards, dealer 14 or more, single hand 19 or more) the fan offset drops below its normal spacing. The cards stay inside their area, just more tightly overlapped. These hand sizes are practically unreachable.

## New issues (verified)

None. I found no crash, no illegal action, no early hole card, no payout or bankroll problem, no card-count problem and no layout overlap in the iteration 2 changes.

## Thoughts (Phase 2, iteration 2)

The fixes are targeted and match the developer log one for one.
- `enterBetting()` is the right shape of fix for issue 1. It turns "remember to check the shoe" into a single entry point, so a future path into Betting can't forget it.
- Every action now has exactly one legality query, in the model. The GUI and autoplay read it instead of re-deriving it.
- Measured layout and a capped fan width remove the whole class of label and row overlaps, not just the case I reported.
- Splitting out AutoPlayer and ScreenshotSaver leaves GuiGame focused, and the autoplay now also checks the reshuffle rule.
- The test seam `shoeForTesting()` is documented and only moves existing cards.

The GUI meets the Phase 2 document and all earlier rules. No further Developer iteration is needed from the Evaluator's side.
