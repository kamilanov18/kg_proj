#pragma once
#include <memory>
#include "Renderer.h"
#include "ActionManager.h"
#include "EventList.h"
#include "./entt.hpp"
#include "EntityFactory.h"
#include "Systems.h"

class Game {
public:
	Game();
	void Run();

private:
	void Setup();
	void HandleInputs();
	void Update(float dt);
	void SyncRenderCamera();

	static constexpr int kWidth = 1280;
	static constexpr int kHeight = 720;

	Renderer renderer;
	GLFWwindow* window = nullptr;
	EventList events;
	std::unique_ptr<ActionManager> actionManager;
	entt::registry registry;
	EntityFactory entityFactory;
	Systems systems;
};
