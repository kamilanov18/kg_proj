#include "Game.h"
#include "MouseAndKeyboardInput.h"
#include "JoystickInput.h"
#include <algorithm>
#include <stdexcept>
#include <vector>
#include "Components.h"
#include "FlightMath.h"

Game::Game()
	: renderer(registry,kWidth, kHeight),
	  entityFactory(registry),
	  systems(registry,renderer.GetTerrainGenerator(), entityFactory,renderer.GetCamera())
{
	if (!renderer.Setup())
		throw std::runtime_error("Renderer setup failed");
	window = renderer.GetWindow();

	std::vector<std::unique_ptr<InputBase>> inputs;
	inputs.push_back(std::make_unique<MouseAndKeyboardInput>(window, events));
	inputs.push_back(std::make_unique<JoystickInput>(events));
	actionManager = std::make_unique<ActionManager>(std::move(inputs), events);
	systems.BindInput(events);
	Setup();
}

void Game::Run()
{
	double lastTime = glfwGetTime();
	while (!glfwWindowShouldClose(window)) {
		double now = glfwGetTime();
		float dt = static_cast<float>(std::min(now - lastTime, 0.1));
		lastTime = now;

		glfwPollEvents();
		HandleInputs();
		Update(dt);
		renderer.Draw();
	}
}

void Game::Setup()
{
	TerrainGenerator& terrain = renderer.GetTerrainGenerator();
	const float size = terrain.GetTerrainSize();
	const float spawnAltitude = kCloudTop + 60.0f;     

	const glm::quat faceMinusZ(1.0f, 0.0f, 0.0f, 0.0f);
	const glm::quat facePlusZ = glm::angleAxis(glm::pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));

	constexpr int kPlanesPerTeam = 10;
	constexpr int kPlanesPerRow = 5;
	constexpr float kColumnGap = 100.0f;              
	constexpr float kRowGap = 70.0f;                  
	constexpr float kOffshore = 150.0f;               
	constexpr float kAltitudeSpread = 40.0f;          
	const float rowWidth = (kPlanesPerRow - 1) * kColumnGap;

	entt::entity player = registry.create();
	entityFactory.MakePlayer(player);
	registry.replace<Position>(player, glm::vec3(size * 0.5f, spawnAltitude, size + kOffshore + 2.0f * kRowGap));

	for (int team = 0; team < 2; team++)
	{
		const bool isEnemy = team == 1;
		for (int i = 0; i < kPlanesPerTeam; i++)
		{
			const int row = i / kPlanesPerRow;
			const int column = i % kPlanesPerRow;

			const float x = size * 0.5f - rowWidth * 0.5f + column * kColumnGap
				+ (row % 2) * kColumnGap * 0.5f;                               
			const float z = isEnemy ? -kOffshore - row * kRowGap                         
				: size + kOffshore + row * kRowGap;                  
			const float y = spawnAltitude
				+ (static_cast<float>(rand()) / RAND_MAX * 2.0f - 1.0f) * kAltitudeSpread;

			entt::entity plane = registry.create();
			entityFactory.MakeAIPlane(plane, isEnemy);
			registry.replace<Position>(plane, glm::vec3(x, y, z));
			registry.replace<Orientation>(plane, Orientation{ isEnemy ? facePlusZ : faceMinusZ });
		}
	}

	// Ground units on dry land only.
	auto dryGroundPosition = [&terrain]()
		{
			glm::vec3 pos = terrain.GenerateRandomGridCoordinates();
			for (int attempt = 0; attempt < 100 && pos.y <= terrain.GetWaterHeight(); attempt++)
				pos = terrain.GenerateRandomGridCoordinates();
			return pos;
		};

	for (int i = 0; i < 20; i++)
	{
		entt::entity aag = registry.create();
		entityFactory.MakeAAG(aag, i % 2 == 0);
		registry.replace<Position>(aag, dryGroundPosition());
	}
	for (int i = 0; i < 20; i++)
	{
		entt::entity sam = registry.create();
		entityFactory.MakeSAM(sam, i % 2 == 0);
		registry.replace<Position>(sam, dryGroundPosition());
	}

	entt::entity camera = registry.create();
	registry.emplace<CameraFlag>(camera);
	registry.emplace<Position>(camera);
}

void Game::HandleInputs()
{
	actionManager->Update();
}

void Game::Update(float dt)
{
	auto remainingEnemies = registry.view<const EnemyFlag, const Health>(entt::exclude<MissleFlag, ProjectileFlag>);
	if (remainingEnemies.begin() == remainingEnemies.end())
		return;

	systems.Update(dt);
	SyncRenderCamera();
}

void Game::SyncRenderCamera()
{
	auto cameras = registry.view<CameraFlag, Position, Target>();
	for (auto entity : cameras)
	{
		const auto& target = cameras.get<Target>(entity);
		if (!registry.valid(target.entity) || !registry.all_of<Position>(target.entity))
			continue;

		Camera& renderCamera = renderer.GetCamera();
		renderCamera.SetPosition(cameras.get<Position>(entity).value);
		renderCamera.SetTarget(registry.get<Position>(target.entity).value);
		if (const auto* orientation = registry.try_get<Orientation>(entity))
			renderCamera.SetUp(orientation->value * flight::kUp);
		break; 
	}
}
