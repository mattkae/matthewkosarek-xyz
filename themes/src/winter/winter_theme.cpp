#include "winter_theme.hpp"
#include "../renderer_2d.h"
#include "../webgl_context.h"

static EM_BOOL onMouseMove(int eventType, const EmscriptenMouseEvent* mouseEvent, void* userData) {
    WinterTheme* theme = static_cast<WinterTheme*>(userData);
    theme->onPointerMove(static_cast<f32>(mouseEvent->clientX), static_cast<f32>(mouseEvent->clientY), false);
    return false; // Don't swallow the event
}

static EM_BOOL onTouch(int eventType, const EmscriptenTouchEvent* touchEvent, void* userData) {
    if (touchEvent->numTouches <= 0) {
        return false;
    }

    WinterTheme* theme = static_cast<WinterTheme*>(userData);
    const EmscriptenTouchPoint& touch = touchEvent->touches[0];
    theme->onPointerMove(static_cast<f32>(touch.clientX), static_cast<f32>(touch.clientY),
                         eventType == EMSCRIPTEN_EVENT_TOUCHSTART);
    return false; // Don't block scrolling
}

WinterTheme::WinterTheme(WebglContext* context)
{
    renderer.load(context);
    load();
}

WinterTheme::~WinterTheme()
{
    unload();
}

void WinterTheme::load() {
    renderer.clearColor = Vector4(200, 229, 239, 255).toNormalizedColor();
	SnowflakeLoadParameters lp;
	spr.load(lp, &renderer);

    // The canvas sits behind the page content, so listen on the document
    // rather than the canvas itself.
    emscripten_set_mousemove_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, this, false, onMouseMove);
    emscripten_set_touchstart_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, this, false, onTouch);
    emscripten_set_touchmove_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, this, false, onTouch);
}

void WinterTheme::onPointerMove(f32 clientX, f32 clientY, bool isNewPointer) {
    // The canvas covers the viewport and its projection has y pointing up.
    spr.setPointerPosition(clientX, renderer.context->height - clientY, isNewPointer);
}

void WinterTheme::update(f32 dtSeconds) {
	spr.update(dtSeconds);
}

void WinterTheme::render() {
    renderer.render();
	spr.render(&renderer);
}

void WinterTheme::unload()  {
    emscripten_set_mousemove_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr, false, nullptr);
    emscripten_set_touchstart_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr, false, nullptr);
    emscripten_set_touchmove_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr, false, nullptr);
	spr.unload();
}
