#include "Participant.h"

Participant::Participant() : hands_(1) {}

bool Participant::hit(Shoe& shoe, std::size_t handIndex) {
    if (handIndex >= hands_.size()) return false;
    Hand& h = hands_[handIndex];
    // A finished hand (stood, doubled, split aces) or a bust hand never takes a card.
    // Checked before draw(), so a refused hit moves no card out of the shoe.
    if (h.isFinished() || h.isBust()) return false;
    h.add(shoe.draw());
    return true;
}

void Participant::stand(std::size_t handIndex) {
    hands_.at(handIndex).finish();
}

void Participant::returnCards(Shoe& shoe) {
    for (Hand& h : hands_) shoe.discard(h.releaseCards());
    hands_.assign(1, Hand{});
}

const Hand& Participant::hand(std::size_t handIndex) const { return hands_.at(handIndex); }

std::size_t Participant::handCount() const { return hands_.size(); }

int Participant::cardCount() const {
    int n = 0;
    for (const Hand& h : hands_) n += static_cast<int>(h.size());
    return n;
}
