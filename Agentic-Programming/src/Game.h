#ifndef BLACKJACK_GAME_H
#define BLACKJACK_GAME_H

#include <istream>
#include <optional>
#include <ostream>
#include <string>

#include "Dealer.h"
#include "InputHandler.h"
#include "Player.h"
#include "Rules.h"   // Outcome, table limits, evaluate/payout (shared with the GUI)
#include "Shoe.h"

// Game: runs the round flow bet -> deal -> peek -> player turn -> dealer turn
// -> settle -> collect cards. Owns the Shoe, Player and Dealer, and talks to
// the user only through InputHandler (input) and the injected ostream (output).
class Game {
public:
    static constexpr int kMinBet = Rules::kMinBet;
    static constexpr int kMaxBet = Rules::kMaxBet;

    Game(std::istream& in, std::ostream& out, std::optional<unsigned> seed = std::nullopt);

    // Plays rounds until the player quits, input ends, or bankroll < kMinBet.
    // Returns the final bankroll.
    int run();

    // Plays exactly one round (reshuffling first if needed). Returns false if
    // input ended (EOF) during the round, or if no round could be played because
    // the bankroll is below kMinBet (no prompt, nothing dealt); true otherwise.
    // If EOF happens at the
    // bet prompt no cards are dealt; if it happens during the player's turn,
    // all remaining hands stand and the round is finished normally.
    bool playRound();

    // Pure rule functions (static so they can be unit tested without a game).
    // evaluate/payout forward to Rules (kept here so existing tests and callers work).
    static Outcome evaluate(const Hand& player, const Hand& dealer);
    // Chips returned to the bankroll for a hand with `bet` (stake + winnings).
    // Blackjack 3:2 is rounded down to whole chips.
    static int payout(Outcome outcome, int bet);
    static std::string describe(Outcome outcome);

    // Accessors for tests.
    Shoe& shoe();
    const Player& player() const;
    const Dealer& dealer() const;
    // Shoe (draw + discard) + all cards in hands. Must always equal 312.
    int totalCardsAccounted() const;

private:
    bool playerTurn();       // false if input ended
    void dealerTurn();
    void settle();
    void collectCards();
    void showTable() const;

    std::ostream& out_;
    InputHandler input_;
    Shoe shoe_;
    Player player_;
    Dealer dealer_;
};

#endif
