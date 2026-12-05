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
