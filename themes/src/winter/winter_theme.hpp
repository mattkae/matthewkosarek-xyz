#ifndef WINTER_THEME_HPP
#define WINTER_THEME_HPP

#include "snowflake.h"
#include "../types.h"
#include "../theme.h"
#include "../renderer_2d.h"

struct WebglContext;

struct WinterTheme : public Theme {
public:
    WinterTheme(WebglContext*);
    ~WinterTheme();
	SnowflakeParticleRenderer spr;

	void load();
	void update(f32 dtSeconds);
	void render();
	void unload();

	void onPointerMove(f32 clientX, f32 clientY, bool isNewPointer);
private:
    Renderer2d renderer;
};

#endif
