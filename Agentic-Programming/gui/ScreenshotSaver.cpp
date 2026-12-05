#include "ScreenshotSaver.h"

#include <ctime>
#include <filesystem>
#include <system_error>
#include <utility>

#include "raylib.h"
#include "rlgl.h"

ScreenshotSaver::ScreenshotSaver(std::string folder) : folder_(std::move(folder)) {}

std::string ScreenshotSaver::save() {
    std::error_code ec;
    std::filesystem::create_directories(folder_, ec);   // error_code overload: never throws
    if (ec) return "Screenshot failed: cannot create " + folder_ + "/ folder";

    char stamp[32] = "screenshot";
    const std::time_t now = std::time(nullptr);
    if (const std::tm* lt = std::localtime(&now)) std::strftime(stamp, sizeof stamp, "%Y%m%d_%H%M%S", lt);
    const std::string path = folder_ + "/blackjack_" + std::string(stamp) + "_" + std::to_string(counter_++) + ".png";

    rlDrawRenderBatchActive();   // flush pending draws so the capture is complete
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
    return ok ? "Screenshot saved: " + path : "Screenshot failed: could not write " + path;
}
