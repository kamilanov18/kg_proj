#pragma once

#include <glm/glm.hpp>

class TerrainGenerator;

struct Sphere {
	glm::vec3 center;
	float radius;
};

// A segment from a to b grown by radius: a cylinder with hemispherical caps centred on a and b.
struct Capsule {
	glm::vec3 a;
	glm::vec3 b;
	float radius;
};

// normal is the direction to move the FIRST shape to separate it from the second; depth is how far.
struct CollisionInfo {
	bool hit = false;
	glm::vec3 normal = glm::vec3(0.0f, 1.0f, 0.0f);
	float depth = 0.0f;
};

// Overlap tests between world-space shapes. Shapes that exactly touch (depth == 0) count as a hit.
class Collisions {
public:
	Collisions() = delete;

	static CollisionInfo SphereVsSphere(const Sphere& a, const Sphere& b);
	static CollisionInfo SphereVsCapsule(const Sphere& sphere, const Capsule& capsule);
	static CollisionInfo CapsuleVsCapsule(const Capsule& a, const Capsule& b);

	// Test against the terrain triangles under the shape; normal points up out of the ground.
	// A shape whose centre (or a capsule end) has already sunk below the surface is still pushed up, never through.
	static CollisionInfo SphereVsTerrain(const Sphere& sphere, const TerrainGenerator& terrain);
	static CollisionInfo CapsuleVsTerrain(const Capsule& capsule, const TerrainGenerator& terrain);

private:
	// One-sided: only shapes in front of the face (the side normal points to) collide with it.
	struct Triangle {
		glm::vec3 a, b, c;
		glm::vec3 normal;
	};

	static constexpr float kEpsilon = 1e-6f;

	template <typename VisitTriangleLambda>
	static void ForEachTerrainTriangle(const TerrainGenerator& terrain, const glm::vec3& boundsMin, const glm::vec3& boundsMax, VisitTriangleLambda visit);
	static Triangle TerrainCellTriangle(const TerrainGenerator& terrain, int i, int j, bool secondHalf);
	static glm::vec3 TerrainVertex(const TerrainGenerator& terrain, int i, int j);
	static CollisionInfo PointBelowTerrain(const glm::vec3& point, float radius, const TerrainGenerator& terrain);
	static Triangle MakeTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c);

	static CollisionInfo SphereVsTriangle(const Sphere& sphere, const Triangle& triangle);
	static CollisionInfo CapsuleVsTriangle(const Capsule& capsule, const Triangle& triangle);

	static glm::vec3 ClosestPointOnSegment(const glm::vec3& p, const glm::vec3& a, const glm::vec3& b);
	static void ClosestPointsBetweenSegments(const glm::vec3& p1, const glm::vec3& q1, const glm::vec3& p2, const glm::vec3& q2,
		glm::vec3& closest1, glm::vec3& closest2);
	static glm::vec3 ClosestPointOnTriangle(const glm::vec3& p, const Triangle& triangle);

	static void KeepDeepest(CollisionInfo& best, const CollisionInfo& candidate);
};
