#pragma once
#include <glm/ext/vector_float3.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <GLFW/glfw3.h>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>

class Camera
{
public:
	void Init(GLFWwindow* window);
	void Tick();
	void SetPosition(const glm::vec3& position);
	void SetTarget(const glm::vec3& target);
	void SetUp(const glm::vec3& up);

	const glm::vec3& GetPosition() const;
	const glm::mat4& GetViewMatrix() const;
	const glm::mat4& GetProjectionMatrix() const;
	const glm::mat4& GetPVMatrix() const;

	bool WorldToScreen(const glm::vec3& world, glm::vec2& pixel) const;
	bool IsOnScreen(const glm::vec3& world) const { glm::vec2 unused; return WorldToScreen(world, unused); }
	glm::vec2 GetViewportSize() const { return glm::vec2(viewportWidth, viewportHeight); }

private:
	glm::vec3 position{ 0.0f, 0.0f, 1.0f };
	glm::vec3 target{ 0.0f, 0.0f, 0.0f };
	glm::vec3 up{ 0.0f, 1.0f, 0.0f };
	glm::mat4 viewMatrix{ 1.0f };
	glm::mat4 projectionMatrix{ 1.0f };
	glm::mat4 PVMatrix{ 1.0f };
	GLFWwindow* window = nullptr;

	int viewportWidth = 1, viewportHeight = 1;
};