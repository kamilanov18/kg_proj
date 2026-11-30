#include "TerrainGenerator.h"

template <typename PushVertexLambda>
std::vector<float> TerrainGenerator::BuildGridTriangles(int sideSize, int componentCount, PushVertexLambda pushVertex)
{
	std::vector<float> out;
	if (sideSize < 2)
		return out;

	out.reserve(static_cast<size_t>(sideSize - 1) * (sideSize - 1) * 6 * componentCount);
	for (int i = 0; i < sideSize - 1; i++)
	{
		for (int j = 0; j < sideSize - 1; j++)
		{
			// triangle 1
			pushVertex(out, i, j);
			pushVertex(out, i + 1, j);
			pushVertex(out, i, j + 1);

			// triangle 2
			pushVertex(out, i + 1, j);
			pushVertex(out, i + 1, j + 1);
			pushVertex(out, i, j + 1);
		}
	}
	return out;
}

TerrainGenerator::TerrainGenerator(int gridSideSize, unsigned noiseSeed, float spaceBetweenPoints, float heightMultiplier, float waterLevel)
	: gridSideSize(gridSideSize),
	  spaceBetweenPoints(spaceBetweenPoints),
	  heightMultiplier(heightMultiplier),
	  waterLevel(waterLevel),
	  heightMap(static_cast<size_t>(gridSideSize) * gridSideSize),
	  seed(noiseSeed),
	  perlin(seed)
{
	srand(seed);
	if (gridSideSize < 2)
		throw std::invalid_argument("TerrainGenerator: gridSideSize must be at least 2");
}

void TerrainGenerator::GenerateGrid()
{
	for (int y = 0; y < gridSideSize; ++y)
	{
		for (int x = 0; x < gridSideSize; ++x)
		{
			const float edge = static_cast<float>(std::min(std::min(x, gridSideSize - 1 - x), std::min(y, gridSideSize - 1 - y)));
			const float t = std::clamp(edge / (gridSideSize * 0.15f), 0.0f, 1.0f);
			const float falloff = t * t * (3.0f - 2.0f * t);
			heightMap[y * gridSideSize + x] = static_cast<float>(perlin.octave2D_01((x * 0.01), (y * 0.01), 4)) * falloff;
		}
	}

	Free();

	terrainMesh = std::make_unique<Mesh>(BuildTerrainVertices(), "./textures/mountain.jpg", true, "./shaders/terrain.vert", "./shaders/terrain.frag");
	oceanMesh = std::make_unique<Mesh>(BuildOceanVertices(), "", false, "./shaders/ocean.vert", "./shaders/ocean.frag");

	SetStaticUniforms();
}

void TerrainGenerator::SetStaticUniforms() const
{
	terrainMesh->SetUniform("uTexture", 0);
	terrainMesh->SetUniform("uLightDir", lightDir);
	terrainMesh->SetUniform("uLightColor", lightColor);

	oceanMesh->SetUniform("uLightDir", lightDir);
	oceanMesh->SetUniform("uLightColor", lightColor);
	oceanMesh->SetUniform("uSeed", static_cast<int>(seed)); 
	oceanMesh->SetUniform("uWaveAreaSize", GetOceanDetailSize());
}

void TerrainGenerator::Draw(const glm::mat4& viewProjection, const glm::vec3& cameraPos, float time) const
{
	if (terrainMesh)
	{
		terrainMesh->SetUniform("uTransform", viewProjection);
		terrainMesh->Draw();
	}

	// Drawn last so the blended water shows the terrain underneath it.
	if (oceanMesh)
	{
		const float spacing = oceanSpaceBetweenPoints;
		const float half = GetOceanDetailSize() * 0.5f;
		const glm::vec3 origin(std::floor((cameraPos.x - half) / spacing) * spacing, 0.0f,
			std::floor((cameraPos.z - half) / spacing) * spacing);

		oceanMesh->SetUniform("uOceanOrigin", origin);
		oceanMesh->SetUniform("uTransform", viewProjection);
		oceanMesh->SetUniform("uCameraPos", cameraPos);
		oceanMesh->SetUniform("uTime", time);
		oceanMesh->Draw();
	}
}

void TerrainGenerator::Free()
{
	if (terrainMesh)
	{
		terrainMesh->Free();
		terrainMesh.reset();
	}
	if (oceanMesh)
	{
		oceanMesh->Free();
		oceanMesh.reset();
	}
}

std::vector<float> TerrainGenerator::BuildTerrainVertices() const
{
	std::vector<float> out = BuildGridTriangles(gridSideSize, Mesh::kTexturedComponents,
		[this](std::vector<float>& out, int i, int j)
		{
			const glm::vec3 normal = NormalAt(i, j);
			out.insert(out.end(), {
				i * spaceBetweenPoints, HeightAt(i, j), j * spaceBetweenPoints,
				normal.x, normal.y, normal.z,
				i * spaceBetweenPoints / tileSize, j * spaceBetweenPoints / tileSize
				});
		});

	const float size = GetTerrainSize();
	const float e = farOceanExtent;
	auto addQuad = [&](float x0, float z0, float x1, float z1)
		{
			const float corners[6][2] = { { x0, z0 },{ x1, z0 },{ x0, z1 },{ x1, z0 },{ x1, z1 },{ x0, z1 } };
			for (const auto& c : corners)
				out.insert(out.end(), { c[0], 0.0f, c[1],   0.0f, 1.0f, 0.0f,   c[0] / tileSize, c[1] / tileSize });
		};
	addQuad(-e, -e, size + e, 0.0f);      // south strip
	addQuad(-e, size, size + e, size + e);  // north strip
	addQuad(-e, 0.0f, 0.0f, size);      // west strip
	addQuad(size, 0.0f, size + e, size);      // east strip
	return out;
}

std::vector<float> TerrainGenerator::BuildOceanVertices() const
{
	const int oceanSideSize = static_cast<int>(std::ceil(GetTerrainSize() / oceanSpaceBetweenPoints)) + 1;
	const float height = GetWaterHeight();

	std::vector<float> out = BuildGridTriangles(oceanSideSize, Mesh::kBaseComponents,
		[this, height](std::vector<float>& out, int i, int j)
		{
			out.insert(out.end(), {
				i * oceanSpaceBetweenPoints, height, j * oceanSpaceBetweenPoints,
				0.0f, 1.0f, 0.0f
				});
		});

	const float inner = GetOceanDetailSize();
	const float e = farOceanExtent;
	auto addQuad = [&](float x0, float z0, float x1, float z1)
		{
			const float corners[6][2] = { { x0, z0 },{ x1, z0 },{ x0, z1 },{ x1, z0 },{ x1, z1 },{ x0, z1 } };
			for (const auto& c : corners)
				out.insert(out.end(), { c[0], height, c[1],   0.0f, 1.0f, 0.0f });
		};
	addQuad(-e, -e, inner + e, 0.0f);       // south strip 
	addQuad(-e, inner, inner + e, inner + e);  // north 
	addQuad(-e, 0.0f, 0.0f, inner);      // west 
	addQuad(inner, 0.0f, inner + e, inner);      // east 
	return out;
}

float TerrainGenerator::HeightAt(int i, int j) const
{
	if (i < 0 || j < 0 || i >= gridSideSize || j >= gridSideSize)
		throw std::out_of_range("Coordinates out of terrain bounds");
	return heightMap[i * gridSideSize + j] * heightMultiplier;
}

glm::vec3 TerrainGenerator::GenerateRandomGridCoordinates()
{
	// Y-up, matching the terrain mesh: (i, height, j)
	int i = rand() % gridSideSize;
	int j = rand() % gridSideSize;
	return glm::vec3(i * spaceBetweenPoints, HeightAt(i, j), j * spaceBetweenPoints);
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
