#include "ExplosionRenderer.h"
#include "Components.h"
#include "stb_image.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

ExplosionRenderer::ExplosionRenderer(const std::string& gifPath)
	: shader(std::make_unique<Shader>("./shaders/explosion.vert", "./shaders/explosion.frag"))
{
	std::ifstream file(gifPath, std::ios::binary);
	if (!file)
		throw std::runtime_error("ExplosionRenderer: cannot open " + gifPath);
	std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

	int* delays = nullptr;
	int width = 0, height = 0, channels = 0;
	unsigned char* pixels = stbi_load_gif_from_memory(bytes.data(), static_cast<int>(bytes.size()),
		&delays, &width, &height, &frameCount, &channels, 4);
	if (!pixels)
		throw std::runtime_error("ExplosionRenderer: cannot decode " + gifPath);

	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
	glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, width, height, frameCount, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	stbi_image_free(pixels);
	stbi_image_free(delays);

	const float corners[] = { -0.5f, -0.5f,   0.5f, -0.5f,   -0.5f, 0.5f,   0.5f, 0.5f };
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glBindVertexArray(0);

	shader->SetUniform("uFrames", 0);
}

ExplosionRenderer::~ExplosionRenderer()
{
	glDeleteTextures(1, &texture);
	glDeleteBuffers(1, &VBO);
	glDeleteVertexArrays(1, &VAO);
}

void ExplosionRenderer::Draw(const entt::registry& registry, const Camera& camera) const
{
	auto explosions = registry.view<const Explosion, const Position>();
	if (explosions.begin() == explosions.end())
		return;

	shader->SetUniform("uView", camera.GetViewMatrix());
	shader->SetUniform("uProjection", camera.GetProjectionMatrix());
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
	glBindVertexArray(VAO);

	for (auto [entity, explosion, position] : explosions.each())
	{
		const int frame = std::min(static_cast<int>(explosion.age / explosion.duration * frameCount), frameCount - 1);
		shader->SetUniform("uCenter", position.value);
		shader->SetUniform("uSize", explosion.size);
		shader->SetUniform("uFrame", static_cast<float>(frame));
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	}
	glBindVertexArray(0);
}