#pragma once

#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include "PerlinNoise.hpp"
#include "Mesh.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include "PointLights.h"

class TerrainGenerator {
public:
	TerrainGenerator(int gridSideSize, unsigned noiseSeed, float spaceBetweenPoints, float heightMultiplier, float waterLevel);
	TerrainGenerator(const TerrainGenerator&) = delete;
	TerrainGenerator& operator=(const TerrainGenerator&) = delete;

	void GenerateGrid();
	void Draw(const glm::mat4& viewProjection, const glm::vec3& cameraPos, float time) const;

	void Free();

	float GetTerrainSize() const { return (gridSideSize - 1) * spaceBetweenPoints; }
	float GetWaterHeight() const { return waterLevel * heightMultiplier; }
	int GetGridSideSize() const { return gridSideSize; }
	float GetSpaceBetweenPoints() const { return spaceBetweenPoints; }
	const glm::vec3& GetLightDir() const { return lightDir; }
	const glm::vec3& GetLightColor() const { return lightColor; }
	float GetOceanDetailSize() const
	{
		const int side = static_cast<int>(std::ceil(GetTerrainSize() / oceanSpaceBetweenPoints)) + 1;
		return (side - 1) * oceanSpaceBetweenPoints;
	}
	void SetPointLights(const std::vector<GpuPointLight>& lights) const
	{
		if (terrainMesh)
			UploadPointLights(*terrainMesh, lights);
	}

	float HeightAt(int i, int j) const;
	glm::vec3 GenerateRandomGridCoordinates();

private:
	int gridSideSize;
	float spaceBetweenPoints;
	float heightMultiplier;
	float waterLevel;
	float tileSize = 10.0f;               
	float oceanSpaceBetweenPoints = 2.0f; 
	float farOceanExtent = 8000.0f;   

	glm::vec3 lightDir = glm::normalize(glm::vec3(-0.5f, 0.6f, -0.3f)); //towards
	glm::vec3 lightColor = glm::vec3(1.0f, 1.0f, 1.0f);

	std::vector<float> heightMap;
	std::unique_ptr<Mesh> terrainMesh;
	std::unique_ptr<Mesh> oceanMesh;

	const siv::PerlinNoise::seed_type seed;
	const siv::PerlinNoise perlin;

	template <typename PushVertexLambda>
	static std::vector<float> BuildGridTriangles(int sideSize, int componentCount, PushVertexLambda pushVertex);

	void SetStaticUniforms() const;
	std::vector<float> BuildTerrainVertices() const;
	std::vector<float> BuildOceanVertices() const;
	glm::vec3 NormalAt(int i, int j) const;
};
