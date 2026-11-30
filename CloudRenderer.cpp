#include "CloudRenderer.h"
#include "Components.h"

CloudRenderer::CloudRenderer()
	: shader(std::make_unique<Shader>("./shaders/cloud.vert", "./shaders/cloud.frag"))
{
	const float corners[] = { -1.0f, -1.0f,   1.0f, -1.0f,   -1.0f, 1.0f,   1.0f, 1.0f };
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glBindVertexArray(0);

	shader->SetUniform("uSceneDepth", 0);
}

CloudRenderer::~CloudRenderer()
{
	glDeleteTextures(1, &depthTexture);
	glDeleteBuffers(1, &VBO);
	glDeleteVertexArrays(1, &VAO);
}

void CloudRenderer::CopySceneDepth(int width, int height)
{
	if (width != depthWidth || height != depthHeight)
	{
		if (!depthTexture)
			glGenTextures(1, &depthTexture);
		glBindTexture(GL_TEXTURE_2D, depthTexture);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		depthWidth = width;
		depthHeight = height;
	}
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, depthTexture);
	glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, width, height);
}

void CloudRenderer::Draw(const Camera& camera, float time, const glm::vec3& lightDir)
{
	const glm::vec2 size = camera.GetViewportSize();
	CopySceneDepth(static_cast<int>(size.x), static_cast<int>(size.y));

	shader->SetUniform("uInvViewProjection", glm::inverse(camera.GetPVMatrix()));
	shader->SetUniform("uCameraPos", camera.GetPosition());
	shader->SetUniform("uLightDir", glm::normalize(lightDir));
	shader->SetUniform("uTime", time);
	shader->SetUniform("uCloudBottom", kCloudBottom);
	shader->SetUniform("uCloudTop", kCloudTop);

	glDisable(GL_DEPTH_TEST);
	glDepthMask(GL_FALSE);
	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

	glBindVertexArray(VAO);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glBindVertexArray(0);

	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); 
	glDepthMask(GL_TRUE);
	glEnable(GL_DEPTH_TEST);
}