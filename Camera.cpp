#include "Camera.h"

void Camera::Init(GLFWwindow* window)
{
	this->window = window;
}

void Camera::Tick()
{
	int frameBufferWidth;
	int framebufferHeight;

	glfwGetFramebufferSize(this->window, &frameBufferWidth, &framebufferHeight);

	viewportWidth = frameBufferWidth;
	viewportHeight = framebufferHeight;

	float aspect = framebufferHeight > 0 ? static_cast<float>(frameBufferWidth) / framebufferHeight : 1.0f;
	this->projectionMatrix = glm::perspective(glm::radians(45.f), aspect, 0.5f, 12000.0f);
	this->viewMatrix = glm::lookAt(
		this->position,
		this->target, 
		this->up
	);

	this->PVMatrix = this->projectionMatrix * this->viewMatrix;
}

void Camera::SetPosition(const glm::vec3& position)
{
	this->position = position;
}

void Camera::SetTarget(const glm::vec3& target)
{
	this->target = target;
}

void Camera::SetUp(const glm::vec3& up)
{
	this->up = up;
}

const glm::vec3& Camera::GetPosition() const
{
	return this->position;
}

const glm::mat4& Camera::GetViewMatrix() const
{
	return this->viewMatrix;
}

const glm::mat4& Camera::GetProjectionMatrix() const
{
	return  this->projectionMatrix;
}

const glm::mat4& Camera::GetPVMatrix() const
{
	return this->PVMatrix;
}

bool Camera::WorldToScreen(const glm::vec3& world, glm::vec2& pixel) const
{
	const glm::vec4 clip = PVMatrix * glm::vec4(world, 1.0f);
	if (clip.w <= 0.0f)                       
		return false;
	const glm::vec3 ndc = glm::vec3(clip) / clip.w;
	if (ndc.x < -1.0f || ndc.x > 1.0f || ndc.y < -1.0f || ndc.y > 1.0f || ndc.z > 1.0f)
		return false;
	pixel = (glm::vec2(ndc) * 0.5f + 0.5f) * GetViewportSize();
	return true;
}
