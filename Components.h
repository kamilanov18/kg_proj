#pragma once
#include "entt.hpp"
#include <glm/ext/vector_float3.hpp>
#include <glm/gtc/quaternion.hpp>
#include "Model.h"
#include <deque>

inline constexpr float kBulletSpeed = 300.0f;
inline constexpr float kCloudBottom = 250.0f;
inline constexpr float kCloudTop = 420.0f;

enum class ColliderShape { Sphere, Capsule };

struct Collider {
	ColliderShape shape = ColliderShape::Sphere;
	float radius = 1.0f;
	float length = 0.0f;              
	glm::vec3 offset{ 0.0f };
};

struct Position {
	glm::vec3 value;
};

struct Rotation {
	glm::vec3 value;
};

struct Orientation {
	glm::quat value;
};

struct RotationChangeRate {
	float value;
};

struct ControlInput {
	glm::vec3 value;
};

struct Speed {
	float value;
};

struct SpeedChangeRate {
	float value;
};

struct WantedSpeed {
	float value;
};

struct Target {
	entt::entity entity;
};

struct VisionRange {
	float value;
};

struct MissleLockRange {
	float value;
};

struct MissleTTL {
	float value;
};

struct GunBulletTTL {
	float value;
};

struct FlareCount {
	int value;
};

struct FlareCooldown {
	int value;
};

struct Health {
	int value;
};

struct ModelRenderer {
	Model model;                     
	glm::mat4 localTransform{ 1.0f };
	bool overrideColor = false;      
	glm::vec3 color{ 1.0f };
	float emissive = 0.0f;          
};

struct Explosion {
	float age = 0.0f;
	float duration = 0.6f;   
	float size = 15.0f;      
};

struct Damage {
	int value;
};

struct Owner {
	entt::entity entity;
};

struct Gun {
	bool triggerHeld = false;
	float fireInterval = 0.1f;   
	float cooldown = 0.0f;       
};

struct MissileLauncher {
	bool triggerHeld = false;
	float fireInterval = 2.0f;  
	float cooldown = 0.0f;
};

struct Turret {
	glm::quat aim{ 1.0f, 0.0f, 0.0f, 0.0f };  
	float muzzleHeight = 4.0f;               
	float range = 300.0f;                    
	float spread = 0.01f;                    
};

enum class AIState { Patrol, Combat, GroundAttack, Dodge };

struct PlaneAI {
	AIState state = AIState::Patrol;
	glm::vec3 dodgeDirection{ 0.0f, 0.0f, -1.0f };
	float dodgeTimer = 0.0f;      
	float underFireTimer = 0.0f;  
	float breakOffTimer = 0.0f;  
};

struct TrailPoint {
	glm::vec3 position;
	float age = 0.0f;
};

struct Trail {
	std::deque<TrailPoint> points;
	glm::vec3 color{ 1.0f };
	float width = 0.3f;        
	float lifetime = 2.0f;     
	float spacing = 1.5f;      
	float growth = 0.0f;       
};

struct TrailSource {
	entt::entity parent;
	glm::vec3 localOffset{ 0.0f };
};

struct Seeker {
	float halfAngle = glm::radians(50.0f);
	float armDelay = 1.0f;     
	float age = 0.0f;
};

struct PointLight {
	glm::vec3 color{ 1.0f };
	float radius = 20.0f;            
	float intensity = 1.0f;
};


struct PlayerFlag {};
struct FlyableFlag {};
struct AIPlaneFlag {};
struct MissleFlag {};
struct EnemyFlag {};
struct CameraFlag {};
struct ProjectileFlag {};
struct SAMFlag {};