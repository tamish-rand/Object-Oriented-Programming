#include "CardRenderer.h"

#include <string>

namespace {
const Color kCardRed = {200, 30, 45, 255};
const Color kCardBlack = {25, 25, 30, 255};
const Color kBackBlue = {28, 58, 140, 255};
const Color kBackLine = {70, 105, 200, 255};

// raylib only fills triangles with one winding order; drawing both orders makes the
// helper independent of vertex order (the back-facing copy is culled).
void fillTriangle(Vector2 a, Vector2 b, Vector2 c, Color col) {
    DrawTriangle(a, b, c, col);
    DrawTriangle(a, c, b, col);
}

Vector2 v(float x, float y) { return Vector2{x, y}; }
}  // namespace

Color CardRenderer::suitColor(Suit suit) {
    return (suit == Suit::Hearts || suit == Suit::Diamonds) ? kCardRed : kCardBlack;
}

void CardRenderer::drawSuit(Suit suit, Vector2 c, float s, Color col) {
    const float x = c.x, y = c.y;
    switch (suit) {
        case Suit::Hearts:
            DrawCircleV(v(x - s * 0.24f, y - s * 0.14f), s * 0.27f, col);
            DrawCircleV(v(x + s * 0.24f, y - s * 0.14f), s * 0.27f, col);
            fillTriangle(v(x - s * 0.50f, y - s * 0.06f), v(x + s * 0.50f, y - s * 0.06f),
                         v(x, y + s * 0.52f), col);
            break;
        case Suit::Diamonds:
            fillTriangle(v(x, y - s * 0.55f), v(x - s * 0.38f, y), v(x + s * 0.38f, y), col);
            fillTriangle(v(x, y + s * 0.55f), v(x - s * 0.38f, y), v(x + s * 0.38f, y), col);
            break;
        case Suit::Spades:
            DrawCircleV(v(x - s * 0.24f, y + s * 0.10f), s * 0.26f, col);
            DrawCircleV(v(x + s * 0.24f, y + s * 0.10f), s * 0.26f, col);
            fillTriangle(v(x - s * 0.49f, y + s * 0.04f), v(x + s * 0.49f, y + s * 0.04f),
                         v(x, y - s * 0.52f), col);
            fillTriangle(v(x, y + s * 0.10f), v(x - s * 0.18f, y + s * 0.55f),
                         v(x + s * 0.18f, y + s * 0.55f), col);
            break;
        case Suit::Clubs:
            DrawCircleV(v(x, y - s * 0.24f), s * 0.23f, col);
            DrawCircleV(v(x - s * 0.25f, y + s * 0.10f), s * 0.23f, col);
            DrawCircleV(v(x + s * 0.25f, y + s * 0.10f), s * 0.23f, col);
            DrawCircleV(v(x, y + s * 0.02f), s * 0.14f, col);
            fillTriangle(v(x, y + s * 0.05f), v(x - s * 0.18f, y + s * 0.55f),
                         v(x + s * 0.18f, y + s * 0.55f), col);
            break;
    }
}

void CardRenderer::drawShadow(Rectangle r) {
    DrawRectangleRounded(Rectangle{r.x + 4, r.y + 5, r.width, r.height}, 0.12f, 8, Color{0, 0, 0, 90});
}

void CardRenderer::drawFaceUp(const Card& card, Vector2 p) const {
    const Rectangle r{p.x, p.y, kWidth, kHeight};
    drawShadow(r);
    DrawRectangleRounded(r, 0.12f, 8, RAYWHITE);
    DrawRectangleRoundedLines(r, 0.12f, 8, Color{150, 150, 150, 255});

    const Color col = suitColor(card.suit());
    const std::string rank = card.rankString();
    const int fontSize = 28;
    // Top-left corner: rank with a small suit under it.
    DrawText(rank.c_str(), static_cast<int>(p.x) + 8, static_cast<int>(p.y) + 6, fontSize, col);
    drawSuit(card.suit(), v(p.x + 18, p.y + 48), 18, col);
    // Bottom-right corner (same orientation, for readability when fanned).
    const int w = MeasureText(rank.c_str(), fontSize);
    DrawText(rank.c_str(), static_cast<int>(p.x + kWidth) - 8 - w,
             static_cast<int>(p.y + kHeight) - 6 - fontSize, fontSize, col);
    // Big centre pip.
    drawSuit(card.suit(), v(p.x + kWidth * 0.58f, p.y + kHeight * 0.55f), 46, col);
}

void CardRenderer::drawFaceDown(Vector2 p) const {
    const Rectangle r{p.x, p.y, kWidth, kHeight};
    drawShadow(r);
    DrawRectangleRounded(r, 0.12f, 8, RAYWHITE);
    const Rectangle inner{p.x + 6, p.y + 6, kWidth - 12, kHeight - 12};
    DrawRectangleRounded(inner, 0.10f, 8, kBackBlue);
    // Diamond lattice pattern, clipped to the inner rectangle.
    BeginScissorMode(static_cast<int>(inner.x), static_cast<int>(inner.y),
                     static_cast<int>(inner.width), static_cast<int>(inner.height));
    for (float d = -kHeight; d < kWidth + kHeight; d += 14.0f) {
        DrawLineEx(v(inner.x + d, inner.y), v(inner.x + d - kHeight, inner.y + kHeight), 2.0f, kBackLine);
        DrawLineEx(v(inner.x + d - kHeight, inner.y), v(inner.x + d, inner.y + kHeight), 2.0f, kBackLine);
    }
    EndScissorMode();
    DrawRectangleRoundedLines(inner, 0.10f, 8, Color{220, 220, 235, 255});
}
