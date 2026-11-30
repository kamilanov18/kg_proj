#pragma once
#include <string>
#include <vector>
#include <glm/glm.hpp>

struct GpuPointLight {
	glm::vec3 position;
	glm::vec3 color;     
	float radius;
};

inline constexpr int kMaxPointLights = 16;

template <typename UniformTarget>
void UploadPointLights(const UniformTarget& target, const std::vector<GpuPointLight>& lights)
{
	target.SetUniform("uPointLightCount", static_cast<int>(lights.size()));
	for (size_t i = 0; i < lights.size(); ++i)
	{
		const std::string index = "[" + std::to_string(i) + "]";
		target.SetUniform("uPointLightPos" + index, lights[i].position);
		target.SetUniform("uPointLightColor" + index, lights[i].color);
		target.SetUniform("uPointLightRadius" + index, lights[i].radius);
	}
}