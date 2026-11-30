#include "TrailRenderer.h"
#include "Components.h"

TrailRenderer::TrailRenderer()
	: shader(std::make_unique<Shader>("./shaders/trail.vert", "./shaders/trail.frag"))
{
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glBindVertexArray(0);
}

TrailRenderer::~TrailRenderer()
{
	glDeleteBuffers(1, &VBO);
	glDeleteVertexArrays(1, &VAO);
}

void TrailRenderer::Draw(const entt::registry& registry, const Camera& camera)
{
	vertices.clear();
	const glm::vec3 cameraPos = camera.GetPosition();

	for (auto [entity, trail] : registry.view<const Trail>().each())
	{
		const auto& points = trail.points;
		const size_t n = points.size();
		if (n < 2)
			continue;

		auto edgesAt = [&](size_t k, glm::vec3& left, glm::vec3& right, float& alpha)
			{
				const glm::vec3 p = points[k].position;
				glm::vec3 tangent = points[std::min(k + 1, n - 1)].position - points[k == 0 ? 0 : k - 1].position;
				glm::vec3 side = glm::cross(tangent, cameraPos - p);
				side = glm::length(side) > 1e-5f ? glm::normalize(side) : glm::vec3(0.0f, 1.0f, 0.0f);

				const float life = std::clamp(points[k].age / trail.lifetime, 0.0f, 1.0f);
				const float halfWidth = 0.5f * trail.width * (1.0f + trail.growth * life);
				left = p - side * halfWidth;
				right = p + side * halfWidth;
				alpha = 1.0f - life;                  
			};

		for (size_t i = 0; i + 1 < n; ++i)
		{
			glm::vec3 l0, r0, l1, r1;
			float a0, a1;
			edgesAt(i, l0, r0, a0);
			edgesAt(i + 1, l1, r1, a1);
			const glm::vec3& c = trail.color;
			vertices.insert(vertices.end(), {
				l0.x, l0.y, l0.z, c.r, c.g, c.b, a0,   r0.x, r0.y, r0.z, c.r, c.g, c.b, a0,   l1.x, l1.y, l1.z, c.r, c.g, c.b, a1,
				r0.x, r0.y, r0.z, c.r, c.g, c.b, a0,   r1.x, r1.y, r1.z, c.r, c.g, c.b, a1,   l1.x, l1.y, l1.z, c.r, c.g, c.b, a1 });
		}
	}
	if (vertices.empty())
		return;

	shader->SetUniform("uViewProjection", camera.GetPVMatrix());
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);

	glDepthMask(GL_FALSE);
	glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size() / 7));
	glDepthMask(GL_TRUE);
	glBindVertexArray(0);
}