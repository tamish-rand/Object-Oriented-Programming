#ifndef BLACKJACK_PARTICIPANT_H
#define BLACKJACK_PARTICIPANT_H

#include <cstddef>
#include <ostream>
#include <vector>

#include "Hand.h"
#include "Shoe.h"

// Participant (abstract): base for anyone holding a hand. Provides hit,
// stand, show hand and returning cards to the discard pile.
// Holds a vector of hands so Player can split; Dealer always has exactly one.
// Abstract because showHand() is pure virtual (player and dealer display differently).
class Participant {
public:
    Participant();
    virtual ~Participant() = default;

    // Draws one card from the shoe into the given hand.
    void hit(Shoe& shoe, std::size_t handIndex = 0);

    // Marks the given hand as finished (no more actions).
    void stand(std::size_t handIndex = 0);

    virtual void showHand(std::ostream& out) const = 0;

    // Moves every card from every hand into the shoe's discard pile and resets
    // to a single empty hand. Virtual so Dealer can also re-hide its hole card.
    virtual void returnCards(Shoe& shoe);

    const Hand& hand(std::size_t handIndex = 0) const;
    std::size_t handCount() const;
    int cardCount() const;     // cards currently held, for the 312 conservation check

protected:
    std::vector<Hand> hands_;   // never empty
};

#endif
