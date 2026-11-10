#pragma once

#include "TerrainGenerator.h"
#include <memory>

class DependencyContainer
{
public:
	explicit DependencyContainer(std::unique_ptr<TerrainGenerator> terrainGenerator);

	TerrainGenerator& GetTerrainGenerator();
	const TerrainGenerator& GetTerrainGenerator() const;
private:
	std::unique_ptr<TerrainGenerator> terrainGenerator;
};