#pragma once
#include <memory>
#include <string>
#include <glad/glad.h>
#include "Camera.h"
#include "Shader.h"

class SkyboxRenderer {
public:
	explicit SkyboxRenderer(const std::string& folder);
	~SkyboxRenderer();
	SkyboxRenderer(const SkyboxRenderer&) = delete;
	SkyboxRenderer& operator=(const SkyboxRenderer&) = delete;

	void Draw(const Camera& camera) const;

private:
	GLuint cubemap = 0, VAO = 0, VBO = 0;
	std::unique_ptr<Shader> shader;
};