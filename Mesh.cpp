#include "Mesh.h"

Mesh::Mesh(const std::vector<float>& vertices, const std::string& texturePath, bool tileTexture, const std::string& vertexShaderPath, const std::string& fragmentShaderPath)
	: componentCount(texturePath.empty() ? kBaseComponents : kTexturedComponents)
{
	if (vertices.empty() || vertices.size() % componentCount != 0)
		throw std::invalid_argument("Mesh: vertex data size doesn't match the vertex layout ("
			+ std::to_string(componentCount) + " floats per vertex)");

	if (!texturePath.empty())
		texture = std::make_unique<Texture>(texturePath, tileTexture);

	if (!vertexShaderPath.empty() && !fragmentShaderPath.empty())	
		shader = std::make_unique<Shader>(vertexShaderPath, fragmentShaderPath);	

	vertexCount = static_cast<GLsizei>(vertices.size() / componentCount);
	const GLsizei stride = componentCount * sizeof(float);

	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

	// location 0: position (x, y, z)
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
	glEnableVertexAttribArray(0);

	// location 1: normal (nx, ny, nz)
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	// location 2: texture coordinates (u, v) - textured meshes only
	if (texture)
	{
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
		glEnableVertexAttribArray(2);
	}

	glBindVertexArray(0);
}

void Mesh::Draw() const
{
	if (shader)
		shader->Use();
	if (texture)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture->GetID());
	}
	glBindVertexArray(VAO);
	glDrawArrays(GL_TRIANGLES, 0, vertexCount);
}

void Mesh::Free()
{
	if (texture)
	{
		texture->Free();
		texture.reset();
	}
	shader.reset();

	// Deleting ID 0 is ignored by OpenGL, so calling Free() twice is harmless.
	glDeleteBuffers(1, &VBO);
	glDeleteVertexArrays(1, &VAO);
	VBO = 0;
	VAO = 0;
	vertexCount = 0;
}
