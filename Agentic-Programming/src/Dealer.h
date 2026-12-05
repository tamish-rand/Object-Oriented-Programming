#ifndef BLACKJACK_DEALER_H
#define BLACKJACK_DEALER_H

#include <string>

#include "Participant.h"

// Dealer: automated participant. Keeps the hole card (second card) hidden
// until revealHole() is called; draws to 17 and stands on all 17s
// (including soft 17). Has no betting abilities (does not implement Bettor).
class Dealer : public Participant {
public:
    static constexpr int kStandOn = 17;

    Dealer() = default;

    const Card& upCard() const;     // first card dealt to the dealer (face up)
    // Text shown while the hole card is hidden, e.g. "showing 10" / "showing A".
    // Shared by the console showHand() and the GUI so the wording lives in one place.
    std::string upCardText() const;
    bool isHoleHidden() const;
    void revealHole();

    // Silent peek: true only if the up card is an Ace or 10-value AND the
    // dealer holds blackjack. Does not reveal anything by itself.
    bool peekForBlackjack() const;

    // True while the dealer's rule requires another card (total < 17, hand open).
    bool mustHit() const;

    // One paced step of the dealer's draw (used by the GUI): draws exactly one
    // card if the hole card is already revealed and mustHit(); otherwise draws
    // nothing and returns false.
    bool drawStep(Shoe& shoe);

    // Reveals the hole card, then hits until total >= 17. Returns the number
    // of cards drawn. Game decides whether to call this at all (it is skipped
    // when every player hand has busted).
    int playTurn(Shoe& shoe);

    void showHand(std::ostream& out) const override;
    void returnCards(Shoe& shoe) override;   // also re-hides the hole for next round

private:
    bool holeHidden_ = true;
};

#endif
