#pragma once
#include "Components.h"
#include "EventList.h"
#include "entt.hpp"
#include <glm/geometric.hpp>
#include "SpatialHash.h"
#include "Collisions.h"
#include "EntityFactory.h"
#include "Camera.h"
#include "glm/ext/vector_float3.hpp"

struct Contact {
	entt::entity a, b;
	CollisionInfo info;
};

class Systems
{
public:
	Systems(entt::registry& registry, TerrainGenerator& terrain, EntityFactory& entityFactory, const Camera& camera);
	void Update(float dt);

	void UpdateCamera();
	void UpdatePosition(float dt);
	std::vector<Contact> UpdateCollisions();
	void CheckDeath();
	void UpdateExplosions(float dt);
	void UpdateMissiles(float dt);
	void UpdateProjectiles(float dt);
	void UpdateGuns(float dt);
	void UpdateTargeting();
	void UpdateMissileLaunchers(float dt);
	void UpdateAATurrets();
	void UpdateSAMs();
	void UpdatePlaneAI(float dt);
	void UpdateTrails(float dt);

	void BindInput(EventList& events);
private:
	void OnPitchChanged(float value);
	void OnYawChanged(float value);
	void OnRollChanged(float value);
	void OnThrottleChanged(float value);
	void OnMainWeaponHeld(bool held);
	void OnTargetChanged();
	void OnSecondaryWeaponHeld(bool held);

	void ResolveCollisions(const std::vector<Contact>& contacts);
	void KillIfFlyable(entt::entity entity);
	bool HandleMissileHit(entt::entity missile, entt::entity other);
	bool HandleProjectileHit(entt::entity projectile, entt::entity other);
	void FireBullet(entt::entity shooter);
	bool HasMissileLock(entt::entity shooter) const;
	void FireMissile(entt::entity shooter);
	glm::vec3 BoidsDirection(entt::entity self, const glm::vec3& position, const glm::vec3& forward) const;

	std::vector<entt::entity> BuildTargetOrder(const glm::vec3& playerPos) const;
	entt::entity FindNearestHostilePlane(entt::entity shooter, const glm::vec3& from, float range,
		float maxAltitude = std::numeric_limits<float>::max()) const;	
	entt::entity FindNearestHostileGround(entt::entity shooter, const glm::vec3& from, float range) const;

	entt::registry& registry;
	TerrainGenerator& terrain;
	SpatialHash spatialHash{ 16.0f };
	SpatialHash boidsHash{ 120.0f };
	EntityFactory& entityFactory;
	const Camera& camera;
};