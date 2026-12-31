#pragma once

#include <M5Unified.h>

// Single anti-aliased typeface (Roboto, incl. all DE/ES accented letters) for the whole display UI.
// Chinese text uses efontCN via fontSmall()/fontMed() in ui_manager.cpp.
namespace UiFonts {

void begin(); // Call once before the first text is drawn (main loop task only)

const lgfx::IFont* tiny();   // 10 px: badges, captions
const lgfx::IFont* small();  // 13 px: body text
const lgfx::IFont* label();  // 14 px: values, keyboard
const lgfx::IFont* medium(); // 16 px: titles, buttons
const lgfx::IFont* big();    // 26 px: large numbers

} // namespace UiFonts
