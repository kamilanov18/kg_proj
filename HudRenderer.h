#pragma once
#include <memory>
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "entt.hpp"
#include "Camera.h"
#include "Shader.h"

enum class TextAlign { Left, Center, Right };

class HudRenderer {
public:
	HudRenderer();
	~HudRenderer();
	HudRenderer(const HudRenderer&) = delete;
	HudRenderer& operator=(const HudRenderer&) = delete;

	void Draw(const entt::registry& registry, const Camera& camera);

private:
	void AddLine(glm::vec2 a, glm::vec2 b, const glm::vec3& color);
	void AddSquare(glm::vec2 center, float halfSize, const glm::vec3& color);
	void AddText(const std::string& text, glm::vec2 origin, float scale, const glm::vec3& color, TextAlign align = TextAlign::Left);
	void Flush(const glm::vec2& screen);
	void AddArc(glm::vec2 center, float radius, float startAngle, float endAngle, const glm::vec3& color, float thickness = 3.0f);

	std::vector<float> vertices;
	GLuint VAO = 0, VBO = 0;
	std::unique_ptr<Shader> shader;
};