#pragma once
#include <string>
#include <vector>
#include "Mesh.h"
#include "tiny_obj_loader.h"
#include <memory>

class Model {
public:
	Model(const std::string&,
		const std::string& vertexShaderPath = "./shaders/model.vert", 
		const std::string& fragmentShaderPath = "./shaders/model.frag");
	void Draw() const
	{
		for (Mesh* mesh : meshes)
			mesh->Draw();
	}
	template <typename T>
	void SetUniform(const std::string& name, const T& value) const
	{
		for (Mesh* mesh : meshes)
			mesh->SetUniform(name, value);
	}
private:
	std::vector<Mesh*> meshes;
};