#include "EntityFactory.h"


EntityFactory::EntityFactory(entt::registry& registry) : registry(registry) {}

void EntityFactory::MakeBogey(entt::entity entity)
{
	registry.emplace<Position>(entity, glm::vec3(0.0f, 0.0f, 0.0f));
	registry.emplace<Target>(entity, entt::entity{ entt::null });
	registry.emplace<VisionRange>(entity, 500.0f);
}

void EntityFactory::MakePlane(entt::entity entity)
{
	MakeBogey(entity);
	registry.emplace<Rotation>(entity, glm::vec3(0.0f, 0.0f, 0.0f));
	registry.emplace<Orientation>(entity, glm::quat(1.0f, 0.0f, 0.0f, 0.0f)); 
	registry.emplace<RotationChangeRate>(entity, 1.5f);
	registry.emplace<ControlInput>(entity, glm::vec3(0.0f, 0.0f, 0.0f));
	registry.emplace<Speed>(entity, 10.0f);
	registry.emplace<WantedSpeed>(entity, 10.0f);
	registry.emplace<SpeedChangeRate>(entity, 10.0f);
	registry.emplace<FlareCount>(entity, 5);
	registry.emplace<GunBulletTTL>(entity, 1000.0f);
	registry.emplace<MissleTTL>(entity, 5000.0f);
	registry.emplace<MissleLockRange>(entity, 250.0f);
	registry.emplace<FlareCooldown>(entity, 5000);
	registry.emplace<ModelRenderer>(entity, Model("./models/jet/jet.obj"), JetFix(), true, glm::vec3(0.55f, 0.57f, 0.6f));

	registry.emplace<Collider>(entity, ColliderShape::Capsule, 0.5f, 3.5f);
	registry.emplace<Health>(entity, 100);
	registry.emplace<FlyableFlag>(entity);

	registry.emplace<Gun>(entity);
	registry.emplace<MissileLauncher>(entity);

	const Trail contrail{ .color = glm::vec3(1.0f), .width = 0.15f, .lifetime = 1.5f, .spacing = 2.0f };
	AttachTrail(entity, glm::vec3(-2.2f, 0.0f, 0.5f), contrail);
	AttachTrail(entity, glm::vec3(2.2f, 0.0f, 0.5f), contrail);
}

void EntityFactory::MakeSAM(entt::entity entity, bool isEnemy)
{
	MakeBogey(entity);
	registry.emplace<MissleTTL>(entity, 7000.0f);
	registry.emplace<MissleLockRange>(entity, 200.0f);
	registry.emplace<ModelRenderer>(entity, Model("./models/sam/sam.obj"), SamFix(), true, glm::vec3(0.22f, 0.42f, 0.16f));
	registry.emplace<Collider>(entity, ColliderShape::Capsule, 1.0f, 4.0f, glm::vec3(0.0f, 1.0f, 0.0f));
	registry.emplace<Health>(entity, 20);
	if (isEnemy)
		registry.emplace<EnemyFlag>(entity);
	registry.emplace<SAMFlag>(entity);
	registry.emplace<MissileLauncher>(entity, false, 20.f);
}

void EntityFactory::MakeAAG(entt::entity entity, bool isEnemy)
{
	MakeBogey(entity);
	registry.emplace<GunBulletTTL>(entity, 1000.0f);
	registry.emplace<ModelRenderer>(entity, Model("./models/turret/Laser_Gun_Tower-(Wavefront OBJ).obj"), TurretFix());
	registry.emplace<Collider>(entity, ColliderShape::Sphere, 2.5f, 0.0f, glm::vec3(0.0f, 2.5f, 0.0f));
	registry.emplace<Health>(entity, 20);
	if (isEnemy)
		registry.emplace<EnemyFlag>(entity);

	registry.emplace<Turret>(entity);
	registry.emplace<Gun>(entity, false, 0.3f);   
}

void EntityFactory::MakePlayer(entt::entity entity)
{
	MakePlane(entity);
	registry.emplace<PlayerFlag>(entity);
}

void EntityFactory::MakeAIPlane(entt::entity entity, bool isEnemy)
{
	MakePlane(entity);
	registry.emplace<AIPlaneFlag>(entity);
	registry.emplace<PlaneAI>(entity);          
	if (isEnemy)
		registry.emplace<EnemyFlag>(entity);
}

void EntityFactory::MakeMissle(entt::entity entity, bool isEnemy)
{
	MakeBogey(entity);
	registry.emplace<MissleFlag>(entity);
	if (isEnemy)
		registry.emplace<EnemyFlag>(entity);

	registry.emplace<Collider>(entity, ColliderShape::Capsule, 0.3f, 1.5f);
	registry.emplace<ModelRenderer>(entity, Model("./models/missle/missle.obj"), MissleFix(), true, glm::vec3(0.06f));
	registry.emplace<Health>(entity, 1);

	registry.emplace<Orientation>(entity, glm::quat(1.0f, 0.0f, 0.0f, 0.0f));
	registry.emplace<Speed>(entity, 80.0f);                 
	registry.emplace<RotationChangeRate>(entity, 1.2f);
	registry.emplace<Seeker>(entity);
	registry.emplace<MissleTTL>(entity, 5000.0f);           
	registry.emplace<Damage>(entity, 30);
	registry.emplace<Owner>(entity, entt::entity{ entt::null });
	registry.emplace<FlyableFlag>(entity);                  

	AttachTrail(entity, glm::vec3(0.0f, 0.0f, 1.1f),   
		Trail{ .color = glm::vec3(0.85f), .width = 0.6f, .lifetime = 3.0f, .spacing = 1.0f, .growth = 3.0f });
}

void EntityFactory::MakeProjectile(entt::entity entity)
{
	registry.emplace<Position>(entity, glm::vec3(0.0f));
	registry.emplace<Orientation>(entity, glm::quat(1.0f, 0.0f, 0.0f, 0.0f));
	registry.emplace<GunBulletTTL>(entity, 1000.0f);   
	registry.emplace<Damage>(entity, 10);
	registry.emplace<Owner>(entity, entt::entity{ entt::null });
	registry.emplace<Health>(entity, 1);
	registry.emplace<Collider>(entity, ColliderShape::Capsule, 0.2f, 0.0f); 
	registry.emplace<ModelRenderer>(entity, Model("./models/projectile/projectile.obj"), ProjectileFix(),
		true, glm::vec3(1.0f, 0.85f, 0.2f), 1.0f);
	registry.emplace<PointLight>(entity, glm::vec3(1.0f, 0.8f, 0.3f), 18.0f, 2.0f);
	registry.emplace<ProjectileFlag>(entity);
	registry.emplace<FlyableFlag>(entity);              
	registry.emplace<Speed>(entity, kBulletSpeed);
}

glm::mat4 EntityFactory::ProjectileFix()
{
	return glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1, 0, 0));
}

void EntityFactory::AttachTrail(entt::entity parent, const glm::vec3& offset, const Trail& look)
{
	const entt::entity trail = registry.create();
	registry.emplace<TrailSource>(trail, parent, offset);
	registry.emplace<Trail>(trail, look);
}

glm::mat4 EntityFactory::JetFix()
{
	const glm::vec3 centre(0,0,0); 
	const float scale = 0.6f;                       
	const float yawFix = glm::radians(180.0f);         
	return glm::rotate(glm::mat4(1.0f), yawFix, glm::vec3(0, 1, 0))
		* glm::scale(glm::mat4(1.0f), glm::vec3(scale))
		* glm::translate(glm::mat4(1.0f), -centre);
}

glm::mat4 EntityFactory::TurretFix()
{
	const glm::vec3 baseCentre(-5.42f, 0.0f, 0.0f);
	const float scale = 0.08f;
	return glm::scale(glm::mat4(1.0f), glm::vec3(scale))
		* glm::translate(glm::mat4(1.0f), -baseCentre);
}

glm::mat4 EntityFactory::SamFix()
{
	const float scale = 0.7f;
	const float pitchFix = glm::radians(90.0f);
	return glm::rotate(glm::mat4(1.0f), pitchFix, glm::vec3(1, 0, 0))
		* glm::scale(glm::mat4(1.0f), glm::vec3(scale));
}

glm::mat4 EntityFactory::MissleFix()
{
	const float scale = 0.9f;
	return glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1, 0, 0))
		* glm::scale(glm::mat4(1.0f), glm::vec3(scale));
}