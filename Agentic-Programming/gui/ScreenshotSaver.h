#ifndef BLACKJACK_GUI_SCREENSHOTSAVER_H
#define BLACKJACK_GUI_SCREENSHOTSAVER_H

#include <string>

// ScreenshotSaver: saves the current frame as a PNG into a folder (created if
// missing). Never throws; returns a short message describing success or failure
// for the caller to show. Must be called between BeginDrawing() and EndDrawing(),
// after everything has been drawn.
class ScreenshotSaver {
public:
    explicit ScreenshotSaver(std::string folder = "images");
    std::string save();

private:
    std::string folder_;
    int counter_ = 0;
};

#endif
