#ifndef BLACKJACK_GUI_GUIGAME_H
#define BLACKJACK_GUI_GUIGAME_H

#include <optional>
#include <string>

#include "AutoPlayer.h"
#include "BlackjackTable.h"
#include "Button.h"
#include "ScreenshotSaver.h"
#include "TableView.h"

// GuiGame: owns the window loop. Turns clicks and keys into BlackjackTable actions
// (one action per frame, each button enabled from the model's can...() query) and
// paces the dealer's draws. Autoplay is delegated to AutoPlayer and screenshots to
// ScreenshotSaver. It contains no blackjack rules.
class GuiGame {
public:
    struct Options {
        std::optional<unsigned> seed;
        int autoplayRounds = 0;   // 0 = normal interactive play
    };

    explicit GuiGame(const Options& options);

    // Opens the window and runs until it is closed (or autoplay finishes).
    // Returns the process exit code: 0 = ok, 1 = autoplay invariant failure
    // (or the window could not be opened).
    int run();

private:
    void layoutButtons();
    void updateButtonStates();
    void handleInput();
    void paceDealer(float dt);
    void drawButtons() const;

    BlackjackTable table_;
    TableView view_;
    ScreenshotSaver screenshots_;
    std::optional<AutoPlayer> autoPlayer_;

    Button chip10_, chip25_, chip100_, chip500_, clear_, deal_;
    Button hit_, stand_, double_, split_;
    Button next_, playAgain_, quit_;

    float dealerTimer_ = 0.0f;
    float toastTime_ = 0.0f;
    std::string toast_;
    bool quitRequested_ = false;
};

#endif
