#include "TerrainGenerator.h"

TerrainGenerator::TerrainGenerator(int gridSideSize, unsigned noiseSeed, float spaceBetweenPoints, float heightMultiplier, float waterLevel) : seed(noiseSeed), perlin(seed)
{
	this->gridSideSize = gridSideSize;
	this->spaceBetweenPoints = spaceBetweenPoints;
	this->heightMultiplier = heightMultiplier;
	this->waterLevel = waterLevel;
	this->heightMap = new float[gridSideSize*gridSideSize];
	this->textures = std::unordered_map<std::string, Texture>();
}

void TerrainGenerator::Draw() const
{
	glBindVertexArray(this->VAO);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, textures.at("mountain").GetID());
	glDrawArrays(GL_TRIANGLES, 0, verticiesSize / vertexComponentCount);
}

void TerrainGenerator::PrintGrid() const
{
	for (int i = 0; i < gridSideSize; i++)
	{
		for (int j = 0; j < gridSideSize; j++)
		{
			std::cout << heightMap[i * gridSideSize + j] << '\t';
		}
		std::cout << '\n';
	}
}

void TerrainGenerator::GenerateGrid()
{
	for (int y = 0; y < gridSideSize; ++y)
	{
		for (int x = 0; x < gridSideSize; ++x)
		{
			auto noiseVal = perlin.octave2D_01((x * 0.01), (y * 0.01), 4);
			heightMap[y * gridSideSize + x] = noiseVal > waterLevel ? noiseVal : waterLevel;
		}			
	}
		
	BuildMesh();
	SetupGPU();
	SetupTextures();
}

void TerrainGenerator::Free()
{
	delete[] heightMap;
	delete[] verticies;

	glDeleteBuffers(1, &VBO);
	glDeleteVertexArrays(1, &VAO);

	for (auto it : textures)
	{
		it.second.Free();
	}
}

void TerrainGenerator::BuildMesh()
{
	int vertexCounter = 0;
	int trinagleCount = (gridSideSize - 1) * (gridSideSize - 1) * 2;
	int vertexCount = trinagleCount * 3;
	int vertexSize = vertexCount * this->vertexComponentCount;
	this->verticiesSize = vertexSize;
	this->verticies = new float[vertexSize];
	for (int i = 0; i < gridSideSize-1; i++)
	{
		for (int j = 0; j < gridSideSize - 1; j++)
		{
			// triangle 1
			BuildVertexAttributes(vertexCounter, i, j);
			BuildVertexAttributes(vertexCounter, i + 1, j);
			BuildVertexAttributes(vertexCounter, i, j + 1);

			// triangle 2
			BuildVertexAttributes(vertexCounter, i + 1, j);
			BuildVertexAttributes(vertexCounter, i + 1, j + 1);
			BuildVertexAttributes(vertexCounter, i, j + 1);
		}
	}
}

void TerrainGenerator::BuildVertexAttributes(int& vertexCounter, int i, int j)
{
	//xyz
	verticies[vertexCounter++] = i * spaceBetweenPoints;
	verticies[vertexCounter++] = heightMap[i * gridSideSize + j] * heightMultiplier;
	verticies[vertexCounter++] = j * spaceBetweenPoints;

	//nx,ny,nz
	glm::vec3 normal = NormalAt(i, j);

	verticies[vertexCounter++] = normal.x;
	verticies[vertexCounter++] = normal.y;
	verticies[vertexCounter++] = normal.z;

	//u,v
	verticies[vertexCounter++] = (i * spaceBetweenPoints / tileSize);
	verticies[vertexCounter++] = (j * spaceBetweenPoints / tileSize);
}

void TerrainGenerator::SetupGPU()
{
	glGenVertexArrays(1, &this->VAO);
	glGenBuffers(1, &this->VBO);
	glBindVertexArray(this->VAO);
	glBindBuffer(GL_ARRAY_BUFFER, this->VBO);

	glBufferData(GL_ARRAY_BUFFER, verticiesSize * sizeof(float), verticies, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertexComponentCount * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, vertexComponentCount * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, vertexComponentCount * sizeof(float), (void*)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glBindVertexArray(0);
}

void TerrainGenerator::SetupTextures()
{
	textures.insert({ "sand", Texture("textures/sand.jpg",true)});
	textures.insert({ "mountain", Texture("textures/mountain.jpg",true) });
}

float TerrainGenerator::HeightAt(int i, int j) const
{
	if (i<0 || j<0 || i>=gridSideSize || j>=gridSideSize)
		throw std::out_of_range("Coordinates out of terrain bounds");
	return heightMap[i * gridSideSize + j] * heightMultiplier;
}

glm::vec3 TerrainGenerator::NormalAt(int i, int j) const
{
	const int last = gridSideSize - 1;
	float hL = HeightAt(std::max(i - 1, 0), j);
	float hR = HeightAt(std::min(i + 1, last), j);
	float hD = HeightAt(i, std::max(j - 1, 0));
	float hU = HeightAt(i, std::min(j + 1, last));
	return glm::normalize(glm::vec3(hL - hR, spaceBetweenPoints * 2, hD - hU));
}

