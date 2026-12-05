#ifndef BLACKJACK_GUI_GUIGAME_H
#define BLACKJACK_GUI_GUIGAME_H

#include <optional>
#include <random>
#include <string>

#include "BlackjackTable.h"
#include "Button.h"
#include "TableView.h"

// GuiGame: owns the window loop. Turns clicks and keys into BlackjackTable
// actions (one action per frame, each guarded by the model's legality query),
// paces the dealer's draws, takes F12 screenshots and runs --autoplay.
// It contains no blackjack rules: every decision is delegated to BlackjackTable.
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
    void handleInput();            // human: buttons + shortcuts
    void autoplayTick(float dt);   // random legal (and probed illegal) actions
    void paceDealer(float dt);
    void checkInvariants();        // autoplay: every frame
    void fail(const std::string& message);
    void saveScreenshot();
    void showToast(const std::string& text);

    // Autoplay helpers: perform action `a` (index into the action list); returns
    // whether it was legal beforehand and whether the model accepted it.
    struct Attempt { bool legal; bool accepted; };
    Attempt attempt(int action);

    Options options_;
    BlackjackTable table_;
    TableView view_;
    std::mt19937 rng_;

    Button chip10_, chip25_, chip100_, chip500_, clear_, deal_;
    Button hit_, stand_, double_, split_;
    Button next_, playAgain_, quit_;

    float dealerTimer_ = 0.0f;
    float autoTimer_ = 0.0f;
    float toastTime_ = 0.0f;
    std::string toast_;
    bool quitRequested_ = false;
    bool screenshotRequested_ = false;

    // autoplay bookkeeping
    int roundsDone_ = 0;
    long long framesChecked_ = 0;
    int illegalProbes_ = 0;
    bool failed_ = false;
    std::string failure_;
};

#endif
