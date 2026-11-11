#pragma once

#include "PerlinNoise.hpp"
#include <iostream>
#include <algorithm>
#include <glad/glad.h>
#include "stb_image.h"
#include <unordered_map>
#include "Texture.h"
#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp>

class TerrainGenerator {
public:
	TerrainGenerator(int gridSideSize, unsigned noiseSeed, float spaceBetweenPoints,float heightMultiplier, float waterLevel);
	TerrainGenerator(const TerrainGenerator& other) = delete;
	TerrainGenerator& operator=(const TerrainGenerator&) = delete;
	void Draw() const;
	void PrintGrid() const;
	void GenerateGrid();
	void Free();
	float GetTerrainSize() const { return gridSideSize * spaceBetweenPoints; }
private:
	float spaceBetweenPoints;
	int gridSideSize;
	float heightMultiplier;
	float waterLevel;
	float tileSize = 10;
	const int vertexComponentCount = 8; // x,y,z,nx,ny,nz,u,v

	float* heightMap=nullptr;
	float* verticies=nullptr;
	std::unordered_map<std::string, Texture> textures;
	int verticiesSize=0;
	GLuint VAO=0, VBO=0;
	const siv::PerlinNoise::seed_type seed;
	const siv::PerlinNoise perlin;	
	void BuildMesh();
	void BuildVertexAttributes(int& vertexCounter, int i, int j);
	void SetupGPU();
	void SetupTextures();
	float HeightAt(int i, int j) const;
	glm::vec3 NormalAt(int i, int j) const;
};
