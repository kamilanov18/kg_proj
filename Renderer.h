#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <memory>
#include "Camera.h"
#include "TerrainGenerator.h"
#include "entt.hpp"
#include "ExplosionRenderer.h"
#include "HudRenderer.h"
#include "SkyboxRenderer.h"
#include "TrailRenderer.h"
#include "CloudRenderer.h"

class Renderer {
public:
	Renderer(entt::registry& registry, int width = 1280, int height = 720);
	~Renderer();
	Renderer(const Renderer&) = delete;
	Renderer& operator=(const Renderer&) = delete;

	bool Setup();
	void Draw();

	GLFWwindow* GetWindow() const { return window; }
	Camera& GetCamera() { return *camera; }
	TerrainGenerator& GetTerrainGenerator() { return *terrainGenerator; }

private:
	static void OnFramebufferResize(GLFWwindow* window, int width, int height);
	static void OnKey(GLFWwindow* window, int key, int scancode, int action, int mods);

	int width;
	int height;
	bool glfwInitialized = false;

	GLFWwindow* window = nullptr;
	const entt::registry& registry;
	std::unique_ptr<Camera> camera;
	std::unique_ptr<TerrainGenerator> terrainGenerator;
	std::unique_ptr<ExplosionRenderer> explosionRenderer;
	std::unique_ptr<SkyboxRenderer> skyboxRenderer;
	std::unique_ptr<TrailRenderer> trailRenderer;
	std::unique_ptr<HudRenderer> hudRenderer;
	std::unique_ptr<CloudRenderer> cloudRenderer;
};
