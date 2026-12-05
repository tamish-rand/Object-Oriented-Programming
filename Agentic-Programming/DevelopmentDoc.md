# Blackjack - Development Document

## Purpose
A single player casino style card game known as blackjack or 21. The player plays against the dealer which will be the computer. The goal of the player is to get closer to 21 than the dealer is without going over 21. It'll follow the standard blackjack rules on the Bicycle website (https://bicyclecards.com/how-to-play/blackjack) so there's no confusion. Example of a simple blackjack game: https://www.247blackjack.com/

Language: C++17, console application, compiled with g++.

## Design
Create a generic class `Participant` where the player and dealer will both inherit from. The player and dealer will both have a hand or "set of cards" and also gain the ability to hit, which is getting another card, or stand, which is passing. The dealer will get the same abilities as the player except for being able to bet, double down, split, or have a module to make its own decision, as it will be automated.

### Class Design (SRP / ISP)
Each class has one responsibility. Small interfaces keep classes from depending on abilities they do not use.

| Class | Single responsibility |
|---|---|
| `Card` | Holds a rank and suit; knows its point value and how to print itself. |
| `Shoe` | Owns the 312 cards: draw pile + discard pile. Shuffles, deals, collects discards, reshuffles at 75% penetration. The only class that creates `Card` objects. |
| `Hand` | A set of cards plus its bet. Computes total, soft/hard, bust, blackjack, can-split. |
| `Participant` (abstract) | Base for anyone holding a hand: hit, stand, show hand, return cards to the discard pile. |
| `Bettor` (interface) | Betting-only abilities: place bet, double down, split, bankroll. Only `Player` implements it (ISP: the dealer never sees betting methods). |
| `Player` : `Participant`, `Bettor` | Human-controlled. Bankroll, one or two hands (after a split). |
| `Dealer` : `Participant` | Automated. Hole card hidden until revealed; draws to 17, stands on all 17s. |
| `InputHandler` | Reads and validates all console input (bets, actions, play again). Re-asks on bad input. Never crashes. |
| `Game` | Runs the round flow: bet -> deal -> player turn -> dealer turn -> settle -> next round. Owns the `Shoe`, `Player`, `Dealer`. |

```mermaid
classDiagram
    class Card {
        -Rank rank
        -Suit suit
        +value() int
        +toString() string
    }
    class Shoe {
        -vector~Card~ drawPile
        -vector~Card~ discardPile
        +draw() Card
        +discard(cards)
        +needsReshuffle() bool
        +reshuffle()
        +totalCards() int
    }
    class Hand {
        -vector~Card~ cards
        -int bet
        +add(Card)
        +total() int
        +isSoft() bool
        +isBust() bool
        +isBlackjack() bool
        +canSplit() bool
    }
    class Participant {
        <<abstract>>
        #vector~Hand~ hands
        +hit(Shoe&, handIndex) bool
        +stand(handIndex)
        +showHand(ostream&)*
        +returnCards(Shoe&)
    }
    class Bettor {
        <<interface>>
        +bankroll() int
        +placeBet(int) bool
        +canDoubleDown(handIndex) bool
        +doubleDown(Shoe&, handIndex) bool
        +canSplit(handIndex) bool
        +split(Shoe&, handIndex) bool
        +collect(int)
    }
    class Player {
        -int bankroll
        +showHand(ostream&)
    }
    class Dealer {
        -bool holeHidden
        +peekForBlackjack() bool
        +playTurn(Shoe&) int
        +revealHole()
        +showHand(ostream&)
    }
    class InputHandler {
        +readBet(min, max) optional~int~
        +readAction(allowed) optional~char~
        +readPlayAgain() optional~bool~
    }
    class Game {
        -Shoe shoe
        -Player player
        -Dealer dealer
        +run() int
        +playRound() bool
        -playerTurn() bool
        -dealerTurn()
        -settle()
    }
    Participant <|-- Player
    Participant <|-- Dealer
    Bettor <|.. Player
    Game *-- Shoe
    Game *-- Player
    Game *-- Dealer
    Game --> InputHandler
    Participant *-- Hand
    Hand o-- Card
    Shoe *-- Card
```
*Diagram updated after iteration 2 to match the implementation: `Participant` holds a list of hands so the player can split (the dealer always has one), input methods return `optional` so end of input can be detected, and `hit` returns `bool` so it can refuse a finished hand.*

### Card Requirement
- Use a shoe of 6 standard 52-card decks (312 cards), shuffled at the start.
- Reshuffle only between rounds, once 75% of the shoe has been dealt.
- Cards can never be created or lost. Cards in the shoe + hands + discard pile always equal 312.

### Hand Requirement
- Number cards are worth their number, J/Q/K are worth 10.
- An Ace counts as 11 unless that busts the hand, then it counts as 1. Show soft hands as "soft 17".
- A hand over 21 is a bust. An Ace plus a 10-value card as the first two cards is a blackjack.

### Betting Requirement
- The player starts with 1,000 chips. Min bet is 10, max bet is 500.
- A player cannot bet or double more than they have. Bankroll can never go negative.
- Blackjack pays 3:2, a win pays 1:1, a tie (push) returns the bet, a loss takes the bet.
- Game over when the player has fewer than 10 chips or quits.

### Dealer Functionalities
- Deals in order: player, dealer face up, player, dealer face down (hole card).
- Keeps the hole card hidden until the player's turn is over.
- Draws until it reaches 17 or more, then stands. Never makes any other choice.
- Does not draw if the player has already busted.

### Player Functionalities
- Hit: take one card.
- Stand: end the turn.
- Double Down: only on the first two cards. Doubles the bet, takes exactly one card, then stands.
- Split: only on two cards of the same rank, once per round. Each hand gets the original bet. Split Aces get one card each.

### Rule Clarifications
These resolve points the requirements above leave open:
1. **Dealer peek:** if the dealer's up card is an Ace or 10-value, the dealer silently checks the hole card for blackjack before the player acts. If it is blackjack, the hole card is revealed and the round ends immediately (player blackjack pushes, otherwise the player loses only the original bet). If not, nothing is revealed.
2. **Soft 17:** the dealer stands on all 17s, including soft 17.
3. **Split rank:** "same rank" means identical rank (K+K yes, K+Q no). Splitting requires enough chips to cover the second bet.
4. **After a split:** an Ace + 10-value is 21, not blackjack (pays 1:1). Double after split is allowed except on split Aces. Split Aces receive exactly one card each and cannot be hit.
5. **Blackjack payout:** 3:2 is paid in whole chips, rounded down (e.g. bet 15 -> wins 22).
6. **Natural blackjack:** a player blackjack with no dealer blackjack is paid immediately; the player takes no action.
7. **No insurance and no surrender.**
8. **Reshuffle:** the discard pile is returned to the shoe and shuffled, so the total stays at 312.

### Inputs and Outputs
- Inputs: bet amount (number), action (H hit, S stand, D double, P split), Y play again or Q quit.
- Outputs: both hands with totals, dealer hole card shown as a question mark, result of each hand, chips won or lost, current bankroll.
- Any invalid input (letters for a bet, empty line, illegal move) re-asks the player without crashing or changing the game.
- End of input (EOF) is treated as quit, so the program never loops forever.

### Failure Conditions
- Wrong hand total or wrong payout.
- The dealer reveals its hole card early or breaks the draw-to-17 rule.
- Cards duplicated or missing, or the shoe runs out mid-round.
- Bankroll goes negative or an illegal move is allowed.
- Program crashes or freezes on any input.

### Priorities
1. Correct rules, scoring, and payouts.
2. Never crash on bad input.
3. Clean, readable console display.

## Methods of Execution and Validation (Programmer in the Loop)

Pipeline:
```
Implement -> Evaluate <-> Test
    ^-------------------------|
```
The human (programmer in the loop) wrote this document, reviews every log, and decides whether another iteration is needed.

### Agent Specifications

**Developer**
- Input: this development document (and Evaluator/Tester logs on later iterations).
- Responsibility: write the C++ source in `src/` following the class design above. Keep game logic separate from console I/O so it can be tested (e.g. `Game` takes `std::istream&`/`std::ostream&`; `Shoe` can be seeded).
- Output: source code + `logs/developer_log.md` explaining WHY each design decision was made.
- Does not: grade its own work or write the test suite.

**Evaluator**
- Input: this document, the source code, `logs/developer_log.md`.
- Responsibility: read the code (does not run it) and check every requirement, rule clarification, failure condition, and the SRP/ISP class design. Confirm the Developer's stated intent matches the code.
- Output: `logs/evaluator_log.md` with a requirement-by-requirement checklist (MET / NOT MET / PARTIAL), reasoning, and a list of issues for the Developer.
- Does not: edit the source code.

**Tester**
- Input: this document and the source code.
- Responsibility: compile with `g++ -std=c++17 -Wall -Wextra`, write unit tests (`tests/`) for scoring, payouts, card conservation, dealer rules, and illegal moves, and run scripted input sessions (bad bets, empty lines, illegal actions, EOF).
- Output: `logs/tester_log.md` listing every test, its expected and actual result, and PASS/FAIL.
- Does not: fix the game code (reports failures back to the Developer).
