#ifndef BLACKJACK_RULES_H
#define BLACKJACK_RULES_H

#include "Hand.h"

// Outcome of one player hand against the dealer.
enum class Outcome { Blackjack, Win, DealerBust, Push, Lose, Bust };

// Rules: the table limits and the settlement rules (who won, how much is paid),
// shared by the console Game and the GUI's BlackjackTable so they are written
// exactly once. Pure static functions: no state, no I/O.
class Rules {
public:
    static constexpr int kMinBet = 10;
    static constexpr int kMaxBet = 500;

    // Result of one finished player hand against the finished dealer hand.
    static Outcome evaluate(const Hand& player, const Hand& dealer);

    // Chips returned to the bankroll for a hand with `bet` (stake + winnings).
    // Blackjack 3:2 is rounded down to whole chips.
    static int payout(Outcome outcome, int bet);
};

#endif
