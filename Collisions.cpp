#include "Collisions.h"
#include "TerrainGenerator.h"
#include <algorithm>
#include <cmath>

template <typename VisitTriangleLambda>
void Collisions::ForEachTerrainTriangle(const TerrainGenerator& terrain, const glm::vec3& boundsMin, const glm::vec3& boundsMax, VisitTriangleLambda visit)
{
	const float size = terrain.GetTerrainSize();
	if (boundsMax.x < 0.0f || boundsMax.z < 0.0f || boundsMin.x > size || boundsMin.z > size)
		return;

	const float spacing = terrain.GetSpaceBetweenPoints();
	const float lastCell = static_cast<float>(terrain.GetGridSideSize() - 2);
	auto toCell = [spacing, lastCell](float coordinate)
	{
		return static_cast<int>(std::clamp(std::floor(coordinate / spacing), 0.0f, lastCell));
	};

	const int iMin = toCell(boundsMin.x), iMax = toCell(boundsMax.x);
	const int jMin = toCell(boundsMin.z), jMax = toCell(boundsMax.z);
	for (int i = iMin; i <= iMax; i++)
	{
		for (int j = jMin; j <= jMax; j++)
		{
			visit(TerrainCellTriangle(terrain, i, j, false));
			visit(TerrainCellTriangle(terrain, i, j, true));
		}
	}
}

CollisionInfo Collisions::SphereVsSphere(const Sphere& a, const Sphere& b)
{
	const glm::vec3 diff = a.center - b.center;
	const float radiusSum = a.radius + b.radius;
	const float distanceSq = glm::dot(diff, diff);
	if (distanceSq > radiusSum * radiusSum)
		return {};

	const float distance = std::sqrt(distanceSq);
	const glm::vec3 normal = distance > kEpsilon ? diff / distance : glm::vec3(0.0f, 1.0f, 0.0f);
	return { true, normal, radiusSum - distance };
}

CollisionInfo Collisions::SphereVsCapsule(const Sphere& sphere, const Capsule& capsule)
{
	const glm::vec3 closest = ClosestPointOnSegment(sphere.center, capsule.a, capsule.b);
	return SphereVsSphere(sphere, Sphere{ closest, capsule.radius });
}

CollisionInfo Collisions::CapsuleVsCapsule(const Capsule& a, const Capsule& b)
{
	glm::vec3 onA, onB;
	ClosestPointsBetweenSegments(a.a, a.b, b.a, b.b, onA, onB);
	return SphereVsSphere(Sphere{ onA, a.radius }, Sphere{ onB, b.radius });
}

CollisionInfo Collisions::SphereVsTerrain(const Sphere& sphere, const TerrainGenerator& terrain)
{
	CollisionInfo best = PointBelowTerrain(sphere.center, sphere.radius, terrain);

	const glm::vec3 extent(sphere.radius);
	ForEachTerrainTriangle(terrain, sphere.center - extent, sphere.center + extent,
		[&](const Triangle& triangle) { KeepDeepest(best, SphereVsTriangle(sphere, triangle)); });
	return best;
}

CollisionInfo Collisions::CapsuleVsTerrain(const Capsule& capsule, const TerrainGenerator& terrain)
{
	CollisionInfo best = PointBelowTerrain(capsule.a, capsule.radius, terrain);
	KeepDeepest(best, PointBelowTerrain(capsule.b, capsule.radius, terrain));

	const glm::vec3 extent(capsule.radius);
	ForEachTerrainTriangle(terrain, glm::min(capsule.a, capsule.b) - extent, glm::max(capsule.a, capsule.b) + extent,
		[&](const Triangle& triangle) { KeepDeepest(best, CapsuleVsTriangle(capsule, triangle)); });
	return best;
}

Collisions::Triangle Collisions::TerrainCellTriangle(const TerrainGenerator& terrain, int i, int j, bool secondHalf)
{
	const glm::vec3 p10 = TerrainVertex(terrain, i + 1, j);
	const glm::vec3 p01 = TerrainVertex(terrain, i, j + 1);
	if (!secondHalf)
		return MakeTriangle(TerrainVertex(terrain, i, j), p01, p10);
	return MakeTriangle(p10, p01, TerrainVertex(terrain, i + 1, j + 1));
}

glm::vec3 Collisions::TerrainVertex(const TerrainGenerator& terrain, int i, int j)
{
	const float spacing = terrain.GetSpaceBetweenPoints();
	return glm::vec3(i * spacing, terrain.HeightAt(i, j), j * spacing);
}

CollisionInfo Collisions::PointBelowTerrain(const glm::vec3& point, float radius, const TerrainGenerator& terrain)
{
	const float size = terrain.GetTerrainSize();
	if (point.x < 0.0f || point.z < 0.0f || point.x > size || point.z > size)
		return {};

	const float spacing = terrain.GetSpaceBetweenPoints();
	const int lastCell = terrain.GetGridSideSize() - 2;
	const float gridX = point.x / spacing;
	const float gridZ = point.z / spacing;
	const int i = std::min(static_cast<int>(gridX), lastCell);
	const int j = std::min(static_cast<int>(gridZ), lastCell);

	const bool secondHalf = (gridX - i) + (gridZ - j) > 1.0f;
	const Triangle triangle = TerrainCellTriangle(terrain, i, j, secondHalf);

	const float height = glm::dot(point - triangle.a, triangle.normal);
	if (height >= 0.0f)
		return {};
	return { true, triangle.normal, radius - height };
}

Collisions::Triangle Collisions::MakeTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c)
{
	return { a, b, c, glm::normalize(glm::cross(b - a, c - a)) };
}

CollisionInfo Collisions::SphereVsTriangle(const Sphere& sphere, const Triangle& triangle)
{
	const float height = glm::dot(sphere.center - triangle.a, triangle.normal);
	if (height < 0.0f || height > sphere.radius)
		return {};

	const glm::vec3 closest = ClosestPointOnTriangle(sphere.center, triangle);
	const glm::vec3 diff = sphere.center - closest;
	const float distanceSq = glm::dot(diff, diff);
	if (distanceSq > sphere.radius * sphere.radius)
		return {};

	const float distance = std::sqrt(distanceSq);
	const glm::vec3 normal = distance > kEpsilon ? diff / distance : triangle.normal;
	return { true, normal, sphere.radius - distance };
}

CollisionInfo Collisions::CapsuleVsTriangle(const Capsule& capsule, const Triangle& triangle)
{
	const float heightA = glm::dot(capsule.a - triangle.a, triangle.normal);
	const float heightB = glm::dot(capsule.b - triangle.a, triangle.normal);
	if (heightA < 0.0f && heightB < 0.0f)
		return {}; 
	if (std::min(heightA, heightB) > capsule.radius)
		return {}; 

	if (heightA * heightB < 0.0f)
	{
		const float t = heightA / (heightA - heightB);
		const glm::vec3 crossing = capsule.a + t * (capsule.b - capsule.a);
		const glm::vec3 offset = crossing - ClosestPointOnTriangle(crossing, triangle);
		if (glm::dot(offset, offset) <= kEpsilon)
			return { true, triangle.normal, capsule.radius - std::min(heightA, heightB) };
	}

	glm::vec3 onSegment = capsule.a;
	glm::vec3 onTriangle = ClosestPointOnTriangle(capsule.a, triangle);
	glm::vec3 diff = onSegment - onTriangle;
	float bestDistanceSq = glm::dot(diff, diff);
	auto consider = [&](const glm::vec3& segmentPoint, const glm::vec3& trianglePoint)
	{
		const glm::vec3 candidate = segmentPoint - trianglePoint;
		const float distanceSq = glm::dot(candidate, candidate);
		if (distanceSq < bestDistanceSq)
		{
			bestDistanceSq = distanceSq;
			onSegment = segmentPoint;
			onTriangle = trianglePoint;
		}
	};

	consider(capsule.b, ClosestPointOnTriangle(capsule.b, triangle));
	const glm::vec3 corners[3] = { triangle.a, triangle.b, triangle.c };
	for (int k = 0; k < 3; k++)
	{
		glm::vec3 segmentPoint, edgePoint;
		ClosestPointsBetweenSegments(capsule.a, capsule.b, corners[k], corners[(k + 1) % 3], segmentPoint, edgePoint);
		consider(segmentPoint, edgePoint);
	}

	if (bestDistanceSq > capsule.radius * capsule.radius)
		return {};

	const float distance = std::sqrt(bestDistanceSq);
	if (distance <= kEpsilon)
		return { true, triangle.normal, capsule.radius };

	const glm::vec3 normal = (onSegment - onTriangle) / distance;
	if (glm::dot(normal, triangle.normal) < 0.0f)
		return {}; 
	return { true, normal, capsule.radius - distance };
}

glm::vec3 Collisions::ClosestPointOnSegment(const glm::vec3& p, const glm::vec3& a, const glm::vec3& b)
{
	const glm::vec3 ab = b - a;
	const float lengthSq = glm::dot(ab, ab);
	if (lengthSq <= kEpsilon)
		return a;
	const float t = std::clamp(glm::dot(p - a, ab) / lengthSq, 0.0f, 1.0f);
	return a + t * ab;
}

void Collisions::ClosestPointsBetweenSegments(const glm::vec3& p1, const glm::vec3& q1, const glm::vec3& p2, const glm::vec3& q2,
	glm::vec3& closest1, glm::vec3& closest2)
{
	const glm::vec3 d1 = q1 - p1;
	const glm::vec3 d2 = q2 - p2;
	const glm::vec3 r = p1 - p2;
	const float a = glm::dot(d1, d1);
	const float e = glm::dot(d2, d2);
	const float f = glm::dot(d2, r);

	float s = 0.0f, t = 0.0f;
	if (a <= kEpsilon && e <= kEpsilon)
	{
		// both segments are points
	}
	else if (a <= kEpsilon)
	{
		t = std::clamp(f / e, 0.0f, 1.0f);
	}
	else
	{
		const float c = glm::dot(d1, r);
		if (e <= kEpsilon)
		{
			s = std::clamp(-c / a, 0.0f, 1.0f);
		}
		else
		{
			const float b = glm::dot(d1, d2);
			const float denominator = a * e - b * b; // 0 when the segments are parallel
			s = denominator > kEpsilon ? std::clamp((b * f - c * e) / denominator, 0.0f, 1.0f) : 0.0f;
			t = (b * s + f) / e;
			if (t < 0.0f)
			{
				t = 0.0f;
				s = std::clamp(-c / a, 0.0f, 1.0f);
			}
			else if (t > 1.0f)
			{
				t = 1.0f;
				s = std::clamp((b - c) / a, 0.0f, 1.0f);
			}
		}
	}

	closest1 = p1 + d1 * s;
	closest2 = p2 + d2 * t;
}

glm::vec3 Collisions::ClosestPointOnTriangle(const glm::vec3& p, const Triangle& triangle)
{
	const glm::vec3& a = triangle.a;
	const glm::vec3& b = triangle.b;
	const glm::vec3& c = triangle.c;
	const glm::vec3 ab = b - a;
	const glm::vec3 ac = c - a;

	const glm::vec3 ap = p - a;
	const float d1 = glm::dot(ab, ap);
	const float d2 = glm::dot(ac, ap);
	if (d1 <= 0.0f && d2 <= 0.0f)
		return a;

	const glm::vec3 bp = p - b;
	const float d3 = glm::dot(ab, bp);
	const float d4 = glm::dot(ac, bp);
	if (d3 >= 0.0f && d4 <= d3)
		return b;

	const float vc = d1 * d4 - d3 * d2;
	if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
		return a + ab * (d1 / (d1 - d3));

	const glm::vec3 cp = p - c;
	const float d5 = glm::dot(ab, cp);
	const float d6 = glm::dot(ac, cp);
	if (d6 >= 0.0f && d5 <= d6)
		return c;

	const float vb = d5 * d2 - d1 * d6;
	if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
		return a + ac * (d2 / (d2 - d6));

	const float va = d3 * d6 - d5 * d4;
	if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
		return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));

	const float denominator = 1.0f / (va + vb + vc);
	return a + ab * (vb * denominator) + ac * (vc * denominator);
}

void Collisions::KeepDeepest(CollisionInfo& best, const CollisionInfo& candidate)
{
	if (candidate.hit && (!best.hit || candidate.depth > best.depth))
		best = candidate;
}
