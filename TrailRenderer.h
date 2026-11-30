#pragma once
#include <memory>
#include <vector>
#include <glad/glad.h>
#include "entt.hpp"
#include "Camera.h"
#include "Shader.h"

class TrailRenderer {
public:
	TrailRenderer();
	~TrailRenderer();
	TrailRenderer(const TrailRenderer&) = delete;
	TrailRenderer& operator=(const TrailRenderer&) = delete;

	void Draw(const entt::registry& registry, const Camera& camera);

private:
	std::vector<float> vertices;   // x, y, z, r, g, b, a
	GLuint VAO = 0, VBO = 0;
	std::unique_ptr<Shader> shader;
};