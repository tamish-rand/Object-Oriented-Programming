#ifndef BLACKJACK_GUI_CARDRENDERER_H
#define BLACKJACK_GUI_CARDRENDERER_H

#include "raylib.h"

#include "Card.h"

// CardRenderer: draws one card, face up or face down, at a position.
// Knows nothing about rules or game state. Suit symbols are drawn with raylib
// primitives (circles + triangles) because the default font has no suit glyphs;
// this needs no font or image files, so nothing can be "missing" at runtime.
class CardRenderer {
public:
    static constexpr float kWidth = 96.0f;
    static constexpr float kHeight = 136.0f;

    void drawFaceUp(const Card& card, Vector2 topLeft) const;
    void drawFaceDown(Vector2 topLeft) const;

    // Draws a suit symbol of the given size centred on `center` (also used by the HUD).
    static void drawSuit(Suit suit, Vector2 center, float size, Color color);
    static Color suitColor(Suit suit);   // red for hearts/diamonds, black for clubs/spades

private:
    static void drawShadow(Rectangle r);
};

#endif
