#include "Card.h"

Card::Card(Rank rank, Suit suit) : rank_(rank), suit_(suit) {}

Rank Card::rank() const { return rank_; }
Suit Card::suit() const { return suit_; }

int Card::value() const {
    if (rank_ == Rank::Ace) return 11;
    if (rank_ == Rank::Jack || rank_ == Rank::Queen || rank_ == Rank::King) return 10;
    return static_cast<int>(rank_);
}

bool Card::isAce() const { return rank_ == Rank::Ace; }

bool Card::isTenValue() const { return !isAce() && value() == 10; }

std::string Card::rankString() const {
    switch (rank_) {
        case Rank::Jack:  return "J";
        case Rank::Queen: return "Q";
        case Rank::King:  return "K";
        case Rank::Ace:   return "A";
        default:          return std::to_string(static_cast<int>(rank_));
    }
}

std::string Card::toString() const {
    char suitChar = 'S';
    switch (suit_) {
        case Suit::Clubs:    suitChar = 'C'; break;
        case Suit::Diamonds: suitChar = 'D'; break;
        case Suit::Hearts:   suitChar = 'H'; break;
        case Suit::Spades:   suitChar = 'S'; break;
    }
    return rankString() + suitChar;
}

bool Card::operator==(const Card& other) const {
    return rank_ == other.rank_ && suit_ == other.suit_;
}

bool Card::operator!=(const Card& other) const { return !(*this == other); }
