#ifndef BLACKJACK_BETTOR_H
#define BLACKJACK_BETTOR_H

#include <cstddef>

class Shoe;

// Bettor (interface): betting-only abilities. Only Player implements it, so
// Dealer never sees (and cannot be asked to perform) betting operations (ISP).
//
// Chip accounting model: a wager is deducted from the bankroll the moment it
// is placed (chips "on the table"). Settlement hands back the total amount
// returned (stake + winnings) via collect(). Every deduction first checks the
// bankroll covers it, so the bankroll can never go negative.
class Bettor {
public:
    virtual ~Bettor() = default;

    virtual int bankroll() const = 0;

    // Starts a round with one hand carrying `amount`. Returns false (and
    // changes nothing) if amount <= 0 or more than the bankroll.
    virtual bool placeBet(int amount) = 0;

    virtual bool canDoubleDown(std::size_t handIndex) const = 0;
    // Doubles the hand's bet, takes exactly one card, then the hand stands.
    virtual bool doubleDown(Shoe& shoe, std::size_t handIndex) = 0;

    virtual bool canSplit(std::size_t handIndex) const = 0;
    // Splits a same-rank pair into two hands, each with the original bet.
    virtual bool split(Shoe& shoe, std::size_t handIndex) = 0;

    // Adds chips returned by settlement (stake + winnings). Ignores amount <= 0.
    virtual void collect(int chips) = 0;
};

#endif
