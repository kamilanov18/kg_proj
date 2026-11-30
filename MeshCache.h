#pragma once
#include "Mesh.h"

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

class MeshCache {
public:
	static std::vector<Mesh*> Get(const std::string& key) {
		std::vector<Mesh*> result;
		auto it = meshCache.find(key);
		if (it != meshCache.end())
			for (auto& mesh : it->second)
				result.push_back(mesh.get());
		return result;
	}
	static void Set(const std::string& key, std::vector<std::unique_ptr<Mesh>> meshes) {
		auto [it, inserted] = meshCache.try_emplace(key, std::move(meshes));
		if (!inserted)
			for (auto& mesh : meshes)  
				mesh->Free();
	}
	static void Clear() {
		for (auto& [key, meshes] : meshCache)
			for (auto& mesh : meshes)
				mesh->Free();
		meshCache.clear();
	}
private:
	inline static std::unordered_map<std::string, std::vector<std::unique_ptr<Mesh>>> meshCache;
};