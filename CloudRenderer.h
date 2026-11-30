#pragma once
#include <memory>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "Camera.h"
#include "Shader.h"

class CloudRenderer {
public:
	CloudRenderer();
	~CloudRenderer();
	CloudRenderer(const CloudRenderer&) = delete;
	CloudRenderer& operator=(const CloudRenderer&) = delete;

	void Draw(const Camera& camera, float time, const glm::vec3& lightDir);

private:
	void CopySceneDepth(int width, int height);

	GLuint VAO = 0, VBO = 0;
	GLuint depthTexture = 0;
	int depthWidth = 0, depthHeight = 0;
	std::unique_ptr<Shader> shader;
};