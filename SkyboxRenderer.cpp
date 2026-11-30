#include "SkyboxRenderer.h"
#include "stb_image.h"
#include <stdexcept>

SkyboxRenderer::SkyboxRenderer(const std::string& folder)
	: shader(std::make_unique<Shader>("./shaders/skybox.vert", "./shaders/skybox.frag"))
{
	const char* faces[6] = { "right", "left", "top", "bottom", "front", "back" };

	glGenTextures(1, &cubemap);
	glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
	for (int i = 0; i < 6; i++)
	{
		const std::string path = folder + "/" + faces[i] + ".bmp";
		int width, height, channels;
		unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
		if (!pixels)
			throw std::runtime_error("SkyboxRenderer: cannot load " + path);
		glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
		stbi_image_free(pixels);
	}
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);   

	const float v[] = {
		-1, 1,-1,  -1,-1,-1,   1,-1,-1,    1,-1,-1,   1, 1,-1,  -1, 1,-1,   // -Z
		-1,-1, 1,  -1,-1,-1,  -1, 1,-1,   -1, 1,-1,  -1, 1, 1,  -1,-1, 1,   // -X
		 1,-1,-1,   1,-1, 1,   1, 1, 1,    1, 1, 1,   1, 1,-1,   1,-1,-1,   // +X
		-1,-1, 1,  -1, 1, 1,   1, 1, 1,    1, 1, 1,   1,-1, 1,  -1,-1, 1,   // +Z
		-1, 1,-1,   1, 1,-1,   1, 1, 1,    1, 1, 1,  -1, 1, 1,  -1, 1,-1,   // +Y
		-1,-1,-1,  -1,-1, 1,   1,-1,-1,    1,-1,-1,  -1,-1, 1,   1,-1, 1    // -Y
	};
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glBindVertexArray(0);

	shader->SetUniform("uSky", 0);
}

SkyboxRenderer::~SkyboxRenderer()
{
	glDeleteTextures(1, &cubemap);
	glDeleteBuffers(1, &VBO);
	glDeleteVertexArrays(1, &VAO);
}

void SkyboxRenderer::Draw(const Camera& camera) const
{
	const glm::mat4 rotationOnly = glm::mat4(glm::mat3(camera.GetViewMatrix()));
	shader->SetUniform("uViewProjection", camera.GetProjectionMatrix() * rotationOnly);

	glDepthMask(GL_FALSE);
	glDisable(GL_DEPTH_TEST);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
	glBindVertexArray(VAO);
	glDrawArrays(GL_TRIANGLES, 0, 36);
	glBindVertexArray(0);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
}