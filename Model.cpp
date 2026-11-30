#include "Model.h"
#include "tiny_obj_loader.h"
#include <iostream>
#include "MeshCache.h"
#include <filesystem>

Model::Model(const std::string& path, const std::string& vertexPath, const std::string& fragmentPath)
{
	const std::string key = path + "|" + vertexPath + "|" + fragmentPath;
	meshes = MeshCache::Get(key);
	if (!meshes.empty())
		return;

	tinyobj::ObjReaderConfig config = tinyobj::ObjReaderConfig();
	config.triangulate = true;
	tinyobj::ObjReader reader = tinyobj::ObjReader();

	bool res = reader.ParseFromFile(path,config);
	if (!res)
		throw std::runtime_error("Model: failed to load " + path + ": " + reader.Error());
	if (!reader.Warning().empty())
		std::cout << "Model warning (" << path << "): " << reader.Warning() << '\n';

	const auto& attrib = reader.GetAttrib();
	const auto& shapes = reader.GetShapes();
	const auto& materials = reader.GetMaterials();

	const std::filesystem::path folder = std::filesystem::path(path).parent_path();

	const size_t defaultSlot = materials.size();
	std::vector<std::vector<float>> vertsPerSlot(materials.size() + 1);
	std::vector<bool> textured(materials.size() + 1, false);

	for (size_t m = 0; m < materials.size(); ++m)
	{
		const std::string& tex = materials[m].diffuse_texname;
		textured[m] = !tex.empty() && std::filesystem::exists(folder / tex);
		if (!tex.empty() && !textured[m])
			std::cout << "Model: texture not found: " << (folder / tex).string() << '\n';
	}

	for (const auto& shape : shapes)
	{
		const auto& mesh = shape.mesh;
		size_t indexOffset = 0;

		for (size_t f = 0; f < mesh.num_face_vertices.size(); ++f)
		{
			const size_t faceVerts = mesh.num_face_vertices[f];
			if (faceVerts != 3)
			{
				indexOffset += faceVerts;
				continue;
			}

			const int matId = mesh.material_ids[f];
			const size_t slot = (matId >= 0 && matId < static_cast<int>(materials.size())) ? matId : defaultSlot;
			std::vector<float>& out = vertsPerSlot[slot];

			glm::vec3 p[3];
			for (int v = 0; v < 3; ++v)
			{
				const int vi = mesh.indices[indexOffset + v].vertex_index;
				p[v] = { static_cast<float>(attrib.vertices[3 * vi + 0]),
						 static_cast<float>(attrib.vertices[3 * vi + 1]),
						 static_cast<float>(attrib.vertices[3 * vi + 2]) };
			}

			const glm::vec3 cross = glm::cross(p[1] - p[0], p[2] - p[0]);
			const float len = glm::length(cross);
			const glm::vec3 faceNormal = len > 0.0f ? cross / len : glm::vec3(0, 1, 0); // degenerate triangle -> avoid NaN

			for (int v = 0; v < 3; ++v)
			{
				const tinyobj::index_t idx = mesh.indices[indexOffset + v];

				// pos
				out.push_back(p[v].x);
				out.push_back(p[v].y);
				out.push_back(p[v].z);

				// normal
				if (idx.normal_index >= 0)
				{
					out.push_back(static_cast<float>(attrib.normals[3 * idx.normal_index + 0]));
					out.push_back(static_cast<float>(attrib.normals[3 * idx.normal_index + 1]));
					out.push_back(static_cast<float>(attrib.normals[3 * idx.normal_index + 2]));
				}
				else
				{
					out.push_back(faceNormal.x);
					out.push_back(faceNormal.y);
					out.push_back(faceNormal.z);
				}

				// uv: only for textured slots, so every vertex in the slot has the same size
				if (textured[slot])
				{
					if (idx.texcoord_index >= 0)
					{
						out.push_back(static_cast<float>(attrib.texcoords[2 * idx.texcoord_index + 0]));
						out.push_back(1.0f - static_cast<float>(attrib.texcoords[2 * idx.texcoord_index + 1])); // flip V for stb_image
					}
					else
					{
						out.push_back(0.0f);
						out.push_back(0.0f);
					}
				}

			}
			indexOffset += 3;
		}
	}

	std::vector<std::unique_ptr<Mesh>> built;
	
	for (size_t slot = 0; slot < vertsPerSlot.size(); ++slot)
	{
		const std::vector<float>& verts = vertsPerSlot[slot];
		if (verts.empty())                      // mat no triangles
			continue;
		std::string texturePath;                // "" = untextured, so Mesh expects 6 floats per vertex
		glm::vec3 color(0.8f);                  // grey for the "no material" slot

		if (slot < materials.size())
		{
			const tinyobj::material_t& mat = materials[slot];
			color = { mat.diffuse[0], mat.diffuse[1], mat.diffuse[2] };
			if (textured[slot])
				texturePath = (folder / mat.diffuse_texname).string();
		}

		auto mesh = std::make_unique<Mesh>(verts, texturePath, true, vertexPath, fragmentPath);
		mesh->SetUniform("uDiffuseColor", color);
		mesh->SetUniform("uHasTexture", texturePath.empty() ? 0 : 1);
		mesh->SetUniform("uTexture", 0);
		built.push_back(std::move(mesh));
	}

	if (built.empty())
		throw std::runtime_error("Model: " + key + " contains no triangles");

	MeshCache::Set(key, std::move(built));
	meshes = MeshCache::Get(key);
}
