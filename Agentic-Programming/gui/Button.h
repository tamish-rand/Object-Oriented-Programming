#ifndef BLACKJACK_GUI_BUTTON_H
#define BLACKJACK_GUI_BUTTON_H

#include <string>

#include "raylib.h"

// Button: a clickable rectangle with a label, hover and disabled looks, and an
// optional keyboard shortcut. It knows nothing about the game: the owner sets
// `enabled` every frame from the model's legality queries, and a disabled
// button never reports a click (mouse or key).
class Button {
public:
    Button() = default;
    Button(Rectangle bounds, std::string label, int shortcutKey = 0,
           Color baseColor = Color{235, 200, 90, 255}, bool round = false);

    void setEnabled(bool enabled);
    bool isEnabled() const;
    void setVisible(bool visible);
    bool isVisible() const;
    void setLabel(const std::string& label);

    // True once on the frame the button is clicked or its shortcut key is pressed,
    // and only if it is visible and enabled.
    bool pressed() const;
    bool hovered() const;

    void draw() const;

private:
    Rectangle bounds_{0, 0, 0, 0};
    std::string label_;
    int key_ = 0;          // raylib KeyboardKey, 0 = none
    Color base_{235, 200, 90, 255};
    bool round_ = false;   // drawn as a casino chip
    bool enabled_ = true;
    bool visible_ = true;
};

#endif
