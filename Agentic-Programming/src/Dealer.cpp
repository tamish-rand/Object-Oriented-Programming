#include "Dealer.h"

#include <iomanip>

const Card& Dealer::upCard() const { return hands_[0].card(0); }

std::string Dealer::upCardText() const {
    if (hands_[0].empty()) return "";
    const Card& up = hands_[0].card(0);
    return "showing " + (up.isAce() ? std::string("A") : std::to_string(up.value()));
}

bool Dealer::isHoleHidden() const { return holeHidden_; }

void Dealer::revealHole() { holeHidden_ = false; }

bool Dealer::peekForBlackjack() const {
    const Hand& h = hands_[0];
    if (h.size() != 2) return false;
    const Card& up = h.card(0);
    return (up.isAce() || up.isTenValue()) && h.isBlackjack();
}

bool Dealer::mustHit() const {
    // The one place the draw rule is written: soft 17 is >= 17, so the dealer stands on it.
    return !hands_[0].isFinished() && hands_[0].total() < kStandOn;
}

bool Dealer::drawStep(Shoe& shoe) {
    if (holeHidden_ || !mustHit()) return false;   // never draws before the hole card is shown
    return hit(shoe);
}

int Dealer::playTurn(Shoe& shoe) {
    revealHole();
    int drawn = 0;
    while (drawStep(shoe)) ++drawn;   // drawStep refuses once total >= 17, so the loop always ends
    stand();
    return drawn;
}

void Dealer::showHand(std::ostream& out) const {
    const Hand& h = hands_[0];
    out << "  Dealer : ";
    if (holeHidden_ && h.size() >= 2) {
        // Only the up card is shown; every card after the first is the hidden hole card.
        std::string shown = "[" + h.card(0).toString() + "] [?]";
        out << std::left << std::setw(28) << shown << "(" << upCardText() << ")\n";
    } else {
        out << std::left << std::setw(28) << h.cardsString() << "(" << h.totalString() << ")\n";
    }
}

void Dealer::returnCards(Shoe& shoe) {
    Participant::returnCards(shoe);
    holeHidden_ = true;
}
