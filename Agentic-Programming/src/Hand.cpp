#include "Hand.h"

#include <stdexcept>
#include <utility>

namespace {
// Hard sum (every ace = 1) and whether the hand contains at least one ace.
// Only one ace can ever usefully count as 11 (two would be 22), so the
// best total is hard + 10 when that does not exceed 21.
struct Sum { int hard; bool hasAce; };

Sum computeSum(const std::vector<Card>& cards) {
    Sum s{0, false};
    for (const Card& c : cards) {
        if (c.isAce()) { s.hard += 1; s.hasAce = true; }
        else           { s.hard += c.value(); }
    }
    return s;
}
}  // namespace

Hand::Hand(int bet) : bet_(bet) {}

void Hand::add(const Card& card) { cards_.push_back(card); }

int Hand::total() const {
    Sum s = computeSum(cards_);
    if (s.hasAce && s.hard + 10 <= 21) return s.hard + 10;
    return s.hard;
}

bool Hand::isSoft() const {
    Sum s = computeSum(cards_);
    return s.hasAce && s.hard + 10 <= 21;
}

bool Hand::isBust() const { return total() > 21; }

bool Hand::isBlackjack() const {
    return !fromSplit_ && cards_.size() == 2 && total() == 21;
}

bool Hand::canSplit() const {
    return cards_.size() == 2 && cards_[0].rank() == cards_[1].rank();
}

std::size_t Hand::size() const { return cards_.size(); }
bool Hand::empty() const { return cards_.empty(); }
const std::vector<Card>& Hand::cards() const { return cards_; }
const Card& Hand::card(std::size_t index) const { return cards_.at(index); }

int Hand::bet() const { return bet_; }
void Hand::setBet(int bet) { bet_ = bet; }

bool Hand::isFromSplit() const { return fromSplit_; }
bool Hand::isSplitAces() const { return splitAces_; }
void Hand::markFromSplit(bool splitAces) {
    fromSplit_ = true;
    splitAces_ = splitAces;
}

bool Hand::isDoubled() const { return doubled_; }
void Hand::markDoubled() { doubled_ = true; }

bool Hand::isFinished() const { return finished_; }
void Hand::finish() { finished_ = true; }

Card Hand::removeSecondCard() {
    if (cards_.size() != 2) throw std::logic_error("Hand::removeSecondCard needs exactly two cards");
    Card second = cards_.back();
    cards_.pop_back();
    return second;
}

std::vector<Card> Hand::releaseCards() {
    std::vector<Card> out = std::move(cards_);
    cards_.clear();
    bet_ = 0;
    fromSplit_ = splitAces_ = doubled_ = finished_ = false;
    return out;
}

std::string Hand::cardsString() const {
    std::string s;
    for (std::size_t i = 0; i < cards_.size(); ++i) {
        if (i) s += ' ';
        s += '[' + cards_[i].toString() + ']';
    }
    return s;
}

std::string Hand::totalString() const {
    if (isBlackjack()) return "Blackjack!";
    const int t = total();
    if (t > 21) return "bust " + std::to_string(t);
    if (isSoft()) return "soft " + std::to_string(t);
    return std::to_string(t);
}
