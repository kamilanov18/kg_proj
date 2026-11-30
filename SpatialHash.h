#pragma once
#include <unordered_map>
#include "entt.hpp"
#include <glm/ext/vector_int3.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/common.hpp>

class SpatialHash
{
public:
	explicit SpatialHash(float cellSize) : cellSize(cellSize) {}
	void Clear() { cells.clear(); }
	void Insert(entt::entity entity, const glm::vec3& boundsMin, const glm::vec3& boundsMax)
	{
		const glm::ivec3 lo = ToCell(boundsMin);
		const glm::ivec3 hi = ToCell(boundsMax);
		for (int x = lo.x; x <= hi.x; ++x)
			for (int y = lo.y; y <= hi.y; ++y)
				for (int z = lo.z; z <= hi.z; ++z)
					cells[Key(x, y, z)].push_back(entity);
	}

	template <typename VisitCellLambda>
	void ForEachOccupiedCell(VisitCellLambda visit) const
	{
		for (const auto& [key, cell] : cells)
			if (cell.size() > 1)
				visit(cell);
	}

	template <typename VisitEntityLambda>
	void ForEachNear(const glm::vec3& center, float radius, VisitEntityLambda visit) const
	{
		const glm::ivec3 lo = ToCell(center - glm::vec3(radius));
		const glm::ivec3 hi = ToCell(center + glm::vec3(radius));
		for (int x = lo.x; x <= hi.x; ++x)
			for (int y = lo.y; y <= hi.y; ++y)
				for (int z = lo.z; z <= hi.z; ++z)
				{
					const auto it = cells.find(Key(x, y, z));
					if (it != cells.end())
						for (entt::entity entity : it->second)
							visit(entity);
				}
	}

private:
	glm::ivec3 ToCell(const glm::vec3& p) const { return glm::ivec3(glm::floor(p / cellSize)); }

	static std::uint64_t Key(int x, int y, int z)
	{
		auto pack = [](int v) { return static_cast<std::uint64_t>(v + (1 << 20)) & 0x1FFFFF; };
		return pack(x) | (pack(y) << 21) | (pack(z) << 42);
	}

	float cellSize;
	std::unordered_map<std::uint64_t, std::vector<entt::entity>> cells;
};