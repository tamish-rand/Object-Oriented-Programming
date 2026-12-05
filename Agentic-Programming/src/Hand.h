#ifndef BLACKJACK_HAND_H
#define BLACKJACK_HAND_H

#include <cstddef>
#include <string>
#include <vector>

#include "Card.h"

// Hand: a set of cards plus its bet. Computes total, soft/hard, bust,
// blackjack and can-split. Also carries the per-hand state flags the rules
// need (came from a split, split aces, doubled, finished).
class Hand {
public:
    explicit Hand(int bet = 0);

    void add(const Card& card);

    int total() const;          // best total: aces count 11 unless that would bust
    bool isSoft() const;        // true if an ace is currently counted as 11
    bool isBust() const;        // total > 21
    bool isBlackjack() const;   // natural: first two cards A + 10-value, NOT from a split
    bool canSplit() const;      // exactly two cards of identical rank (K+K yes, K+Q no)

    std::size_t size() const;
    bool empty() const;
    const std::vector<Card>& cards() const;
    const Card& card(std::size_t index) const;

    int bet() const;
    void setBet(int bet);

    bool isFromSplit() const;
    bool isSplitAces() const;
    void markFromSplit(bool splitAces);

    bool isDoubled() const;
    void markDoubled();

    bool isFinished() const;
    void finish();

    // Removes and returns the second card (used by split). Hand must have 2 cards.
    Card removeSecondCard();

    // Hands all cards back to the caller (for the discard pile) and resets the hand.
    std::vector<Card> releaseCards();

    std::string cardsString() const;   // "[AS] [7D]"
    std::string totalString() const;   // "soft 18", "17", "Blackjack", "24 (bust)"

private:
    std::vector<Card> cards_;
    int bet_;
    bool fromSplit_ = false;
    bool splitAces_ = false;
    bool doubled_ = false;
    bool finished_ = false;
};

#endif
