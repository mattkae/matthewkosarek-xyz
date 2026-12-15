#include "snowflake.h"
#include "../renderer_2d.h"
#include "../mathlib.h"
#include "../list.h"
#include "../shader.h"
#include "../shaders/snowflake_vert.h"
#include "../shaders/snowflake_frag.h"
#include <cmath>
#include <cstdio>

/*

  What else to do?

  - Windstream that blows a certain selection of snowflakes in a loop-dee-loop pattern
  - Snowflakes that land on the ground and melt
  - Snowflakes that spin along the Y-axis for a three dimensional effect

 */

const Vector2 SCALE_RANGE = Vector2(16.f, 48.f);
const Vector2 VELOCITY_RANGE_X = Vector2(-10.f, 10.f);
const Vector2 VELOCITY_RANGE_Y = Vector2(-100.f, -85.f);
const Vector2 ROTATION_VELOCITY_RANGE = Vector2(-PI / 8.f, PI / 8.f);
const f32 GRAVITY = 5.f;

// Pointer interaction
const f32 POINTER_RADIUS = 120.f;               // Flakes within this many pixels of the pointer get pushed
const f32 POINTER_PUSH_STRENGTH = 12.f;         // How quickly a flake picks up the pointer's velocity (1/s)
const f32 POINTER_VELOCITY_SMOOTHING = 20.f;    // Smoothing rate for the pointer velocity (1/s)
const f32 POINTER_MAX_SPEED = 2500.f;           // Clamp on pointer speed (px/s), guards against jumps
const f32 POINTER_MIN_SPEED = 5.f;              // Below this speed (px/s) the pointer does not push
const f32 PUSH_DECAY = 1.5f;                    // Rate at which pushed flakes return to their natural fall (1/s)

inline void initFlake(SnowflakeParticleRenderer* renderer, SnowflakeUpdateData* ud) {
    ud->scale = randomFloatBetween(SCALE_RANGE.x, SCALE_RANGE.y);
    ud->seed = randomFloatBetween(0.f, 1000.f);

	// Scale velocity based on star size - larger stars fall faster
	f32 sizeRatio = (ud->scale - SCALE_RANGE.x) / (SCALE_RANGE.y - SCALE_RANGE.x);
	f32 velocityY = VELOCITY_RANGE_Y.x + (VELOCITY_RANGE_Y.y - VELOCITY_RANGE_Y.x) * (0.5f + sizeRatio * 0.5f);

	ud->velocity = Vector2(randomFloatBetween(VELOCITY_RANGE_X.x, VELOCITY_RANGE_X.y), velocityY);
	ud->pushVelocity = Vector2();
	ud->position = Vector2(randomFloatBetween(0, renderer->xMax), randomFloatBetween(renderer->yMax, 4 * renderer->yMax));
    ud->rotateVelocity = randomFloatBetween(ROTATION_VELOCITY_RANGE.x, ROTATION_VELOCITY_RANGE.y);
    ud->rotation = 0.f;
}

void SnowflakeParticleRenderer::load(SnowflakeLoadParameters params, Renderer2d* renderer) {
	numSnowflakes = params.numSnowflakes;
	updateData = new SnowflakeUpdateData[params.numSnowflakes];

	xMax = static_cast<f32>(renderer->context->width);
    yMax = static_cast<f32>(renderer->context->height);

	// Initialize each snowflake
	for (i32 s = 0; s < numSnowflakes; s++) {
		auto ud = &updateData[s];
	    initFlake(this, ud);
	}

	// Load custom snowflake shader
	shader = loadShader(shader_snowflake_vert, shader_snowflake_frag);
	useShader(shader);

	// Get attribute and uniform locations
	attributes.position = getShaderAttribute(shader, "position");
	attributes.instancePos = getShaderAttribute(shader, "instancePos");
	attributes.instanceRot = getShaderAttribute(shader, "instanceRot");
	attributes.instanceScale = getShaderAttribute(shader, "instanceScale");
	attributes.instanceSeed = getShaderAttribute(shader, "instanceSeed");
	uniforms.projection = getShaderUniform(shader, "projection");
	uniforms.model = getShaderUniform(shader, "model");

	// Create base quad geometry (just a square from -1 to 1)
	Vector2 quadVertices[] = {
		Vector2(-1.0f, -1.0f),
		Vector2( 1.0f, -1.0f),
		Vector2( 1.0f,  1.0f),
		Vector2(-1.0f, -1.0f),
		Vector2( 1.0f,  1.0f),
		Vector2(-1.0f,  1.0f)
	};

	// Setup VAO
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

	// Create and setup quad VBO (static geometry)
    glGenBuffers(1, &quadVbo);
    glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(attributes.position);
    glVertexAttribPointer(attributes.position, 2, GL_FLOAT, GL_FALSE, sizeof(Vector2), (GLvoid*)0);

	// Create instance VBO (dynamic data)
	glGenBuffers(1, &instanceVbo);
	glBindBuffer(GL_ARRAY_BUFFER, instanceVbo);
	glBufferData(GL_ARRAY_BUFFER, numSnowflakes * sizeof(SnowflakeInstanceData), NULL, GL_DYNAMIC_DRAW);

	// Setup instance attributes
	glEnableVertexAttribArray(attributes.instancePos);
	glVertexAttribPointer(attributes.instancePos, 2, GL_FLOAT, GL_FALSE, sizeof(SnowflakeInstanceData), (GLvoid*)offsetof(SnowflakeInstanceData, position));
	glVertexAttribDivisor(attributes.instancePos, 1);

	glEnableVertexAttribArray(attributes.instanceRot);
	glVertexAttribPointer(attributes.instanceRot, 1, GL_FLOAT, GL_FALSE, sizeof(SnowflakeInstanceData), (GLvoid*)offsetof(SnowflakeInstanceData, rotation));
	glVertexAttribDivisor(attributes.instanceRot, 1);

	glEnableVertexAttribArray(attributes.instanceScale);
	glVertexAttribPointer(attributes.instanceScale, 1, GL_FLOAT, GL_FALSE, sizeof(SnowflakeInstanceData), (GLvoid*)offsetof(SnowflakeInstanceData, scale));
	glVertexAttribDivisor(attributes.instanceScale, 1);

	glEnableVertexAttribArray(attributes.instanceSeed);
	glVertexAttribPointer(attributes.instanceSeed, 1, GL_FLOAT, GL_FALSE, sizeof(SnowflakeInstanceData), (GLvoid*)offsetof(SnowflakeInstanceData, seed));
	glVertexAttribDivisor(attributes.instanceSeed, 1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

inline void resetFlake(SnowflakeParticleRenderer* renderer, SnowflakeUpdateData* ud) {
    ud->position.y = 2 * renderer->yMax;

	// Scale velocity based on star size - larger stars fall faster
	f32 sizeRatio = (ud->scale - SCALE_RANGE.x) / (SCALE_RANGE.y - SCALE_RANGE.x);
	f32 velocityY = VELOCITY_RANGE_Y.x + (VELOCITY_RANGE_Y.y - VELOCITY_RANGE_Y.x) * (0.5f + sizeRatio * 0.5f);

    ud->velocity = Vector2(randomFloatBetween(VELOCITY_RANGE_X.x, VELOCITY_RANGE_X.y), velocityY);
    ud->pushVelocity = Vector2();
    ud->rotation = 0;
}

/**
   Push the flake along the direction the pointer is moving. The flake's push
   velocity is pulled towards the pointer's velocity, scaled by how close the
   flake is to the pointer. Only the component along the pointer's direction
   is ever increased, so a pointer never slows down a flake.
 */
inline void pushFlake(SnowflakeParticleRenderer* renderer, SnowflakeUpdateData* ud, f32 dtSeconds) {
    Vector2 pointerVelocity = renderer->pointer.velocity;
    f32 pointerSpeed = pointerVelocity.length();
    if (pointerSpeed < POINTER_MIN_SPEED) {
        return;
    }

    Vector2 toFlake = ud->position - renderer->pointer.position;
    f32 radius = POINTER_RADIUS + ud->scale * 0.5f;
    f32 distance = toFlake.length();
    if (distance >= radius) {
        return;
    }

    f32 falloff = 1.f - distance / radius;
    falloff *= falloff;

    Vector2 direction = pointerVelocity / pointerSpeed;
    f32 alongSpeed = ud->pushVelocity.dot(direction);
    if (alongSpeed >= pointerSpeed) {
        return;
    }

    f32 t = POINTER_PUSH_STRENGTH * falloff * dtSeconds;
    if (t > 1.f) t = 1.f;
    ud->pushVelocity += direction * ((pointerSpeed - alongSpeed) * t);
}

inline void updateFlake(SnowflakeParticleRenderer* renderer, SnowflakeUpdateData* ud, i32 s, f32 dtSeconds) {
    ud->velocity = ud->velocity + Vector2(0, -(GRAVITY * dtSeconds));

    if (renderer->pointer.hasPosition) {
        pushFlake(renderer, ud, dtSeconds);
    }
    ud->pushVelocity = ud->pushVelocity * expf(-PUSH_DECAY * dtSeconds);

	ud->position += (ud->velocity + ud->pushVelocity) * dtSeconds;
    ud->rotation += ud->rotateVelocity * dtSeconds;

    // Wrap flakes that get pushed off the sides of the screen
    if (ud->position.x < -ud->scale) {
        ud->position.x += renderer->xMax + 2.f * ud->scale;
    } else if (ud->position.x > renderer->xMax + ud->scale) {
        ud->position.x -= renderer->xMax + 2.f * ud->scale;
    }

    if (ud->position.y <= -ud->scale) {
        resetFlake(renderer, ud);
    }
}

void SnowflakeParticleRenderer::setPointerPosition(f32 x, f32 y, bool reset) {
    pointer.position = Vector2(x, y);
    pointer.hasPosition = true;
    if (reset) {
        // A new pointer (e.g. a fresh touch) should not register as movement
        // from wherever the last one was.
        pointer.hasPrevPosition = false;
        pointer.velocity = Vector2();
    }
}

void SnowflakeParticleRenderer::updatePointer(f32 dtSeconds) {
    if (!pointer.hasPosition) {
        return;
    }

    Vector2 rawVelocity;
    if (pointer.hasPrevPosition) {
        rawVelocity = (pointer.position - pointer.prevPosition) / dtSeconds;
    }
    pointer.prevPosition = pointer.position;
    pointer.hasPrevPosition = true;

    // Pointer events don't line up with frames, so smooth the velocity
    // to avoid jitter between frames with and without movement.
    f32 alpha = 1.f - expf(-POINTER_VELOCITY_SMOOTHING * dtSeconds);
    pointer.velocity += (rawVelocity - pointer.velocity) * alpha;

    f32 speed = pointer.velocity.length();
    if (speed > POINTER_MAX_SPEED) {
        pointer.velocity = pointer.velocity * (POINTER_MAX_SPEED / speed);
    }
}

void SnowflakeParticleRenderer::update(f32 dtSeconds) {
    if (dtSeconds <= 0.f) {
        return;
    }

    updatePointer(dtSeconds);

    for (i32 s = 0; s < numSnowflakes; s++) {
        SnowflakeUpdateData* ud = &updateData[s];
        updateFlake(this, ud, s, dtSeconds);
    }
}

void SnowflakeParticleRenderer::render(Renderer2d* renderer) {
	useShader(shader);
	setShaderMat4(uniforms.projection, renderer->projection);
	setShaderMat4(uniforms.model, model);

	// Prepare instance data
	SnowflakeInstanceData* instanceData = new SnowflakeInstanceData[numSnowflakes];
	for (i32 s = 0; s < numSnowflakes; s++) {
		instanceData[s].position = updateData[s].position;
		instanceData[s].rotation = updateData[s].rotation;
		instanceData[s].scale = updateData[s].scale;
		instanceData[s].seed = updateData[s].seed;
	}

	// Upload instance data
    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, numSnowflakes * sizeof(SnowflakeInstanceData), instanceData);

	// Draw instanced
    glBindVertexArray(vao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, 6, numSnowflakes);
    glBindVertexArray(0);

	delete[] instanceData;
}

void SnowflakeParticleRenderer::unload() {
	glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &quadVbo);
	glDeleteBuffers(1, &instanceVbo);
	glDeleteProgram(shader);
	vao = 0;
	quadVbo = 0;
	instanceVbo = 0;
	shader = 0;
	delete[] updateData;
}
