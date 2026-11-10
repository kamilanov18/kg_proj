#include "TerrainGenerator.h"
#include "Texture.h"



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
	glBindTexture(GL_TEXTURE_2D, textures.at("sand").GetID());
	glDrawArrays(GL_TRIANGLES, 0, verticiesSize / 5);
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
	int vertexSize = vertexCount * 5;
	this->verticiesSize = vertexSize;
	this->verticies = new float[vertexSize];
	for (int i = 0; i < gridSideSize-1; i++)
	{
		for (int j = 0; j < gridSideSize - 1; j++)
		{
			// triangle 1 per quad 1: x,y,z,u,v
			verticies[vertexCounter++] = i * spaceBetweenPoints;
			verticies[vertexCounter++] = heightMap[i * gridSideSize + j] * heightMultiplier;
			verticies[vertexCounter++] = j * spaceBetweenPoints;
			verticies[vertexCounter++] = (i* spaceBetweenPoints / tileSize);
			verticies[vertexCounter++] = (j * spaceBetweenPoints / tileSize);

			verticies[vertexCounter++] = (i + 1) * spaceBetweenPoints;
			verticies[vertexCounter++] = heightMap[(i + 1) * gridSideSize + j] * heightMultiplier;
			verticies[vertexCounter++] = j * spaceBetweenPoints;
			verticies[vertexCounter++] = ((i + 1) * spaceBetweenPoints / tileSize);
			verticies[vertexCounter++] = (j * spaceBetweenPoints / tileSize);

			verticies[vertexCounter++] = i * spaceBetweenPoints;
			verticies[vertexCounter++] = heightMap[i * gridSideSize + (j + 1)] * heightMultiplier;
			verticies[vertexCounter++] = (j + 1) * spaceBetweenPoints;
			verticies[vertexCounter++] = (i * spaceBetweenPoints / tileSize);
			verticies[vertexCounter++] = ((j + 1) * spaceBetweenPoints / tileSize);

			// triangle 2 per quad 1
			verticies[vertexCounter++] = (i + 1) * spaceBetweenPoints;
			verticies[vertexCounter++] = heightMap[(i + 1) * gridSideSize + j] * heightMultiplier;
			verticies[vertexCounter++] = j * spaceBetweenPoints;
			verticies[vertexCounter++] = ((i + 1) * spaceBetweenPoints / tileSize);
			verticies[vertexCounter++] = (j * spaceBetweenPoints / tileSize);

			verticies[vertexCounter++] = (i + 1) * spaceBetweenPoints;
			verticies[vertexCounter++] = heightMap[(i + 1) * gridSideSize + (j + 1)] * heightMultiplier;
			verticies[vertexCounter++] = (j + 1) * spaceBetweenPoints;
			verticies[vertexCounter++] = ((i + 1) * spaceBetweenPoints / tileSize);
			verticies[vertexCounter++] = ((j + 1) * spaceBetweenPoints / tileSize);

			verticies[vertexCounter++] = i * spaceBetweenPoints;
			verticies[vertexCounter++] = heightMap[i * gridSideSize + (j + 1)] * heightMultiplier;
			verticies[vertexCounter++] = (j + 1) * spaceBetweenPoints;
			verticies[vertexCounter++] = (i * spaceBetweenPoints / tileSize);
			verticies[vertexCounter++] = ((j + 1) * spaceBetweenPoints / tileSize);

		}
	}
}

void TerrainGenerator::SetupGPU()
{
	glGenVertexArrays(1, &this->VAO);
	glGenBuffers(1, &this->VBO);
	glBindVertexArray(this->VAO);
	glBindBuffer(GL_ARRAY_BUFFER, this->VBO);

	glBufferData(GL_ARRAY_BUFFER, verticiesSize * sizeof(float), verticies, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glBindVertexArray(0);
}

void TerrainGenerator::SetupTextures()
{
	textures.insert({ "sand", Texture("textures/sand.jpg",true)});
}
