# Developer Log - Blackjack (iteration 1)

## Usage

Compile (from `Agentic-Programming/`, Git Bash with `/c/msys64/ucrt64/bin` on PATH):

```
g++ -std=c++17 -Wall -Wextra -o blackjack src/*.cpp
```

Result: compiles with **zero warnings** (also clean with `-Wpedantic -Wshadow -Wconversion`).

Run:

```
./blackjack          # random shuffle
./blackjack 42       # optional seed -> reproducible shuffle
printf '100\nh\ns\nq\n' | ./blackjack 42    # scripted run
```

Controls: type a bet (10-500, never more than your bankroll), then `H` hit, `S` stand,
`D` double, `P` split (case-insensitive; only the moves legal right now are shown).
After each round `Y` plays again, `Q` quits. End of input (Ctrl+Z / Ctrl+D, or the end
of a piped file) quits cleanly.

## File layout

One `.h/.cpp` pair per class from the design table, plus `main.cpp`:

| File | Class |
|---|---|
| `src/Card.h/.cpp` | `Card` (+ `Rank`, `Suit` enums) |
| `src/Shoe.h/.cpp` | `Shoe` |
| `src/Hand.h/.cpp` | `Hand` |
| `src/Participant.h/.cpp` | `Participant` (abstract) |
| `src/Bettor.h/.cpp` | `Bettor` (pure interface; the `.cpp` is intentionally empty) |
| `src/Player.h/.cpp` | `Player : Participant, Bettor` |
| `src/Dealer.h/.cpp` | `Dealer : Participant` |
| `src/InputHandler.h/.cpp` | `InputHandler` |
| `src/Game.h/.cpp` | `Game` (+ `Outcome` enum) |
| `src/main.cpp` | wires `std::cin`/`std::cout` into `Game`, parses optional seed |

---

## Class-by-class reasoning

### Card
- **Responsibility:** rank + suit, point value, printing. Nothing else.
- `Rank` values `Two..Ten` are numerically 2..10, so `value()` is just a cast for number
  cards; J/Q/K return 10, Ace returns 11. The "Ace = 1 when 11 would bust" rule is **not**
  in `Card` because it depends on the other cards - that is `Hand`'s job (SRP).
- `isTenValue()` (10/J/Q/K) and `isAce()` exist because the dealer-peek rule and the
  blackjack rule are phrased in those terms.
- Printed as ASCII, e.g. `AS`, `10H`, `QD` (rank + suit letter C/D/H/S). ASCII was chosen
  over Unicode suit symbols because the Windows console often mis-renders UTF-8.
- Immutable (no setters), so a card can never "turn into" another card.
- **Assumption:** the constructor is public. The spec says Shoe is the only class that
  creates Cards; in the game code that is true (only `Shoe::Shoe` calls the constructor -
  grep-verifiable). I left it public rather than `friend Shoe` so the Tester can build
  `Hand`s directly in unit tests.

### Shoe
- **Responsibility:** owns all 312 cards as two piles: `drawPile_` (top = `back()`) and
  `discardPile_`. Creates the cards once in the constructor (6 decks x 4 suits x 13 ranks)
  and shuffles.
- **Conservation invariant (312):** after construction, cards are only *moved*:
  `draw()` pops one from the draw pile and returns it to a hand; `discard()` takes the
  hand's cards; `reshuffle()` moves the discard pile back into the draw pile. No code path
  creates or destroys a card. `totalCards()` = draw + discard, and
  `Game::totalCardsAccounted()` = `shoe.totalCards() + player.cardCount() + dealer.cardCount()`,
  which must always be 312 - that is the hook for the Tester.
- **Reshuffle at 75%:** `needsReshuffle()` is `cardsDealtSinceShuffle() >= 234`
  (`312 * 3 / 4`), where "dealt" = `312 - drawPileSize()`. `Game::playRound()` checks it
  *before taking the bet*, i.e. only between rounds when every card is back in the
  shoe, so a reshuffle can never happen mid-round and the discard pile is fully returned
  (rule clarification 8).
- **Running out mid-round is impossible:** a reshuffle happens whenever 234+ cards are dealt,
  so every round starts with at least 79 cards in the draw pile. A worst-case round
  (split into two hands that each hit many low cards + dealer drawing many low cards) uses
  far fewer than 79 cards (there are only 24 aces, 24 twos, 24 threes in the shoe; even
  absurd hands stay under ~30 cards). `draw()` still throws `std::logic_error` on an empty
  pile as a defensive invariant check; `main` catches it and prints an error instead of
  crashing. It should never fire.
- **Seeding:** `Shoe(std::optional<unsigned> seed)`; with a seed the `std::mt19937` is
  deterministic (tests), without one it uses `std::random_device`.
- **Test hook `stackTop(ranks)`:** moves *existing* cards of the requested ranks from inside
  the draw pile to the top so `ranks[0]` is the next card drawn, `ranks[1]` the one after,
  etc. It erases the found card and pushes it on top (net count unchanged), searching only
  below cards already placed. Returns `false` if a rank is not available. Suits are not
  chosen (rank is all the rules care about). Because cards are drawn in the order
  player, dealer-up, player, dealer-hole, a test that wants player A+K vs dealer 9+7 stacks
  `{Ace, Nine, King, Seven}`. After a split, hand 1 receives the next card, then hand 2.

### Hand
- **Responsibility:** the cards plus the bet, and every computation about them: `total()`,
  `isSoft()`, `isBust()`, `isBlackjack()`, `canSplit()`.
- **Total algorithm:** sum every ace as 1, and if there is at least one ace and
  `hard + 10 <= 21`, count one ace as 11. Only one ace can ever be 11 (two would be 22), so
  this is exactly "ace = 11 unless it busts". `isSoft()` is true precisely when that +10 was
  applied; displayed as `soft 17`.
- **Blackjack:** exactly two cards, total 21, **and not from a split** (`fromSplit_` flag) -
  rule clarification 4 (A+10 after a split pays 1:1).
- **canSplit:** two cards with *identical* `Rank` (K+K yes, K+Q no) - clarification 3. Chip
  and once-per-round checks are betting rules, so they live in `Player::canSplit`, not here.
- **State flags** `fromSplit_`, `splitAces_`, `doubled_`, `finished_`: the per-hand facts the
  rules need. Kept here because they describe the hand, not the player.
- `releaseCards()` hands the vector back (moved, not copied) for the discard pile and resets
  the hand. `removeSecondCard()` is used only by split.
- Display helpers: `cardsString()` (`[AS] [7D]`) and `totalString()`
  (`Blackjack!`, `bust 23`, `soft 18`, `17`).

### Participant (abstract)
- **Responsibility:** what anyone at the table with cards can do: `hit`, `stand`,
  `showHand`, `returnCards` (to the discard pile), and read-only `hand(i)`/`cardCount()`.
- Abstract because `showHand()` is pure virtual - the player and dealer display differently
  (dealer hides the hole card). This also makes "a generic participant" non-instantiable.
- **Deviation from the diagram:** the diagram shows `#Hand hand`; I hold
  `std::vector<Hand> hands_` (never empty) because the Player needs two hands after a split
  and `hit`/`stand` must act on a specific hand. The Dealer only ever has one hand and calls
  everything with the default index 0. This keeps `hit`/`stand` in the base class (as the
  design requires) instead of duplicating them in Player.
- `returnCards` is virtual so Player can reset its split flag and Dealer can re-hide its hole
  card, each after calling the base version.

### Bettor (interface)
- **Responsibility:** betting-only abilities: `bankroll`, `placeBet`, `canDoubleDown`/
  `doubleDown`, `canSplit`/`split`, `collect`.
- **ISP:** only `Player` implements it. `Dealer` inherits only `Participant`, so it is
  impossible at compile time to ask the dealer to bet, double or split.
- **Chip model:** a wager is deducted from the bankroll *when placed* (chips on the table);
  `collect(chips)` adds the amount returned at settlement (stake + winnings). Every deduction
  (`placeBet`, `doubleDown`, `split`) first checks `bankroll >= amount`, so **the bankroll
  can never go negative**. `collect` ignores non-positive amounts.

### Player : Participant, Bettor
- **Responsibility:** the bankroll and the legality of double/split. It does not read input
  and does not decide outcomes.
- `placeBet(amount)`: rejects `<= 0` or `> bankroll`, and only works before the deal. The
  10-500 table limits are enforced by `Game`/`InputHandler` (they are table rules, not a
  property of the player); `Game` passes `max = min(500, bankroll)`.
- `canDoubleDown(i)`: exactly two cards, hand not finished, not split aces, and
  `bankroll >= hand bet`. Works on a fresh split hand (two cards), which implements
  "double after split allowed except split aces". `doubleDown` deducts the extra bet,
  doubles the hand bet, draws exactly one card and finishes the hand.
- `canSplit(i)`: not yet split this round (`splitUsed_`), only one hand, hand not finished,
  `Hand::canSplit()` (same rank), `bankroll >= bet`. `split` deducts the second bet, moves
  the second card into a new hand with the same bet, marks both hands `fromSplit`
  (and `splitAces` for aces), deals one card to hand 1 then one to hand 2, and for aces
  finishes both hands immediately (one card each, no hit, no double).
- `returnCards` also resets `splitUsed_` so the once-per-round limit is per round.
- `allHandsBust()` lets Game apply "dealer does not draw if the player busted" correctly
  with two hands (dealer skips only if *every* hand busted).

### Dealer : Participant
- **Responsibility:** the automated hand: hidden hole card, silent peek, draw-to-17.
- `holeHidden_` starts `true` and is reset to `true` in `returnCards`, so every round starts
  hidden. `showHand` prints `[up] [?]` and `(showing X)` while hidden - the hole card's
  rank and the dealer total are never printed before `revealHole()`.
- `peekForBlackjack()`: up card is Ace or 10-value **and** the hand is blackjack. It only
  returns a bool; it does not reveal (rule 1, "silently").
- `playTurn(shoe)`: reveals, then `while total < 17 hit`. Because `total()` already counts
  a soft ace as 11, soft 17 is 17 and the dealer stands (rule 2, stands on all 17s). The
  dealer makes no other choice. Returns the number of cards drawn (Game prints it), which
  keeps the Dealer free of console text other than `showHand`.
- No betting methods at all (ISP).

### InputHandler
- **Responsibility:** all reading and validation of user input. Takes `std::istream&` and
  `std::ostream&` so tests can drive it with `std::istringstream`.
- Always `std::getline` then parse; never `cin >> int` (which leaves junk in the buffer
  and can loop forever on a failed stream).
- **Every method returns `std::optional`; `std::nullopt` means EOF/stream failure.** That
  makes the "EOF = quit" rule impossible to forget: callers must handle the empty case,
  and no loop can spin on a dead stream because `getline` failing exits immediately.
- `readBet(min, max)`: trims whitespace (also strips a Windows `\r`); rejects empty lines,
  anything containing a non-digit (letters, `-5`, `+5`, `1.5`, `50abc`, `5 0`), and values
  outside `[min, max]`. Digit strings longer than 9 chars are treated as out of range
  without being parsed, so `std::stoll` can never overflow/throw. Each failure prints a
  specific message and re-asks.
- `readAction(allowed)`: Game passes the letters that are legal *right now* (`"HS"` plus
  `D`/`P` when allowed); only those are shown in the prompt. Input is case-insensitive,
  must be exactly one letter. A known-but-illegal `D` or `P` gets a specific explanation;
  anything else gets "not a valid move". Then re-asks. The game state is never touched by
  bad input.
- `readPlayAgain()`: `Y`/`Q` (case-insensitive), re-asks otherwise.
- `trim` and `parseWholeNumber` are public static so they can be unit tested in isolation.

### Game
- **Responsibility:** round flow and settlement. Owns `Shoe`, `Player`, `Dealer` and an
  `InputHandler`; writes only to the injected `std::ostream`.
- `Game(std::istream&, std::ostream&, std::optional<unsigned> seed)`. `main` passes
  `std::cin`, `std::cout` and an optional seed from `argv[1]`.
- **`run()`**: loop - stop if bankroll < 10 (GAME OVER), play a round, stop on EOF, stop if
  bankroll < 10, ask play again (Q or EOF stops). Prints the final bankroll. Returns it.
- **`playRound()`** (public so tests can play exactly one round):
  1. reshuffle if needed (between rounds only);
  2. read bet in `[10, min(500, bankroll)]`; EOF here returns before any card is dealt;
  3. deal player, dealer up, player, dealer hole;
  4. **peek** (rule 1): if up card is A/10-value and dealer has blackjack -> reveal, settle
     (player BJ pushes, otherwise the original bet is lost - no double/split could have
     happened), end round. Otherwise print "no blackjack" (the hole card stays hidden);
  5. **player natural** (rule 6): pay 3:2 immediately, no action;
  6. otherwise player turn, then dealer turn;
  7. settle every hand, then return all cards to the discard pile.
- **Player turn:** hands are processed in order (hand 1 fully, then hand 2). Before each
  prompt: a bust hand is finished; a hand at exactly 21 auto-stands (see assumptions). The
  allowed-action string is rebuilt from `Player::canDoubleDown/canSplit` every prompt, so
  illegal moves can never be offered or accepted, and Player re-checks anyway
  (defence in depth). Hand references are re-fetched each iteration because `split()` may
  reallocate the hand vector.
- **Dealer turn:** reveal the hole card (this is the first moment it is shown, after the
  player's turn ends). If every player hand busted the dealer does not draw; otherwise
  `Dealer::playTurn`.
- **`evaluate(player, dealer)`** (static, pure): player bust -> Bust (loses even if the dealer
  also busts); both BJ -> Push; player BJ -> Blackjack; dealer BJ -> Lose; dealer bust ->
  DealerBust (win); else compare totals.
- **`payout(outcome, bet)`** (static, pure) returns chips handed back:
  Blackjack `bet + bet*3/2` (integer division = rounded down, e.g. bet 15 -> +22),
  Win/DealerBust `2*bet`, Push `bet`, Lose/Bust `0`. Net shown to the user = payout - bet.
  Doubled hands simply carry the doubled bet, so the same formula applies.
- `totalCardsAccounted()`, `shoe()`, `player()`, `dealer()` exist for tests.

---

## Rule-by-rule checklist (where each rule is enforced)

| Rule | Where |
|---|---|
| 6 decks / 312 cards, shuffled at start | `Shoe::Shoe` |
| Reshuffle only between rounds at 75% | `Game::playRound` start + `Shoe::needsReshuffle` |
| Cards never created/lost | `Shoe` only moves cards; `Game::totalCardsAccounted()` |
| J/Q/K = 10, Ace 11 or 1, soft display | `Card::value`, `Hand::total/isSoft/totalString` |
| Bust > 21, blackjack = A + 10-value in first two cards | `Hand::isBust/isBlackjack` |
| Start 1000, bet 10-500, not more than bankroll | `Player` ctor, `Game::playRound`, `InputHandler::readBet`, `Player::placeBet` |
| Bankroll never negative | every deduction checks `bankroll >= amount` (`Player`) |
| BJ 3:2 rounded down, win 1:1, push, loss | `Game::payout` |
| Game over < 10 chips | `Game::run` |
| Deal order P, D-up, P, D-hole | `Game::playRound` |
| Hole hidden until player's turn ends | `Dealer::holeHidden_`, `Dealer::showHand`; revealed only in peek-BJ, player-natural, or `dealerTurn` |
| Dealer draws to 17, stands on all 17s | `Dealer::playTurn` |
| Dealer doesn't draw if player busted | `Game::dealerTurn` via `Player::allHandsBust` |
| Dealer peek on A/10 | `Dealer::peekForBlackjack`, `Game::playRound` |
| Double: first two cards, doubles bet, one card, stands | `Player::canDoubleDown/doubleDown` |
| Split: same rank, once, enough chips, each hand original bet | `Hand::canSplit`, `Player::canSplit/split` |
| Split aces one card each, no hit/double | `Player::split` finishes both, `canDoubleDown` checks `isSplitAces` |
| 21 after split is not blackjack | `Hand::isBlackjack` checks `fromSplit_` |
| Double after split allowed (not split aces) | `Player::canDoubleDown` |
| No insurance / surrender | not implemented, not offered |
| Invalid input re-asks, never crashes | `InputHandler` |
| EOF = quit | `std::optional` returns from `InputHandler`, handled in `Game` |

---

## Assumptions / judgement calls (please review)

1. **EOF during the player's turn:** the remaining hands *stand*, the dealer plays and the
   round is settled normally, then the program exits. I chose this over refunding or
   forfeiting the bet because it neither creates nor destroys chips arbitrarily and keeps
   all 312 cards accounted for (they are returned to the discard pile). EOF at the bet or
   play-again prompt simply quits (no round in progress).
2. **Auto-stand on 21:** a hand that reaches exactly 21 stands automatically (hitting can
   only bust). The spec does not say whether hitting on 21 must be allowed.
3. **Split dealing order:** both split hands get their second card immediately at the
   moment of the split (hand 1 first, then hand 2), then hand 1 is played, then hand 2.
   Some casinos deal hand 2's card only when hand 1 is done; with a shuffled shoe this
   makes no difference to fairness, and it makes stacked-shoe tests predictable.
4. **Split requires one hand:** split is only possible once per round, so a split hand
   that is dealt another pair cannot be re-split.
5. **Dealer peek message:** when the up card is A/10-value and there is no blackjack, the
   game prints "Dealer checks the hole card... no blackjack." This reveals nothing about
   the hole card's rank (real dealers do the same).
6. **Hole card display after a natural:** when the player has a natural (and the dealer
   does not), the round is over, so the dealer's hole card is shown for the result.
7. **Bet max when bankroll < 500:** the max offered is the bankroll itself
   (`min(500, bankroll)`), so "more than bankroll" is reported as out of range with the
   correct limit shown.
8. **Doubling/splitting with exactly enough chips:** allowed when `bankroll >= bet`
   (bankroll here is what is left after the original bet was placed), so bankroll can
   reach exactly 0 but never below.
9. **Card constructor is public** (see Card section) for testability; only `Shoe` uses it in
   the game code.
10. `Participant` stores a vector of hands instead of a single `hand` (see Participant section).

## Developer sanity checks performed (not a test suite)

Scripted runs via `printf ... | ./blackjack <seed>`:
- Bad bets: `abc`, empty line, `50abc`, `-5`, `5`, `600`, `1001` all rejected with a message,
  then `100` accepted.
- Illegal action `x` and `P` without a pair rejected; `hit` (multi-letter) rejected.
- Split of 2s and 6s with double after split on both hands; split aces (one card each, no
  prompts); dealer blackjack via peek (round ends, -bet); player natural with bet 15 -> +22;
  dealer stands on soft 17 (A+6); dealer bust; hand 1 busts after a double while hand 2 wins.
- EOF at the bet prompt, EOF mid-turn, game over after losing everything, reshuffle message
  appears after enough rounds.
- Note for the Tester: on this machine Windows Application Control blocked a freshly
  compiled scratch driver executable (`drv.exe`), so I could not run a `stackTop`-based
  driver myself; `stackTop` was checked by code reading only.

---

# Iteration 2 - fixes for the Evaluator's six minor issues

Input: `logs/evaluator_log.md` (READY, 0 critical, 6 minor) and `logs/tester_log.md`
(260/260 passed). No rules, payouts or test hooks changed. The signatures used by
`tests/test_blackjack.cpp` still compile. The one exception is `Participant::hit`, which
now returns `bool` instead of `void`; callers that ignore the result are unaffected.

| # | File | Change | Why |
|---|---|---|---|
| 1 | `Game.cpp` `playRound()` | Returns `false` straight away (one message, no prompt, nothing dealt) when `bankroll < kMinBet`. Now checks the result of `placeBet`: if it fails, it returns `false` before dealing. | `playRound()` is public for tests. Without the guard, a direct call with fewer than 10 chips asked for an impossible "10-5" bet. Returning `false` means "no further round can be played", so a caller that loops on `playRound()` stops instead of spinning. Ignoring `placeBet`'s result could, in theory, deal a hand with a bet of 0. `run()` behaviour is unchanged because it already checks the bankroll first. |
| 2 | `Participant.h/.cpp` `hit()` | Now `bool hit(...)`. It refuses an invalid index, a finished hand (stood, doubled, split aces) or a bust hand, and returns `false` without drawing. | "Split aces get no more cards" and "a double takes exactly one card" were enforced only by Game's loop. They are now enforced in the model, just as `Player` already re-checks double and split. The check runs *before* `shoe.draw()`, so a refused hit moves no card and the 312 invariant holds. `Dealer::playTurn` breaks out of its loop if `hit` ever refuses (unreachable), so no endless loop is possible. |
| 3 | `Game.cpp` `playRound()` | Removed the "Dealer checks the hole card... no blackjack." line and the unused `dealerCanPeek` local. The peek is now just `if (dealer_.peekForBlackjack())`. | Rule Clarification 1 says the peek is silent and "nothing is revealed" when there is no blackjack. The doc is the source of truth. When the dealer *has* blackjack, the hole card is still revealed with "Dealer has BLACKJACK!" as the rule requires. |
| 4 | `Player.cpp` `showHand()` | A single (unsplit) doubled hand now shows "(doubled)" after its bet. | Matches the label split hands already had. |
| 5 | `Player.cpp` `split()` | `hands_.push_back(std::move(second))` (added `<utility>`). | The comment says the card is moved, not copied. Now the code does that. It has no visible effect on behaviour or the card count. |
| 6 | `InputHandler.cpp` `parseWholeNumber()` | After the all-digits check, leading zeros are stripped ("000" becomes "0"), and the 9-digit limit applies only to the significant digits. | `0000000050` was wrongly rejected as out of range. Huge numbers (more than 9 significant digits) still return `nullopt`, so `std::stoll` cannot overflow. `readBet` reports them with the usual "Bet must be between X and Y." message, the same one used for 501 or 0, which is accurate. |

## Build and test results (iteration 2)

- `g++ -std=c++17 -Wall -Wextra -o blackjack src/*.cpp`: exit 0, **no warnings**.
- `g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_tests tests/test_blackjack.cpp <src/*.cpp except main.cpp>`:
  exit 0, no warnings.
- `tests/run_tests`: **228 passed, 1 failed, 229 total.** The only failure is
  **U167 "Dealer A-up no BJ: 'no blackjack', player acts"**. It asserts that the
  "no blackjack" text appears, which is exactly the message intentionally removed by fix 3.
  The test needs updating by the Tester (for example: assert the player is prompted and the
  output does *not* contain "no blackjack" or the hole card). I did not edit `tests/`.
- Windows Application Control blocked the newly rebuilt `blackjack.exe` (Permission denied),
  including after one rebuild, so I could not run piped game sessions this iteration. The
  unit test binary did run. Fix 6 (leading zeros) and fix 4 (doubled label) were checked by
  code reading only. No current unit test covers them directly, so the Tester may want to
  add them, e.g. `parseWholeNumber("0000000050") == 50`, `parseWholeNumber("000") == 0`,
  a 30-digit zero-padded `50` is accepted, and `"1" + 20 zeros` is rejected.

---

# Phase 2: GUI (raylib 5.5)

## Build and run

```
# console (unchanged command; now also compiles Rules.cpp and BlackjackTable.cpp, which is harmless)
g++ -std=c++17 -Wall -Wextra -o blackjack src/*.cpp

# GUI: gui/*.cpp + every src/*.cpp except main.cpp and the console-only Game.cpp / InputHandler.cpp
g++ -std=c++17 -Wall -Wextra -Isrc -o blackjack_gui gui/*.cpp \
    src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp \
    src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp \
    -lraylib -lopengl32 -lgdi32 -lwinmm

./blackjack_gui                         # play
./blackjack_gui 42                      # or --seed 42: reproducible shoe
./blackjack_gui --autoplay 50 [--seed S]  # self-test, exit 0 = pass, 1 = invariant failed
```
Bad arguments print a usage line and exit with code 2.

Controls: chip buttons +10/+25/+100/+500 (keys 1-4), Clear (C), Deal (Enter), Hit (H),
Stand (S), Double (D), Split (P), Next Round (Enter), and Play Again (Enter) / Quit (Q) on the
game-over screen. F12 saves a screenshot to `images/`. Esc or the window close button exits.

## New and changed files

| File | Status | Purpose |
|---|---|---|
| `src/Rules.h/.cpp` | new | `Outcome` enum, `kMinBet`/`kMaxBet`, `Rules::evaluate`, `Rules::payout` (moved out of Game) |
| `src/BlackjackTable.h/.cpp` | new | UI-independent round state machine |
| `src/Dealer.h/.cpp` | changed | added `mustHit()` and `drawStep()`; `playTurn()` now uses them |
| `src/Game.h/.cpp` | changed | `Outcome`/limits come from Rules; `evaluate`/`payout` forward to Rules |
| `gui/CardRenderer.h/.cpp` | new | draws one card face up or face down |
| `gui/Button.h/.cpp` | new | clickable button with hover/disabled looks and a shortcut key |
| `gui/TableView.h/.cpp` | new | draws the table from read-only state |
| `gui/GuiGame.h/.cpp` | new | window loop: input, dealer pacing, screenshots, autoplay |
| `gui/main.cpp` | new | argument parsing (`--autoplay N`, `--seed S` or bare `S`) |

## How the rules are reused, not duplicated

- **Settlement moved, not copied.** `evaluate`/`payout` used to live in `Game`, which also
  depends on the console-only `InputHandler`. I moved them, the `Outcome` enum and the
  10/500 limits into a small `Rules` class (pure static functions). `Game::evaluate`,
  `Game::payout`, `Game::kMinBet` and `Game::kMaxBet` still exist and forward to Rules, so
  every test hook and the console flow are unchanged. All 265 unit tests pass. The GUI build
  therefore does not need `Game.cpp` or `InputHandler.cpp` at all.
- **Dealer draw rule written once.** The GUI must show the dealer drawing one card at a time,
  so the draw-to-17 loop could not stay inside `playTurn()`. I added `Dealer::mustHit()` (the
  only place `total < 17` is written) and `Dealer::drawStep(shoe)`, which draws exactly one card
  and only if the hole card is already revealed and `mustHit()`. The console's `playTurn()` now
  just loops over `drawStep()`, so both front ends run the same rule code.
- **Everything else is called, not re-implemented.** Hand totals, soft/bust/blackjack,
  `Player::canDoubleDown/canSplit/doubleDown/split/placeBet`, `Participant::hit` (which refuses
  finished hands), `Dealer::peekForBlackjack`, `Shoe` reshuffle, and `Rules::evaluate/payout`.
  `BlackjackTable` decides only *when* each happens.

## Class-by-class reasoning

### Rules (src/)
- **Single responsibility:** the table limits and the settlement rules. Both front ends need
  them, so they belong in neither `Game` nor `BlackjackTable`.
- It is a class with static members rather than free functions, to match the
  one-class-per-file layout.

### BlackjackTable (src/)
- **Single responsibility:** the round state machine
  `Betting -> PlayerTurn -> DealerTurn -> RoundOver -> (Betting | GameOver)`. It has no raylib
  and no I/O, so it can be unit tested without a window.
- **Actions return whether they were legal**: `addChips`, `clearBet`, `deal`/`placeBet`,
  `hit`, `stand`, `doubleDown`, `split`, `dealerStep`, `nextRound`, `playAgain`. In iteration 1 only the
  betting and player actions had a matching `can...()` query (corrected in Phase 2 iteration 2: `canDealerStep`, `canNextRound`, `canPlayAgain` were added, so now every action has one). Each action re-checks its own query, so calling an illegal
  action changes nothing. Where `Player` already checks legality (double, split, bet), the
  table also requires the model call to succeed.
- **Betting:** the pending bet is built from chips. `canAddChips(c)` requires
  `pending + c <= min(500, bankroll)`, so the bet can never exceed either limit. `canDeal()`
  requires `10 <= pending <= maxBet`, so Deal is disabled below 10. After a round, the previous
  bet is offered again, reduced to what is affordable (or 0 if that is under 10).
- **Same round flow as the console:** deal order player, dealer up, player, dealer hole.
  On a silent peek blackjack (Rule 1) the hole card is revealed and the round settles at once.
  A player natural (Rule 6) is paid immediately. Otherwise PlayerTurn starts. `advanceTurn()`
  applies the console's policy: a bust hand ends, a hand at 21 stands automatically, and play
  moves to hand 2 after a split. Split aces are already finished in `Player::split`, so they go
  straight to the dealer.
- **DealerTurn is stepped:** the first `dealerStep()` flips the hole card. Each later step draws
  one card while `Dealer::mustHit()`, and the final step stands and settles. If every player
  hand busted, the dealer draws nothing (the flip is still shown, then results).
- **Between rounds:** `nextRound()` returns every card to the discard pile, then goes to
  GameOver if bankroll < 10. Otherwise it reshuffles if 75% has been dealt (the only place
  that happens, with every card back in the shoe) and sets `reshuffledThisRound()` for the
  notice. `playAgain()` replaces the Player with a fresh 1,000-chip Player; the shoe and its
  312 cards are kept.
- **Read-only queries for the view:** `player()`, `dealer()` (const refs), bankroll, current
  bet, `cardsInShoe()`, `results()` (outcome, bet, net per hand), `roundNet()`,
  `holeCardRevealed()`, `totalCardsAccounted()` (= 312), `dealerHadBlackjack()`.

### CardRenderer (gui/)
- **Single responsibility:** draw one card at a position, face up or face down. It never
  sees game state.
- Face up: white rounded rectangle with a shadow, rank in the top-left and bottom-right
  corners, a small suit under the corner rank and a big centre pip. Hearts and diamonds are
  red; clubs and spades are black.
- **Suits are drawn with primitives** (circles and triangles: heart = 2 circles + triangle,
  spade = inverted heart + stem, club = 3 circles + stem, diamond = 2 triangles). raylib's
  default font has no suit glyphs, and loading a Windows font risks a missing file. Using only
  the built-in font plus primitives means there is nothing to load, so a missing font cannot
  crash the game.
- Face down: a blue back with a diagonal lattice, clipped with scissor mode.

### Button (gui/)
- **Single responsibility:** a clickable rectangle (or round casino chip) with hover and
  disabled looks and an optional shortcut key. It does not know the game.
- `pressed()` is true only if the button is **visible and enabled** and was clicked or had its
  key pressed this frame. A greyed-out button therefore cannot fire, by mouse or by keyboard.

### TableView (gui/)
- **Single responsibility:** draw the table: felt, HUD (bankroll, bet, cards left in shoe),
  dealer and player hands with total pills ("soft 17", "BUST 23", "BLACKJACK"), per-hand bet
  pills ("(x2)" when doubled), the active-hand highlight after a split, per-hand result
  banners (WIN / LOSE / PUSH / BLACKJACK / BUST with chips), the centre message (bet prompt,
  reshuffle notice, round net), the game-over overlay and screenshot toasts.
- It only receives `const BlackjackTable&`, so **it cannot change game state** (enforced by
  the compiler).
- **Hole card rule enforced in drawing:** the dealer's second card is drawn face up only if
  `table.holeCardRevealed()` **and** the state is not Betting or PlayerTurn. If the model ever
  reported a reveal during those states, the view would still draw the card face down and set
  `holeGuardTriggered()`. While the hole card is hidden, the dealer pill shows only
  "showing X" (the up card), never the total. The view records `holeDrawnFaceUp()` per frame,
  so autoplay checks what was actually drawn, not only the model's flag.

### GuiGame (gui/)
- **Single responsibility:** the window loop. It turns input into `BlackjackTable` actions,
  paces the dealer, saves screenshots and runs autoplay. It contains no blackjack rules.
- **Illegal clicks are prevented in three layers:** (1) every frame, each button's
  enabled/visible flag is set from the matching `can...()` query; (2) a disabled or hidden
  button never reports a press; (3) the action itself re-checks legality in the model. At most
  one action runs per frame, so key-mashing (e.g. H and S together) cannot chain two actions
  in one frame.
- **Dealer pacing:** in DealerTurn a timer calls `dealerStep()` every 0.6 s (0.1 s in
  autoplay): flip, then one card per step, then results.
- **F12 screenshot** to `images/blackjack_<date>_<time>_<n>.png`. The folder is created with
  `std::filesystem::create_directories` using the `error_code` overload, so it never throws.
  Failure shows a toast instead of crashing. Pending draws are flushed, then exactly
  `GetRenderWidth() x GetRenderHeight()` pixels are read. `LoadImageFromScreen()` was not used
  because on this 125%-scaled Windows display it reads a DPI-scaled area larger than the
  framebuffer, which gave an offset image with black bands.
- **Closing:** Esc or the window close button ends the loop, and `CloseWindow()` always runs.

### --autoplay N
- Plays N rounds with random **legal** actions at a fast, visible pace (an action about every
  0.05 s, dealer step every 0.1 s, a 0.25 s pause on results). Betting builds random chip
  stacks, including Clear, then deals. PlayerTurn picks randomly among Hit, Stand, Double and
  Split as allowed.
- About 30% of ticks also **probe a random action that is illegal right now** and fail the run
  if the model accepts it. A legal action that is refused also fails the run.
- **Every frame after drawing:** total cards == 312; bankroll >= 0; during Betting and
  PlayerTurn, the model has not revealed the hole card and TableView did not draw it face up;
  the view's guard did not trigger.
- On GameOver it presses Play Again and keeps going. A round counts when it reaches RoundOver.
- Exit codes: 0 with `AUTOPLAY PASS: ...` (rounds, frames checked, illegal probes refused,
  final bankroll, cards 312/312); 1 with `AUTOPLAY FAIL after X rounds: <reason>`. If the window
  is closed early, it prints `AUTOPLAY STOPPED ...` and exits 0, because no invariant failed.

## Results

- Console: `g++ -std=c++17 -Wall -Wextra -o blackjack src/*.cpp` gives **0 warnings**. The link
  step could not overwrite `blackjack.exe` because a leftover `blackjack.exe` process (PID 14020,
  not started by me) is still running and locks the file. The same command linked successfully
  to another output path, and `-fsyntax-only` is clean.
- GUI build command above: **0 warnings**, exit 0.
- `blackjack_gui --autoplay 50`: `AUTOPLAY PASS: 50 rounds, 2511 frames checked, 138 illegal
  actions probed and refused, final bankroll 965, cards 312/312.` (exit 0). With `--seed 123`:
  PASS, 2289 frames, 109 probes, exit 0.
- Unit tests (`tests/test_blackjack.cpp` rebuilt against the new sources): **265 passed,
  0 failed**.
- Visual check: I used a throwaway copy (outside the repo, since deleted) that saved frames to
  the scratchpad. I inspected the betting screen, the hidden hole card with "showing 2",
  split hands side by side with hand 1 highlighted and Split greyed out, and the result
  banners with dealer bust.

## Assumptions (please review)

1. **Strict chip limits:** a chip button is disabled if it would push the bet above
   min(500, bankroll); it is not clamped. This makes "the bet can never go above" literal and
   easy to test.
2. **Previous bet re-offered:** after a round the previous bet is pre-filled (reduced to what
   is affordable). The player can Clear it.
3. **Hole flip when all hands bust:** the hole card is still flipped (one paced step) before
   the results, but the dealer draws nothing.
4. **Esc closes the window** (raylib default), the same as the close button.
5. **raylib's own F12 screenshot:** the installed libraylib was built with
   `SUPPORT_SCREEN_CAPTURE`, so pressing F12 also makes raylib save its own `screenshot000.png`
   next to the program. That cannot be disabled without rebuilding raylib. The deliverable
   copy is the one in `images/`. `images/` is relative to the working directory, so run the
   program from `Agentic-Programming/`.
6. **Autoplay window closed early:** this exits 0 with a STOPPED message, because the spec
   uses exit 1 only for invariant failures.
7. **Play Again keeps the shoe:** it resets the bankroll and hands, not the shoe. The 312-card
   invariant holds because all cards were returned in `nextRound()`.

---

# Phase 2, Iteration 2: GUI fixes from the Evaluator and Tester

Input: the "Phase 2: GUI" sections of `logs/evaluator_log.md` (1 critical, 5 minor) and
`logs/tester_log.md` (588/588 passed, with notes). The only rule change is fix 1, which puts
the existing 75% reshuffle rule back on the Play Again path. Payouts did not change, and every
existing test hook is kept.

| # | Files | Change | Why |
|---|---|---|---|
| 1 (CRITICAL) | `src/BlackjackTable.h/.cpp` | New private `enterBetting()`: runs the reshuffle check (and sets the reshuffle notice), offers the rebet, and sets `Betting`. `nextRound()` and `playAgain()` now both enter Betting **only** through it. | `nextRound()` went to GameOver before the `needsReshuffle()` check, and `playAgain()` never checked it, so a round could be dealt from a shoe more than 75% dealt. With a single entry point into Betting the check cannot be skipped on any path. The reshuffle still happens only when every card is back in the shoe. |
| 2 | `gui/TableView.cpp` | The total and bet pills under each hand are now placed from their **measured** widths (`MeasureText` + padding), side by side with a 10 px gap, centred on the hand. The dealer's pill is placed the same way. | Fixed offsets (cx-70 / cx+70) let a wide "BUST 26" pill overlap a wide "bet 1000 (x2)" pill. Measured placement cannot overlap, whatever the text. |
| 3 | `src/BlackjackTable.h/.cpp`, `gui/GuiGame.cpp`, `gui/AutoPlayer.cpp` | Added `canDealerStep()`, `canNextRound()`, and `canPlayAgain()` (GameOver **and** startingBankroll >= 10). The actions use them, the GUI buttons and dealer pacing use them, and autoplay's legality table uses them. | GuiGame and autoplay were working out these three from `state()` themselves, a second copy of a legality rule that also missed the starting-bankroll condition. Now every action has exactly one legality query, in the model. I corrected the iteration-1 log sentence that claimed this was already true. |
| 4 | `src/Dealer.h/.cpp`, `gui/TableView.cpp` | New `Dealer::upCardText()` ("showing 10" / "showing A"), used by both the console `showHand` and the GUI. The GUI hand label is now `Hand::totalString()` (upper-cased only for bust/blackjack, giving "BUST 23" / "BLACKJACK!"). | Removes the two copies of display text in TableView, so the wording lives in the model once. Console output is byte-for-byte unchanged (spot-checked: "(showing A)", "(showing 10)", "(soft 17)", "(Blackjack!)"). |
| 5 | `gui/AutoPlayer.h/.cpp` (new), `gui/ScreenshotSaver.h/.cpp` (new), `gui/GuiGame.h/.cpp` | The autoplay driver (random legal actions, illegal-move probes, per-frame invariant checks, PASS/FAIL report, exit code) moved into `AutoPlayer`. The F12 capture moved into `ScreenshotSaver`. GuiGame keeps only the window loop, buttons/input, dealer pacing and the toast. | SRP: GuiGame had three jobs. `AutoPlayer` has no window code; it only calls the table's actions and `can...()` queries, and reads the view's hole-card record. `ScreenshotSaver` keeps the never-throw folder creation and DPI-safe capture from iteration 1. |
| 6 | `gui/TableView.cpp` | New `fitOffset(n, normal, maxRowWidth)`. The card fan shrinks so a row never exceeds its area: 540 px per split hand (hands now centred at 25% / 75% of the width), 1000 px for a single hand, 760 px for the dealer (room for its pill). | Split hands with 11 or more cards (12 or more for the cards themselves) overlapped the other hand. Short hands keep the normal spacing. |
| 7 | `src/BlackjackTable.h/.cpp` | Added the test seam `Shoe& shoeForTesting()`. The private member is still named `shoe_` with the same type, so the Tester's existing private-access trick in `tests/test_table.cpp` keeps compiling. | Tests can stack the shoe through a documented hook. `Shoe::stackTop` only moves existing cards, so the 312 invariant still holds. |

Extra autoplay invariant (added with fix 1): on every frame in `Betting`, the draw pile must
hold more than 78 cards (`312 - 234`). A Betting phase that starts from an over-dealt shoe
now fails the run with "missed reshuffle".

## Build and test results (Phase 2, iteration 2)

All with `PATH=/c/msys64/ucrt64/bin:$PATH`:

| Build | Command | Result |
|---|---|---|
| GUI | `g++ -std=c++17 -Wall -Wextra -Isrc -o blackjack_gui gui/*.cpp src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp -lraylib -lopengl32 -lgdi32 -lwinmm` | exit 0, **0 warnings** (gui/*.cpp now includes AutoPlayer.cpp and ScreenshotSaver.cpp) |
| Console | `g++ -std=c++17 -Wall -Wextra -o tests/blackjack_console src/*.cpp` | exit 0, **0 warnings** (`blackjack.exe` is still locked by the user's running process and was not touched) |
| Unit | `tests/test_blackjack.cpp` + `src/*.cpp` except main.cpp | exit 0, 0 warnings; **265 passed, 0 failed** |
| Table | `tests/test_table.cpp` + the model files above (no raylib) | exit 0, 0 warnings; **270 passed, 0 failed** |

- `blackjack_gui --autoplay 50`: `AUTOPLAY PASS: 50 rounds, 2290 frames checked, 127 illegal
  actions probed and refused, final bankroll 185, cards 312/312.` (exit 0)
- `blackjack_gui --autoplay 200 --seed 7`: `AUTOPLAY PASS: 200 rounds, 9583 frames checked, 484
  illegal actions probed and refused, final bankroll 307, cards 312/312.` (exit 0). This includes
  the new "no Betting phase from an over-dealt shoe" check.
- No existing test broke. None needs updating. The Tester may want to add tests for the new
  behaviour:
  - Play Again from an over-dealt shoe reshuffles and sets `reshuffledThisRound()`.
  - `canPlayAgain()` is false when the table was built with a starting bankroll below 10.
  - `canDealerStep()` and `canNextRound()` match their actions.
  - `shoeForTesting()` can replace the private-access trick.
- **Runtime note:** `blackjack_gui.exe` links raylib, glfw and libstdc++ as DLLs from
  `C:\msys64\ucrt64\bin`. Run it from a shell with that folder on PATH (MSYS2 shell, or Git
  Bash after `export PATH=/c/msys64/ucrt64/bin:$PATH`). Without it the exe cannot start.
  Git Bash reports exit 127 with no message. PowerShell on this machine already has the
  folder on PATH.
