#include "GuiGame.h"

#include <iostream>
#include <random>

#include "raylib.h"

namespace {
using State = BlackjackTable::State;

constexpr float kDealerDelay = 0.6f;   // seconds between dealer steps (flip, then each draw)
constexpr float kToastSeconds = 2.5f;
}  // namespace

GuiGame::GuiGame(const Options& options) : table_(options.seed), screenshots_("images") {
    if (options.autoplayRounds > 0) {
        autoPlayer_.emplace(options.autoplayRounds, options.seed ? *options.seed : std::random_device{}());
    }
    layoutButtons();
}

void GuiGame::layoutButtons() {
    const float y = TableView::kControlBarY + 24.0f;
    const float h = 60.0f;
    // Betting row: chips on the left, Clear / Deal on the right.
    chip10_ = Button({40, y - 8, 76, 76}, "+10", KEY_ONE, Color{225, 225, 225, 255}, true);
    chip25_ = Button({132, y - 8, 76, 76}, "+25", KEY_TWO, Color{40, 150, 75, 255}, true);
    chip100_ = Button({224, y - 8, 76, 76}, "+100", KEY_THREE, Color{45, 45, 50, 255}, true);
    chip500_ = Button({316, y - 8, 76, 76}, "+500", KEY_FOUR, Color{125, 60, 165, 255}, true);
    clear_ = Button({860, y, 160, h}, "Clear (C)", KEY_C, Color{200, 205, 210, 255});
    deal_ = Button({1040, y, 200, h}, "Deal (Enter)", KEY_ENTER);
    // Action row.
    const float w = 180.0f, gap = 20.0f;
    const float x0 = (TableView::kWidth - (4 * w + 3 * gap)) / 2.0f;
    hit_ = Button({x0, y, w, h}, "Hit (H)", KEY_H, Color{90, 185, 110, 255});
    stand_ = Button({x0 + (w + gap), y, w, h}, "Stand (S)", KEY_S, Color{220, 90, 90, 255});
    double_ = Button({x0 + 2 * (w + gap), y, w, h}, "Double (D)", KEY_D, Color{235, 200, 90, 255});
    split_ = Button({x0 + 3 * (w + gap), y, w, h}, "Split (P)", KEY_P, Color{110, 160, 230, 255});
    // Round over / game over.
    next_ = Button({(TableView::kWidth - 280) / 2.0f, y, 280, h}, "Next Round (Enter)", KEY_ENTER);
    playAgain_ = Button({TableView::kWidth / 2.0f - 230, 370, 210, 60}, "Play Again (Enter)", KEY_ENTER);
    quit_ = Button({TableView::kWidth / 2.0f + 20, 370, 210, 60}, "Quit (Q)", KEY_Q, Color{220, 90, 90, 255});
}

void GuiGame::updateButtonStates() {
    // Visibility depends on the phase; ENABLED always comes from the model's can...() query.
    const State st = table_.state();
    const bool betting = st == State::Betting;
    const bool acting = st == State::PlayerTurn || st == State::DealerTurn;

    for (Button* b : {&chip10_, &chip25_, &chip100_, &chip500_, &clear_, &deal_}) b->setVisible(betting);
    chip10_.setEnabled(table_.canAddChips(10));
    chip25_.setEnabled(table_.canAddChips(25));
    chip100_.setEnabled(table_.canAddChips(100));
    chip500_.setEnabled(table_.canAddChips(500));
    clear_.setEnabled(table_.canClearBet());
    deal_.setEnabled(table_.canDeal());   // disabled below 10

    // Action buttons stay visible (greyed) while the dealer plays.
    for (Button* b : {&hit_, &stand_, &double_, &split_}) b->setVisible(acting);
    hit_.setEnabled(table_.canHit());
    stand_.setEnabled(table_.canStand());
    double_.setEnabled(table_.canDoubleDown());
    split_.setEnabled(table_.canSplit());

    next_.setVisible(st == State::RoundOver);
    next_.setEnabled(table_.canNextRound());
    playAgain_.setVisible(st == State::GameOver);
    playAgain_.setEnabled(table_.canPlayAgain());
    quit_.setVisible(st == State::GameOver);
    quit_.setEnabled(st == State::GameOver);   // quitting is a window action, not a game rule
}

void GuiGame::handleInput() {
    // At most ONE action per frame, and only through a button whose enabled flag came
    // from the model's legality query this frame. The model re-checks anyway.
    if (chip10_.pressed()) table_.addChips(10);
    else if (chip25_.pressed()) table_.addChips(25);
    else if (chip100_.pressed()) table_.addChips(100);
    else if (chip500_.pressed()) table_.addChips(500);
    else if (clear_.pressed()) table_.clearBet();
    else if (deal_.pressed()) table_.deal();
    else if (hit_.pressed()) table_.hit();
    else if (stand_.pressed()) table_.stand();
    else if (double_.pressed()) table_.doubleDown();
    else if (split_.pressed()) table_.split();
    else if (next_.pressed()) table_.nextRound();
    else if (playAgain_.pressed()) table_.playAgain();
    else if (quit_.pressed()) quitRequested_ = true;
}

void GuiGame::paceDealer(float dt) {
    if (!table_.canDealerStep()) {
        dealerTimer_ = 0.0f;
        return;
    }
    dealerTimer_ += dt;
    const float delay = autoPlayer_ ? AutoPlayer::kDealerDelay : kDealerDelay;
    if (dealerTimer_ >= delay) {
        dealerTimer_ = 0.0f;
        table_.dealerStep();   // flip the hole card, then one card per step, then settle
    }
}

void GuiGame::drawButtons() const {
    for (const Button* b : {&chip10_, &chip25_, &chip100_, &chip500_, &clear_, &deal_, &hit_, &stand_,
                            &double_, &split_, &next_, &playAgain_, &quit_}) {
        b->draw();
    }
}

int GuiGame::run() {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(TableView::kWidth, TableView::kHeight, autoPlayer_ ? "Blackjack - autoplay" : "Blackjack");
    if (!IsWindowReady()) {
        std::cerr << "Could not open a window.\n";
        return 1;
    }
    SetTargetFPS(60);

    while (!WindowShouldClose() && !quitRequested_) {
        if (autoPlayer_ && (autoPlayer_->failed() || autoPlayer_->finished())) break;
        const float dt = GetFrameTime();
        const bool screenshotRequested = IsKeyPressed(KEY_F12);

        updateButtonStates();
        if (autoPlayer_) autoPlayer_->tick(table_, dt);   // human clicks are ignored in autoplay
        else handleInput();
        paceDealer(dt);
        updateButtonStates();   // reflect this frame's action in the drawing

        if (toastTime_ > 0.0f) toastTime_ -= dt;
        ViewExtras extras;
        if (autoPlayer_) {
            extras.autoplay = true;
            extras.autoplayTotal = autoPlayer_->totalRounds();
            const int current = autoPlayer_->roundsDone() + 1;
            extras.autoplayRound = current > extras.autoplayTotal ? extras.autoplayTotal : current;
        }
        extras.toast = toast_;
        extras.toastAlpha = toastTime_;

        BeginDrawing();
        ClearBackground(BLACK);
        view_.draw(table_, extras);
        drawButtons();
        if (screenshotRequested) {
            toast_ = screenshots_.save();   // captures this frame (before the toast appears)
            toastTime_ = kToastSeconds;
        }
        EndDrawing();

        if (autoPlayer_) autoPlayer_->checkInvariants(table_, view_);
    }
    CloseWindow();

    if (!autoPlayer_) return 0;
    std::cout << autoPlayer_->report(table_) << "\n";
    return autoPlayer_->exitCode();
}
