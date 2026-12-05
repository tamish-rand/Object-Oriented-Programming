#ifndef BLACKJACK_SHOE_H
#define BLACKJACK_SHOE_H

#include <optional>
#include <random>
#include <vector>

#include "Card.h"

// Shoe: owns the 312 cards (draw pile + discard pile). Shuffles, deals,
// collects discards and reshuffles at 75% penetration. The only class in the
// game that creates Card objects; after construction cards are only ever
// MOVED between draw pile, hands and discard pile, never created or destroyed.
class Shoe {
public:
    static constexpr int kDecks = 6;
    static constexpr int kTotalCards = kDecks * 52;                  // 312
    static constexpr int kReshuffleAt = kTotalCards * 3 / 4;         // 234 cards dealt

    // seed given -> deterministic order (for tests); no seed -> std::random_device.
    explicit Shoe(std::optional<unsigned> seed = std::nullopt);

    // Removes and returns the top card. Throws std::logic_error if the draw
    // pile is empty (cannot happen in normal play, see developer_log.md).
    Card draw();

    // Takes ownership of cards coming back from a hand.
    void discard(std::vector<Card> cards);

    // True once at least 75% of the shoe has been dealt since the last shuffle.
    // Only meaningful between rounds (when no cards are in any hand).
    bool needsReshuffle() const;

    // Returns the discard pile to the draw pile and shuffles. Call only between rounds.
    void reshuffle();

    int drawPileSize() const;
    int discardPileSize() const;
    int totalCards() const;          // drawPile + discardPile (cards the shoe currently holds)
    int cardsDealtSinceShuffle() const;

    // TESTING HOOK: moves existing cards of the requested ranks from inside the
    // draw pile to the top, so ranks[0] is the next card drawn, ranks[1] the
    // one after, and so on. No card is created or destroyed. Returns false if
    // some rank could not be found (cards already moved stay on top).
    bool stackTop(const std::vector<Rank>& ranks);

private:
    void shuffleDrawPile();

    std::vector<Card> drawPile_;      // top of the shoe = back() of the vector
    std::vector<Card> discardPile_;
    std::mt19937 rng_;
};

#endif
