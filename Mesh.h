#pragma once

#include <glad/glad.h>
#include <memory>
#include <string>
#include <vector>
#include "Texture.h"
#include <stdexcept>
#include "Shader.h"
#include <unordered_map>

class Mesh {
public:
	static constexpr int kBaseComponents = 6;     // x,y,z,nx,ny,nz
	static constexpr int kTexturedComponents = 8; // x,y,z,nx,ny,nz,u,v

	// texturePath == "" means no texture: vertices must then be 6 floats each, otherwise 8.
	explicit Mesh(const std::vector<float>& vertices, const std::string& texturePath = "", bool tileTexture = true, const std::string& vertexShaderPath="", const std::string& fragmentShaderPath="");
	Mesh(const Mesh&) = delete;
	Mesh& operator=(const Mesh&) = delete;

	void Draw() const;
	void Free();

	// Forwards to this mesh's shader; does nothing if the mesh was created without one.
	template <typename T>
	void SetUniform(const std::string& name, const T& value) const
	{
		if (shader)
			shader->SetUniform(name, value);
	}

	bool HasTexture() const { return texture != nullptr; }
	bool HasShader() const { return shader != nullptr; }
	int GetComponentCount() const { return componentCount; }
	GLsizei GetVertexCount() const { return vertexCount; }

private:
	int componentCount;
	GLsizei vertexCount = 0;
	GLuint VAO = 0, VBO = 0;
	std::unique_ptr<Texture> texture;
	std::unique_ptr<Shader> shader;
	static std::unordered_map<std::string, Mesh> meshCache;
};
