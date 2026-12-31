#include "ui_fonts.h"
#include "ui_fonts_data.h"

namespace {

struct SmoothFont {
    lgfx::PointerWrapper data;
    lgfx::VLWfont font;
    bool loaded = false;

    void load(const uint8_t* src, uint32_t len) {
        if (!loaded) {
            data.set(src, len);
            loaded = font.loadFont(&data);
        }
    }
    // Falls back to a built-in font if the glyph tables could not be allocated
    const lgfx::IFont* get(const lgfx::IFont* fallback) const { return loaded ? &font : fallback; }
};

SmoothFont s_tiny, s_small, s_label, s_medium, s_big;

} // namespace

namespace UiFonts {

void begin() {
    s_tiny.load(ROBOTO_10, sizeof(ROBOTO_10));
    s_small.load(ROBOTO_13, sizeof(ROBOTO_13));
    s_label.load(ROBOTO_14, sizeof(ROBOTO_14));
    s_medium.load(ROBOTO_16, sizeof(ROBOTO_16));
    s_big.load(ROBOTO_26, sizeof(ROBOTO_26));
}

const lgfx::IFont* tiny()   { return s_tiny.get(&fonts::Font0); }
const lgfx::IFont* small()  { return s_small.get(&fonts::Font2); }
const lgfx::IFont* label()  { return s_label.get(&fonts::Font2); }
const lgfx::IFont* medium() { return s_medium.get(&fonts::Font2); }
const lgfx::IFont* big()    { return s_big.get(&fonts::Font4); }

} // namespace UiFonts
