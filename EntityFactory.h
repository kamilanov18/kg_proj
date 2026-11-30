#pragma once

#include "Components.h"

class EntityFactory
{
public:
	EntityFactory(entt::registry&);
	void MakeBogey(entt::entity entity);
	void MakePlane(entt::entity entity);
	void MakeSAM(entt::entity entity, bool isEnemy);
	void MakeAAG(entt::entity entity, bool isEnemy);
	void MakePlayer(entt::entity entity);
	void MakeAIPlane(entt::entity entity, bool isEnemy);
	void MakeMissle(entt::entity entity, bool isEnemy);
	void MakeProjectile(entt::entity entity);
private:
	glm::mat4 JetFix();
	glm::mat4 MissleFix();
	glm::mat4 TurretFix();
	glm::mat4 SamFix();
	glm::mat4 ProjectileFix();
	void AttachTrail(entt::entity parent, const glm::vec3& offset, const Trail& look);
	entt::registry& registry;
};