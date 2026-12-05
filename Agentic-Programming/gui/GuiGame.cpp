#include "GuiGame.h"

#include <ctime>
#include <filesystem>
#include <iostream>
#include <system_error>
#include <vector>

#include "raylib.h"
#include "rlgl.h"

namespace {
using State = BlackjackTable::State;

constexpr float kDealerDelay = 0.6f;        // seconds between dealer steps (flip, then each draw)
constexpr float kAutoDealerDelay = 0.10f;
constexpr float kAutoActionDelay = 0.05f;
constexpr float kAutoRoundOverDelay = 0.25f;
constexpr float kToastSeconds = 2.5f;

// Action indices used by autoplay (random legal moves + illegal-move probes).
enum Action { A_CHIP10, A_CHIP25, A_CHIP100, A_CHIP500, A_CLEAR, A_DEAL, A_HIT, A_STAND,
              A_DOUBLE, A_SPLIT, A_DEALER_STEP, A_NEXT_ROUND, A_PLAY_AGAIN, A_COUNT };

const char* kActionNames[A_COUNT] = {"+10", "+25", "+100", "+500", "clear", "deal", "hit", "stand",
                                     "double", "split", "dealerStep", "nextRound", "playAgain"};
}  // namespace

GuiGame::GuiGame(const Options& options)
    : options_(options),
      table_(options.seed),
      rng_(options.seed ? *options.seed : std::random_device{}()) {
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
    next_.setEnabled(st == State::RoundOver);
    playAgain_.setVisible(st == State::GameOver);
    playAgain_.setEnabled(st == State::GameOver);
    quit_.setVisible(st == State::GameOver);
    quit_.setEnabled(st == State::GameOver);
    // In autoplay the buttons still show what is legal, but run() never calls
    // handleInput(), so human clicks are ignored.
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
    if (table_.state() != State::DealerTurn) {
        dealerTimer_ = 0.0f;
        return;
    }
    dealerTimer_ += dt;
    const float delay = options_.autoplayRounds > 0 ? kAutoDealerDelay : kDealerDelay;
    if (dealerTimer_ >= delay) {
        dealerTimer_ = 0.0f;
        table_.dealerStep();   // flip the hole card, then one card per step, then settle
    }
}

GuiGame::Attempt GuiGame::attempt(int action) {
    Attempt r{false, false};
    switch (action) {
        case A_CHIP10:  r.legal = table_.canAddChips(10);  r.accepted = table_.addChips(10); break;
        case A_CHIP25:  r.legal = table_.canAddChips(25);  r.accepted = table_.addChips(25); break;
        case A_CHIP100: r.legal = table_.canAddChips(100); r.accepted = table_.addChips(100); break;
        case A_CHIP500: r.legal = table_.canAddChips(500); r.accepted = table_.addChips(500); break;
        case A_CLEAR:   r.legal = table_.canClearBet();    r.accepted = table_.clearBet(); break;
        case A_DEAL:    r.legal = table_.canDeal();        r.accepted = table_.deal(); break;
        case A_HIT:     r.legal = table_.canHit();         r.accepted = table_.hit(); break;
        case A_STAND:   r.legal = table_.canStand();       r.accepted = table_.stand(); break;
        case A_DOUBLE:  r.legal = table_.canDoubleDown();  r.accepted = table_.doubleDown(); break;
        case A_SPLIT:   r.legal = table_.canSplit();       r.accepted = table_.split(); break;
        case A_DEALER_STEP:
            r.legal = table_.state() == State::DealerTurn; r.accepted = table_.dealerStep(); break;
        case A_NEXT_ROUND:
            r.legal = table_.state() == State::RoundOver;  r.accepted = table_.nextRound(); break;
        case A_PLAY_AGAIN:
            r.legal = table_.state() == State::GameOver;   r.accepted = table_.playAgain(); break;
        default: break;
    }
    return r;
}

namespace {
// Same legality queries as attempt(), without performing the action.
bool legalNow(const BlackjackTable& t, int action) {
    switch (action) {
        case A_CHIP10:  return t.canAddChips(10);
        case A_CHIP25:  return t.canAddChips(25);
        case A_CHIP100: return t.canAddChips(100);
        case A_CHIP500: return t.canAddChips(500);
        case A_CLEAR:   return t.canClearBet();
        case A_DEAL:    return t.canDeal();
        case A_HIT:     return t.canHit();
        case A_STAND:   return t.canStand();
        case A_DOUBLE:  return t.canDoubleDown();
        case A_SPLIT:   return t.canSplit();
        case A_DEALER_STEP: return t.state() == State::DealerTurn;
        case A_NEXT_ROUND:  return t.state() == State::RoundOver;
        case A_PLAY_AGAIN:  return t.state() == State::GameOver;
        default: return false;
    }
}
}  // namespace

void GuiGame::autoplayTick(float dt) {
    autoTimer_ += dt;
    const State st = table_.state();
    const float delay = st == State::RoundOver ? kAutoRoundOverDelay : kAutoActionDelay;
    if (autoTimer_ < delay) return;
    autoTimer_ = 0.0f;

    std::uniform_real_distribution<float> coin(0.0f, 1.0f);

    // 1) Probe: pick any action; if it is illegal right now the model MUST refuse it.
    if (coin(rng_) < 0.3f) {
        std::uniform_int_distribution<int> any(0, A_COUNT - 1);
        const int a = any(rng_);
        if (!legalNow(table_, a)) {
            ++illegalProbes_;
            if (attempt(a).accepted) {
                fail(std::string("illegal action '") + kActionNames[a] + "' was accepted");
            }
            return;
        }
    }

    // 2) A random LEGAL action for the current state.
    switch (st) {
        case State::Betting: {
            if (table_.canDeal() && coin(rng_) < 0.4f) {
                if (!attempt(A_DEAL).accepted) fail("legal deal was refused");
                return;
            }
            std::vector<int> legal;
            for (int a : {A_CHIP10, A_CHIP25, A_CHIP100, A_CHIP500, A_CLEAR}) {
                if (legalNow(table_, a)) legal.push_back(a);
            }
            if (legal.empty()) {
                if (table_.canDeal()) attempt(A_DEAL);
                return;
            }
            std::uniform_int_distribution<std::size_t> pick(0, legal.size() - 1);
            if (!attempt(legal[pick(rng_)]).accepted) fail("legal betting action was refused");
            return;
        }
        case State::PlayerTurn: {
            std::vector<int> legal;
            for (int a : {A_HIT, A_STAND, A_DOUBLE, A_SPLIT}) {
                if (legalNow(table_, a)) legal.push_back(a);
            }
            if (legal.empty()) { fail("player turn with no legal action"); return; }
            std::uniform_int_distribution<std::size_t> pick(0, legal.size() - 1);
            const int a = legal[pick(rng_)];
            if (!attempt(a).accepted) fail(std::string("legal action '") + kActionNames[a] + "' was refused");
            return;
        }
        case State::DealerTurn:
            return;   // the dealer is paced by paceDealer()
        case State::RoundOver:
            ++roundsDone_;
            if (roundsDone_ >= options_.autoplayRounds) return;   // run() ends the loop
            table_.nextRound();
            return;
        case State::GameOver:
            table_.playAgain();
            return;
    }
}

void GuiGame::checkInvariants() {
    ++framesChecked_;
    if (table_.totalCardsAccounted() != Shoe::kTotalCards) {
        fail("card count is " + std::to_string(table_.totalCardsAccounted()) + ", expected 312");
    }
    if (table_.bankroll() < 0) fail("bankroll went negative: " + std::to_string(table_.bankroll()));
    const State st = table_.state();
    if (st == State::Betting || st == State::PlayerTurn) {
        if (table_.holeCardRevealed() && table_.dealer().cardCount() >= 2) {
            fail("model revealed the hole card during Betting/PlayerTurn");
        }
        if (view_.holeDrawnFaceUp()) fail("hole card was DRAWN face up during Betting/PlayerTurn");
    }
    if (view_.holeGuardTriggered()) fail("TableView had to suppress an early hole-card reveal");
}

void GuiGame::fail(const std::string& message) {
    if (failed_) return;
    failed_ = true;
    failure_ = message;
}

void GuiGame::showToast(const std::string& text) {
    toast_ = text;
    toastTime_ = kToastSeconds;
}

void GuiGame::saveScreenshot() {
    // Never throws: every failure becomes a toast message.
    std::error_code ec;
    std::filesystem::create_directories("images", ec);
    if (ec) {
        showToast("Screenshot failed: cannot create images/ folder");
        return;
    }
    static int counter = 0;
    char stamp[32] = "screenshot";
    const std::time_t now = std::time(nullptr);
    if (const std::tm* lt = std::localtime(&now)) std::strftime(stamp, sizeof stamp, "%Y%m%d_%H%M%S", lt);
    const std::string path = "images/blackjack_" + std::string(stamp) + "_" + std::to_string(counter++) + ".png";

    rlDrawRenderBatchActive();               // flush pending draws so the capture is complete
    // Read exactly the framebuffer size. LoadImageFromScreen() multiplies by the DPI
    // scale, which on a 125% Windows display reads past the 1280x720 framebuffer and
    // produces an offset image with black bands.
    const int w = GetRenderWidth();
    const int h = GetRenderHeight();
    Image img{};
    img.data = (w > 0 && h > 0) ? rlReadScreenPixels(w, h) : nullptr;   // already flipped upright
    img.width = w;
    img.height = h;
    img.mipmaps = 1;
    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    const bool ok = img.data != nullptr && ExportImage(img, path.c_str());
    if (img.data != nullptr) UnloadImage(img);
    showToast(ok ? "Screenshot saved: " + path : "Screenshot failed: could not write " + path);
}

int GuiGame::run() {
    const bool autoplay = options_.autoplayRounds > 0;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(TableView::kWidth, TableView::kHeight,
               autoplay ? "Blackjack - autoplay" : "Blackjack");
    if (!IsWindowReady()) {
        std::cerr << "Could not open a window.\n";
        return 1;
    }
    SetTargetFPS(60);

    while (!WindowShouldClose() && !quitRequested_ && !failed_) {
        const float dt = GetFrameTime();
        screenshotRequested_ = IsKeyPressed(KEY_F12);

        updateButtonStates();
        if (autoplay) {
            autoplayTick(dt);
            if (roundsDone_ >= options_.autoplayRounds) break;
        } else {
            handleInput();
        }
        paceDealer(dt);
        updateButtonStates();   // reflect this frame's action in the drawing

        if (toastTime_ > 0.0f) toastTime_ -= dt;
        ViewExtras extras;
        extras.autoplay = autoplay;
        extras.autoplayRound = roundsDone_ + 1 > options_.autoplayRounds ? options_.autoplayRounds : roundsDone_ + 1;
        extras.autoplayTotal = options_.autoplayRounds;
        extras.toast = toast_;
        extras.toastAlpha = toastTime_;

        BeginDrawing();
        ClearBackground(BLACK);
        view_.draw(table_, extras);
        for (const Button* b : {&chip10_, &chip25_, &chip100_, &chip500_, &clear_, &deal_, &hit_, &stand_,
                                &double_, &split_, &next_, &playAgain_, &quit_}) {
            b->draw();
        }
        if (screenshotRequested_) saveScreenshot();
        EndDrawing();

        if (autoplay) checkInvariants();
    }
    CloseWindow();

    if (!autoplay) return 0;
    if (failed_) {
        std::cout << "AUTOPLAY FAIL after " << roundsDone_ << " rounds: " << failure_ << "\n";
        return 1;
    }
    if (roundsDone_ < options_.autoplayRounds) {
        std::cout << "AUTOPLAY STOPPED: window closed after " << roundsDone_ << " of "
                  << options_.autoplayRounds << " rounds; no invariant failed (" << framesChecked_
                  << " frames checked).\n";
        return 0;
    }
    std::cout << "AUTOPLAY PASS: " << roundsDone_ << " rounds, " << framesChecked_
              << " frames checked, " << illegalProbes_ << " illegal actions probed and refused, "
              << "final bankroll " << table_.bankroll() << ", cards " << table_.totalCardsAccounted() << "/312.\n";
    return 0;
}
