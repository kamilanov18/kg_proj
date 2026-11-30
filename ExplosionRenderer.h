#pragma once
#include <memory>
#include <string>
#include <glad/glad.h>
#include "entt.hpp"
#include "Shader.h"
#include "Camera.h"

class ExplosionRenderer {
public:
	explicit ExplosionRenderer(const std::string& gifPath);
	~ExplosionRenderer();
	ExplosionRenderer(const ExplosionRenderer&) = delete;
	ExplosionRenderer& operator=(const ExplosionRenderer&) = delete;

	void Draw(const entt::registry& registry, const Camera& camera) const;

private:
	GLuint texture = 0, VAO = 0, VBO = 0;
	int frameCount = 0;
	std::unique_ptr<Shader> shader;
};