#include "Shoe.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {
unsigned makeSeed(std::optional<unsigned> seed) {
    if (seed) return *seed;
    std::random_device rd;
    return rd();
}
}  // namespace

Shoe::Shoe(std::optional<unsigned> seed) : rng_(makeSeed(seed)) {
    drawPile_.reserve(kTotalCards);
    discardPile_.reserve(kTotalCards);
    const Suit suits[] = {Suit::Clubs, Suit::Diamonds, Suit::Hearts, Suit::Spades};
    for (int deck = 0; deck < kDecks; ++deck) {
        for (Suit s : suits) {
            for (int r = static_cast<int>(Rank::Two); r <= static_cast<int>(Rank::Ace); ++r) {
                drawPile_.emplace_back(static_cast<Rank>(r), s);
            }
        }
    }
    shuffleDrawPile();
}

Card Shoe::draw() {
    if (drawPile_.empty()) {
        throw std::logic_error("Shoe::draw on an empty draw pile (shoe ran out mid-round)");
    }
    Card top = drawPile_.back();
    drawPile_.pop_back();
    return top;
}

void Shoe::discard(std::vector<Card> cards) {
    for (Card& c : cards) discardPile_.push_back(std::move(c));
}

bool Shoe::needsReshuffle() const {
    return cardsDealtSinceShuffle() >= kReshuffleAt;
}

void Shoe::reshuffle() {
    for (Card& c : discardPile_) drawPile_.push_back(std::move(c));
    discardPile_.clear();
    shuffleDrawPile();
}

int Shoe::drawPileSize() const { return static_cast<int>(drawPile_.size()); }
int Shoe::discardPileSize() const { return static_cast<int>(discardPile_.size()); }
int Shoe::totalCards() const { return drawPileSize() + discardPileSize(); }
int Shoe::cardsDealtSinceShuffle() const { return kTotalCards - drawPileSize(); }

bool Shoe::stackTop(const std::vector<Rank>& ranks) {
    // Work from the last requested rank to the first; each found card is moved
    // to the back (top). The final move is ranks[0], so it ends up on top.
    // Cards already placed are excluded from the search via `placed`.
    std::size_t placed = 0;
    for (auto it = ranks.rbegin(); it != ranks.rend(); ++it) {
        const std::size_t searchEnd = drawPile_.size() - placed;
        auto found = std::find_if(drawPile_.begin(), drawPile_.begin() + static_cast<std::ptrdiff_t>(searchEnd),
                                  [&](const Card& c) { return c.rank() == *it; });
        if (found == drawPile_.begin() + static_cast<std::ptrdiff_t>(searchEnd)) return false;
        Card moved = *found;
        drawPile_.erase(found);
        drawPile_.push_back(moved);
        ++placed;
    }
    return true;
}

void Shoe::shuffleDrawPile() {
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);
}
