#include "Renderer.h"
#include <cstdio>
#include "Components.h"
#include "MeshCache.h"
#include "PointLights.h"

namespace {
	unsigned NewWorldSeed()
	{
		const unsigned seed = std::random_device{}();
		std::printf("World seed: %u\n", seed);
		return seed;
	}
}

Renderer::Renderer(entt::registry & registry, int width, int height)
	: width(width),
	  height(height),
	  camera(std::make_unique<Camera>()),
	  terrainGenerator(std::make_unique<TerrainGenerator>(500, NewWorldSeed(), 1.0f, 150.0f, .4f)),
	registry(registry)
{
}

Renderer::~Renderer()
{
	if (window) {
		terrainGenerator->Free();
		MeshCache::Clear();
		hudRenderer.reset();
		trailRenderer.reset();
		glfwDestroyWindow(window);
	}
	if (glfwInitialized)
		glfwTerminate();
}

void Renderer::OnFramebufferResize(GLFWwindow*, int width, int height)
{
	glViewport(0, 0, width, height);
}

void Renderer::OnKey(GLFWwindow* window, int key, int, int action, int)
{
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GLFW_TRUE);
}

bool Renderer::Setup()
{
	glfwSetErrorCallback([](int code, const char* msg) {
		std::fprintf(stderr, "GLFW error %d: %s\n", code, msg);
	});

	if (!glfwInit())
		return false;
	glfwInitialized = true;

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(width, height, "kg_proj", nullptr, nullptr);
	if (!window)
		return false;

	glfwMakeContextCurrent(window);
	glfwSwapInterval(1); // vsync
	glfwSetFramebufferSizeCallback(window, OnFramebufferResize);
	glfwSetKeyCallback(window, OnKey);

	if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
		std::fprintf(stderr, "Failed to initialize OpenGL via glad\n");
		return false;
	}

	std::printf("OpenGL %s | %s\n",
		reinterpret_cast<const char*>(glGetString(GL_VERSION)),
		reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND); // the ocean shader outputs alpha
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	explosionRenderer = std::make_unique<ExplosionRenderer>("./textures/explosion.gif");
	hudRenderer = std::make_unique<HudRenderer>();
	skyboxRenderer = std::make_unique<SkyboxRenderer>("./textures/skybox");
	trailRenderer = std::make_unique<TrailRenderer>();
	cloudRenderer = std::make_unique<CloudRenderer>();

	camera->Init(window);
	terrainGenerator->GenerateGrid();
	return true;
}

void Renderer::Draw()
{
	glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	camera->Tick();
	skyboxRenderer->Draw(*camera);

	std::vector<GpuPointLight> lights;
	for (auto [entity, light, position] : registry.view<const PointLight, const Position>().each())
		lights.push_back({ position.value, light.color * light.intensity, light.radius });
	if (lights.size() > kMaxPointLights)
	{
		const glm::vec3 cameraPos = camera->GetPosition();
		std::nth_element(lights.begin(), lights.begin() + kMaxPointLights, lights.end(),
			[&](const GpuPointLight& a, const GpuPointLight& b)
			{ return glm::distance(a.position, cameraPos) < glm::distance(b.position, cameraPos); });
		lights.resize(kMaxPointLights);
	}

	const glm::mat4 pv = camera->GetPVMatrix();
	auto view = registry.view<const ModelRenderer, const Position>();
	for (auto [entity, renderable, pos] : view.each())
	{
		glm::mat4 world = glm::translate(glm::mat4(1.0f), pos.value);
		if (const auto* orientation = registry.try_get<Orientation>(entity))
			world *= glm::mat4_cast(orientation->value);
		world *= renderable.localTransform;

		renderable.model.SetUniform("uTransform", pv * world);
		renderable.model.SetUniform("uModel", world);
		renderable.model.SetUniform("uLightDir", terrainGenerator->GetLightDir());
		renderable.model.SetUniform("uLightColor", terrainGenerator->GetLightColor());

		renderable.model.SetUniform("uUseColorOverride", renderable.overrideColor ? 1 : 0);
		renderable.model.SetUniform("uColorOverride", renderable.color);
		renderable.model.SetUniform("uEmissive", renderable.emissive);
		UploadPointLights(renderable.model, lights);

		renderable.model.Draw();
	}

	auto time = static_cast<float>(glfwGetTime());
	terrainGenerator->Draw(camera->GetPVMatrix(), camera->GetPosition(), time);
	cloudRenderer->Draw(*camera, time, terrainGenerator->GetLightDir());
	trailRenderer->Draw(registry, *camera);
	explosionRenderer->Draw(registry, *camera);
	hudRenderer->Draw(registry, *camera);

	glfwSwapBuffers(window);
}
