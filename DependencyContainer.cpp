#include "DependencyContainer.h"

DependencyContainer::DependencyContainer(std::unique_ptr<TerrainGenerator> terrainGenerator)
	: terrainGenerator(std::move(terrainGenerator))
{
}

TerrainGenerator& DependencyContainer::GetTerrainGenerator()
{
	return *terrainGenerator;
}

const TerrainGenerator& DependencyContainer::GetTerrainGenerator() const
{
	return *terrainGenerator;
}
