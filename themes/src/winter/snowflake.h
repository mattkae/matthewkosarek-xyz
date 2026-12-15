#ifndef SNOWFLAKE_H
#define SNOWFLAKE_H

#include "../types.h"
#include "../mathlib.h"
#include "../list.h"

struct Renderer2d;
struct Vertex2D;

struct SnowflakeLoadParameters {
	i32 numSnowflakes = 480;
};

struct SnowflakeInstanceData {
	Vector2 position;
	f32 rotation;
	f32 scale;
	f32 seed;
};

struct SnowflakeUpdateData {
	Vector2 velocity;
	Vector2 pushVelocity;   // Velocity imparted by the pointer; decays over time
	Vector2 position;
    f32 rotateVelocity = 0.f;
	f32 rotation = 0;
    f32 scale;
	f32 seed;
};

struct SnowflakeParticleRenderer {
	f32 xMax = 0;
	f32 yMax = 0;
	i32 numSnowflakes = 0;
	SnowflakeUpdateData* updateData;

	struct {
		bool hasPosition = false;   // True once we have received a pointer event
		bool hasPrevPosition = false;
		Vector2 position;           // Latest position reported by the pointer
		Vector2 prevPosition;       // Position at the previous update
		Vector2 velocity;           // Smoothed pointer velocity in pixels/second
	} pointer;

	u32 vao;
	u32 quadVbo;           // Base quad geometry
	u32 instanceVbo;       // Instance data (position, rotation, scale, seed)
	u32 shader;            // Custom snowflake shader
	Mat4x4 model;

	struct {
		i32 position;
		i32 instancePos;
		i32 instanceRot;
		i32 instanceScale;
		i32 instanceSeed;
	} attributes;

	struct {
		i32 projection;
		i32 model;
	} uniforms;

	void load(SnowflakeLoadParameters params, Renderer2d* renderer);
	void update(f32 dtSeconds);
	void updatePointer(f32 dtSeconds);
	void setPointerPosition(f32 x, f32 y, bool reset = false);
	void render(Renderer2d* renderer);
	void unload();
};

#endif
