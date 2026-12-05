#include "Button.h"

#include <utility>

namespace {
Color shade(Color c, float f) {
    auto ch = [f](unsigned char x) {
        float y = static_cast<float>(x) * f;
        if (y > 255.0f) y = 255.0f;
        return static_cast<unsigned char>(y);
    };
    return Color{ch(c.r), ch(c.g), ch(c.b), c.a};
}

// Dark text on light buttons, white text on dark ones.
Color textColorFor(Color c) {
    const int lum = (c.r * 299 + c.g * 587 + c.b * 114) / 1000;
    return lum > 140 ? Color{30, 30, 30, 255} : RAYWHITE;
}
}  // namespace

Button::Button(Rectangle bounds, std::string label, int shortcutKey, Color baseColor, bool round)
    : bounds_(bounds), label_(std::move(label)), key_(shortcutKey), base_(baseColor), round_(round) {}

void Button::setEnabled(bool enabled) { enabled_ = enabled; }
bool Button::isEnabled() const { return enabled_; }
void Button::setVisible(bool visible) { visible_ = visible; }
bool Button::isVisible() const { return visible_; }
void Button::setLabel(const std::string& label) { label_ = label; }

bool Button::hovered() const {
    return visible_ && CheckCollisionPointRec(GetMousePosition(), bounds_);
}

bool Button::pressed() const {
    if (!visible_ || !enabled_) return false;
    if (hovered() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return true;
    return key_ != 0 && IsKeyPressed(key_);
}

void Button::draw() const {
    if (!visible_) return;
    const bool hot = enabled_ && hovered();
    Color fill = enabled_ ? (hot ? shade(base_, 1.15f) : base_) : Color{95, 105, 100, 255};
    Color text = enabled_ ? textColorFor(fill) : Color{150, 158, 152, 255};
    const int fontSize = round_ ? 18 : 24;
    const int tw = MeasureText(label_.c_str(), fontSize);

    if (round_) {
        const Vector2 c{bounds_.x + bounds_.width / 2, bounds_.y + bounds_.height / 2};
        const float r = bounds_.width / 2;
        DrawCircleV(Vector2{c.x + 3, c.y + 4}, r, Color{0, 0, 0, 90});
        DrawCircleV(c, r, fill);
        // Chip edge stripes.
        const Color stripe = enabled_ ? RAYWHITE : Color{130, 138, 132, 255};
        for (int i = 0; i < 8; ++i) {
            const float a = static_cast<float>(i) * 45.0f;
            DrawRing(c, r - 7, r - 1, a, a + 18.0f, 4, stripe);
        }
        DrawCircleV(c, r - 12, shade(fill, 0.85f));
        DrawCircleLinesV(c, r - 12, stripe);
        DrawText(label_.c_str(), static_cast<int>(c.x) - tw / 2, static_cast<int>(c.y) - fontSize / 2,
                 fontSize, enabled_ ? textColorFor(shade(fill, 0.85f)) : text);
        return;
    }

    DrawRectangleRounded(Rectangle{bounds_.x + 2, bounds_.y + 4, bounds_.width, bounds_.height}, 0.3f, 8,
                         Color{0, 0, 0, 80});
    DrawRectangleRounded(bounds_, 0.3f, 8, fill);
    DrawRectangleRoundedLines(bounds_, 0.3f, 8, enabled_ ? shade(fill, 0.6f) : Color{80, 88, 84, 255});
    DrawText(label_.c_str(), static_cast<int>(bounds_.x + (bounds_.width - static_cast<float>(tw)) / 2),
             static_cast<int>(bounds_.y + (bounds_.height - static_cast<float>(fontSize)) / 2), fontSize, text);
}
