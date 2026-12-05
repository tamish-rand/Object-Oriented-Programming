#ifndef BLACKJACK_CARD_H
#define BLACKJACK_CARD_H

#include <string>

// Rank values 2..10 equal their pip value so value() is trivial for number cards.
enum class Rank { Two = 2, Three, Four, Five, Six, Seven, Eight, Nine, Ten,
                  Jack, Queen, King, Ace };

enum class Suit { Clubs, Diamonds, Hearts, Spades };

// Card: holds a rank and suit; knows its point value and how to print itself.
// Immutable after construction. In game code only Shoe constructs Cards
// (the constructor stays public so unit tests can build Hands directly).
class Card {
public:
    Card(Rank rank, Suit suit);

    Rank rank() const;
    Suit suit() const;

    // Blackjack point value: 2-10 = pip, J/Q/K = 10, Ace = 11 (Hand lowers it to 1 when needed).
    int value() const;
    bool isAce() const;
    bool isTenValue() const;   // 10, J, Q, K

    std::string rankString() const;   // "2".."10", "J", "Q", "K", "A"
    std::string toString() const;     // e.g. "AS", "10H", "QD"

    bool operator==(const Card& other) const;
    bool operator!=(const Card& other) const;

private:
    Rank rank_;
    Suit suit_;
};

#endif
