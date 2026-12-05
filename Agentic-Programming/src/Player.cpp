#include "Player.h"

#include <iomanip>
#include <utility>

Player::Player(int startingBankroll) : bankroll_(startingBankroll) {}

int Player::bankroll() const { return bankroll_; }

bool Player::placeBet(int amount) {
    if (amount <= 0 || amount > bankroll_) return false;
    if (!hands_[0].empty() || hands_.size() != 1) return false;   // bet only before the deal
    bankroll_ -= amount;
    hands_[0].setBet(amount);
    return true;
}

bool Player::canDoubleDown(std::size_t handIndex) const {
    if (handIndex >= hands_.size()) return false;
    const Hand& h = hands_[handIndex];
    return h.size() == 2            // first two cards only (also true for a fresh split hand)
        && !h.isFinished()
        && !h.isSplitAces()         // no double on split aces
        && bankroll_ >= h.bet();    // must be able to cover the extra bet
}

bool Player::doubleDown(Shoe& shoe, std::size_t handIndex) {
    if (!canDoubleDown(handIndex)) return false;
    Hand& h = hands_[handIndex];
    bankroll_ -= h.bet();
    h.setBet(h.bet() * 2);
    h.markDoubled();
    h.add(shoe.draw());   // exactly one card
    h.finish();           // then stands
    return true;
}

bool Player::canSplit(std::size_t handIndex) const {
    if (handIndex >= hands_.size()) return false;
    const Hand& h = hands_[handIndex];
    return !splitUsed_
        && hands_.size() == 1
        && !h.isFinished()
        && h.canSplit()
        && bankroll_ >= h.bet();
}

bool Player::split(Shoe& shoe, std::size_t handIndex) {
    if (!canSplit(handIndex)) return false;
    splitUsed_ = true;

    const int bet = hands_[handIndex].bet();
    bankroll_ -= bet;

    const bool aces = hands_[handIndex].card(0).isAce();
    Hand second(bet);
    second.add(hands_[handIndex].removeSecondCard());   // card moves, never copied into existence
    second.markFromSplit(aces);
    hands_[handIndex].markFromSplit(aces);
    hands_.push_back(std::move(second));                 // may reallocate: re-index below

    // Each split hand immediately receives its second card: hand 1 first, then hand 2.
    hands_[0].add(shoe.draw());
    hands_[1].add(shoe.draw());

    if (aces) {   // split aces: exactly one card each, no further action
        hands_[0].finish();
        hands_[1].finish();
    }
    return true;
}

void Player::collect(int chips) {
    if (chips > 0) bankroll_ += chips;
}

void Player::showHand(std::ostream& out) const {
    if (hands_.size() == 1) {
        const Hand& h = hands_[0];
        out << "  You    : " << std::left << std::setw(28) << h.cardsString()
            << "(" << h.totalString() << ")   bet " << h.bet()
            << (h.isDoubled() ? " (doubled)" : "") << "\n";
        return;
    }
    for (std::size_t i = 0; i < hands_.size(); ++i) {
        const Hand& h = hands_[i];
        out << (i == 0 ? "  You    : " : "           ")
            << "Hand " << (i + 1) << ": " << std::left << std::setw(20) << h.cardsString()
            << "(" << h.totalString() << ")   bet " << h.bet()
            << (h.isDoubled() ? " (doubled)" : "") << "\n";
    }
}

void Player::returnCards(Shoe& shoe) {
    Participant::returnCards(shoe);
    splitUsed_ = false;
}

bool Player::hasSplit() const { return splitUsed_; }

bool Player::allHandsBust() const {
    for (const Hand& h : hands_) {
        if (!h.isBust()) return false;
    }
    return true;
}
