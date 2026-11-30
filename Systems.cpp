#include "Systems.h"
#include "FlightMath.h"
#include <algorithm>
#include "Collisions.h"
#include <unordered_set>
#include <cmath>   
#include "TerrainGenerator.h"
#include <unordered_map>   
#include <cstdlib>         

using namespace flight;

// private methods for this cpp file that are not supposed to be in the class
namespace {
    constexpr float kFollowDistance = 10.0f;
    constexpr float kFollowHeight = 4.0f;
    constexpr float kMinSpeed = 5.0f;   // throttle 0
    constexpr float kMaxSpeed = 60.0f;  // throttle 1

    struct WorldCollider {
        bool isCapsule;
        Sphere sphere;
        Capsule capsule;
        glm::vec3 boundsMin, boundsMax;
    };

    WorldCollider MakeWorldCollider(const Position& pos, const Orientation* orientation, const Collider& collider)
    {
        const glm::quat q = orientation ? orientation->value : glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        const glm::vec3 centre = pos.value + q * collider.offset;
        const glm::vec3 r(collider.radius);

        WorldCollider w{};
        w.isCapsule = collider.shape == ColliderShape::Capsule;
        if (w.isCapsule)
        {
            const glm::vec3 half = q * kForward * (collider.length * 0.5f);
            w.capsule = { centre - half, centre + half, collider.radius };
            w.boundsMin = glm::min(w.capsule.a, w.capsule.b) - r;
            w.boundsMax = glm::max(w.capsule.a, w.capsule.b) + r;
        }
        else
        {
            w.sphere = { centre, collider.radius };
            w.boundsMin = centre - r;
            w.boundsMax = centre + r;
        }
        return w;
    }

    CollisionInfo TestPair(const WorldCollider& a, const WorldCollider& b)
    {
        if (!a.isCapsule && !b.isCapsule) return Collisions::SphereVsSphere(a.sphere, b.sphere);
        if (!a.isCapsule)                 return Collisions::SphereVsCapsule(a.sphere, b.capsule);
        if (!b.isCapsule)
        {
            CollisionInfo info = Collisions::SphereVsCapsule(b.sphere, a.capsule);
            info.normal = -info.normal;
            return info;
        }
        return Collisions::CapsuleVsCapsule(a.capsule, b.capsule);
    }

    bool InterceptTime(const glm::vec3& D, const glm::vec3& V, float bulletSpeed, float& t)
    {
        const float a = glm::dot(V, V) - bulletSpeed * bulletSpeed;
        const float b = 2.0f * glm::dot(D, V);
        const float c = glm::dot(D, D);

        if (std::abs(a) < 1e-6f)                 
        {
            if (std::abs(b) < 1e-6f)
                return false;
            t = -c / b;
            return t > 0.0f;
        }

        const float discriminant = b * b - 4.0f * a * c;
        if (discriminant < 0.0f)
            return false;
        const float root = std::sqrt(discriminant);
        const float t1 = (-b - root) / (2.0f * a);
        const float t2 = (-b + root) / (2.0f * a);

        t = (t1 > 0.0f && (t2 <= 0.0f || t1 < t2)) ? t1 : t2;
        return t > 0.0f;
    }

    float RandomSigned() { return static_cast<float>(std::rand()) / RAND_MAX * 2.0f - 1.0f; }

    constexpr float kNeighborRadius = 120.0f;   
    constexpr float kSeparationRadius = 25.0f;
    constexpr float kSeparationWeight = 2.5f;
    constexpr float kAlignmentWeight = 1.0f;
    constexpr float kCohesionWeight = 0.6f;
    constexpr float kMinAltitude = 60.0f;       
    constexpr float kMaxAltitude = 400.0f;      
    constexpr float kMapMargin = 50.0f;
    constexpr float kGroundClearance = 25.0f;
    constexpr float kDodgeTriggerDistance = 200.0f;
    constexpr float kGunRange = 300.0f;
    constexpr float kGunConeCos = 0.9976f;
    constexpr float kBulletThreatRadius = 40.0f;   
    constexpr float kUnderFireDuration = 1.5f;     
    constexpr float kBreakOffDistance = 80.0f;     
    constexpr float kMinAttackAltitude = 35.0f;    
    constexpr float kBreakOffDuration = 3.0f;      
    constexpr float kMaxBank = glm::radians(70.0f);
    constexpr float kYawRateScale = 0.35f;

    float WrapAngle(float a)
    {
        while (a > glm::pi<float>())  a -= glm::two_pi<float>();
        while (a < -glm::pi<float>()) a += glm::two_pi<float>();
        return a;
    }

    float GroundHeight(const TerrainGenerator& terrain, float x, float z)
    {
        const float spacing = terrain.GetSpaceBetweenPoints();
        const int last = terrain.GetGridSideSize() - 1;
        const float gx = std::clamp(x / spacing, 0.0f, static_cast<float>(last));
        const float gz = std::clamp(z / spacing, 0.0f, static_cast<float>(last));
        const int i = std::min(static_cast<int>(gx), last - 1);
        const int j = std::min(static_cast<int>(gz), last - 1);
        const float fx = gx - i, fz = gz - j;
        const float h = glm::mix(glm::mix(terrain.HeightAt(i, j), terrain.HeightAt(i + 1, j), fx),
            glm::mix(terrain.HeightAt(i, j + 1), terrain.HeightAt(i + 1, j + 1), fx), fz);
        return std::max(h, terrain.GetWaterHeight());
    }

    bool HitsGround(const TerrainGenerator& terrain, const glm::vec3& from, const glm::vec3& direction, float distance, float clearance)
    {
        for (float d = 5.0f; d <= distance; d += 5.0f)
        {
            const glm::vec3 p = from + direction * d;
            if (p.y < GroundHeight(terrain, p.x, p.z) + clearance)
                return true;
        }
        return false;
    }

    glm::vec3 StickTowards(const glm::quat& orientation, const glm::vec3& desired)
    {
        const glm::vec3 local = glm::inverse(orientation) * desired;
        const glm::vec3 right = orientation * kRight;
        const glm::vec3 up = orientation * kUp;

        const float yawError = std::atan2(-local.x, -local.z);
        const float pitchError = std::atan2(local.y, std::sqrt(local.x * local.x + local.z * local.z));

        const float targetBank = std::clamp(yawError * 1.5f, -kMaxBank, kMaxBank);
        const float currentBank = std::atan2(right.y, up.y);
        const float roll = std::clamp(WrapAngle(targetBank - currentBank) * 2.0f, -1.0f, 1.0f);

        const float bankedPull = std::abs(yawError) * std::abs(std::sin(currentBank));
        const float pitch = std::clamp(pitchError * 2.0f + bankedPull, -1.0f, 1.0f);

        const float yaw = std::clamp(yawError * 2.0f, -0.4f, 0.4f);

        return { pitch, yaw, roll };
    }

    glm::vec3 PickDodgeDirection(const TerrainGenerator& terrain, const glm::vec3& position, const glm::vec3& forward, float lookahead)
    {
        for (int attempt = 0; attempt < 8; attempt++)
        {
            glm::vec3 direction(RandomSigned(), RandomSigned() * 0.6f, RandomSigned()); 
            if (glm::length(direction) < 1e-3f)
                continue;
            direction = glm::normalize(direction);
            if (!HitsGround(terrain, position, direction, lookahead, kGroundClearance))
                return direction;
        }
        return glm::normalize(glm::vec3(forward.x, 0.0f, forward.z) + kUp * 1.5f);
    }
}


Systems::Systems(entt::registry& registry, TerrainGenerator& terrain, EntityFactory& entityFactory, const Camera& camera) : 
    registry(registry), terrain(terrain), entityFactory(entityFactory), camera(camera)
{
}

void Systems::Update(float dt)
{
    UpdatePlaneAI(dt);
    UpdatePosition(dt);
    UpdateAATurrets();
    UpdateSAMs();
    UpdateGuns(dt);
    UpdateMissileLaunchers(dt);
    UpdateMissiles(dt);
    UpdateProjectiles(dt);
    ResolveCollisions(UpdateCollisions());
    CheckDeath();
    UpdateTargeting();
    UpdateExplosions(dt);
    UpdateTrails(dt);
    UpdateCamera();
}

void Systems::UpdateCamera()
{
    auto players = registry.view<PlayerFlag, Position, Orientation>();
    auto cameras = registry.view<CameraFlag>();
    if (players.begin() == players.end() || cameras.begin() == cameras.end())
        return;

    entt::entity player = players.front();
    entt::entity camera = cameras.front();

    const glm::vec3& playerPos = registry.get<Position>(player).value;
    const glm::quat& playerOrientation = registry.get<Orientation>(player).value;

    glm::vec3 forward = playerOrientation * kForward;
    glm::vec3 up = playerOrientation * kUp;
    glm::vec3 camPos = playerPos - forward * kFollowDistance + up * kFollowHeight;

    registry.emplace_or_replace<Position>(camera, Position{ camPos });
    registry.emplace_or_replace<Orientation>(camera, Orientation{ playerOrientation });
    registry.emplace_or_replace<Target>(camera, Target{ player });
}

void Systems::UpdatePosition(float dt)
{
    auto flyables = registry.view<Speed, const WantedSpeed, const SpeedChangeRate, Orientation,
                                  Rotation, const RotationChangeRate, const ControlInput, Position>();

    flyables.each([dt](Speed& speed, const WantedSpeed& wantedSpeed, const SpeedChangeRate& speedChangeRate,
                       Orientation& orientationComp, Rotation& rotation,
                       const RotationChangeRate& rotationChangeRate,
                       const ControlInput& input, Position& position) {

        float maxDelta = speedChangeRate.value * dt;
        float diff = wantedSpeed.value - speed.value;
        speed.value += std::clamp(diff, -maxDelta, maxDelta);

        glm::vec3 stick = glm::clamp(input.value, glm::vec3(-1.0f), glm::vec3(1.0f));
        glm::vec3 delta = stick * rotationChangeRate.value * dt;
        delta.y *= kYawRateScale;

        glm::quat orientation = orientationComp.value
                              * glm::angleAxis(delta.y, kUp)
                              * glm::angleAxis(delta.x, kRight)
                              * glm::angleAxis(delta.z, kBack);
        orientation = glm::normalize(orientation);
        orientationComp.value = orientation;

        rotation.value = EulerFromQuat(orientation);

        glm::vec3 forward = orientation * kForward;
        position.value += forward * speed.value * dt;
    });
}

std::vector<Contact> Systems::UpdateCollisions()
{
    std::vector<Contact> contacts;
    std::unordered_map<entt::entity, WorldCollider> world;

    spatialHash.Clear();
    auto colliders = registry.view<const Collider, const Position>();
    for (auto [entity, collider, pos] : colliders.each())
    {
        WorldCollider w = MakeWorldCollider(pos, registry.try_get<Orientation>(entity), collider);
        spatialHash.Insert(entity, w.boundsMin, w.boundsMax);
        world.emplace(entity, w);
    }

    std::unordered_set<std::uint64_t> tested; 
    spatialHash.ForEachOccupiedCell([&](const std::vector<entt::entity>& cell)
        {
            for (size_t i = 0; i < cell.size(); ++i)
                for (size_t j = i + 1; j < cell.size(); ++j)
                {
                    entt::entity a = cell[i], b = cell[j];
                    if (a > b) std::swap(a, b);
                    const std::uint64_t pairKey = (std::uint64_t(entt::to_integral(a)) << 32) | entt::to_integral(b);
                    if (!tested.insert(pairKey).second)
                        continue;

                    const WorldCollider& wa = world.at(a);
                    const WorldCollider& wb = world.at(b);
                    if (glm::any(glm::lessThan(wa.boundsMax, wb.boundsMin)) || glm::any(glm::lessThan(wb.boundsMax, wa.boundsMin)))
                        continue;

                    const CollisionInfo info = TestPair(wa, wb);
                    if (info.hit)
                        contacts.push_back({ a, b, info });
                }
        }
    );

    const float waterHeight = terrain.GetWaterHeight();
    for (const auto& [entity, w] : world)
    {
        if (!registry.all_of<FlyableFlag>(entity))
            continue;

        CollisionInfo info = w.isCapsule ? Collisions::CapsuleVsTerrain(w.capsule, terrain)
            : Collisions::SphereVsTerrain(w.sphere, terrain);

        const float lowest = w.isCapsule ? std::min(w.capsule.a.y, w.capsule.b.y) - w.capsule.radius
            : w.sphere.center.y - w.sphere.radius;
        if (lowest <= waterHeight)
        {
            const float depth = waterHeight - lowest;
            if (!info.hit || depth > info.depth)          
                info = { true, glm::vec3(0.0f, 1.0f, 0.0f), depth };
        }

        if (info.hit)
            contacts.push_back({ entity, entt::null, info });
    }

    return contacts;
}

void Systems::CheckDeath()
{
    std::vector<std::pair<entt::entity, glm::vec3>> dead;
    for (auto [entity, health, position] : registry.view<const Health, const Position>().each())
        if (health.value <= 0)
            dead.emplace_back(entity, position.value);

    for (const auto& [entity, position] : dead)
    {
        const bool spawnExplosion = !registry.all_of<ProjectileFlag>(entity);
        registry.destroy(entity);
        if (!spawnExplosion)
            continue;

        const entt::entity boom = registry.create();
        registry.emplace<Position>(boom, position);
        registry.emplace<Explosion>(boom);
    }
}

void Systems::UpdateExplosions(float dt)
{
    std::vector<entt::entity> finished;
    for (auto [entity, explosion] : registry.view<Explosion>().each())
    {
        explosion.age += dt;
        if (explosion.age >= explosion.duration)
            finished.push_back(entity);
    }
    registry.destroy(finished.begin(), finished.end());
}

void Systems::UpdateMissiles(float dt)
{
    auto missiles = registry.view<MissleFlag, Position, Orientation, const Speed,
        const RotationChangeRate, Target, MissleTTL, Health, Seeker>();

    for (auto [entity, position, orientation, speed, turnRate, target, ttl, health, seeker] : missiles.each())
    {
        ttl.value -= dt * 1000.0f;
        if (ttl.value <= 0.0f)
        {
            health.value = 0;
            continue;
        }
        seeker.age += dt;

        glm::vec3 forward = orientation.value * kForward;
        if (registry.valid(target.entity) && registry.all_of<Position>(target.entity))
        {
            const glm::vec3 toTarget = registry.get<Position>(target.entity).value - position.value;
            const float distance = glm::length(toTarget);
            if (distance > 1e-4f)
            {
                const glm::vec3 wanted = toTarget / distance;
                const float angle = std::acos(glm::clamp(glm::dot(forward, wanted), -1.0f, 1.0f));

                if (seeker.age > seeker.armDelay && angle > seeker.halfAngle)
                {
                    target.entity = entt::null;
                }
                else if (angle > 1e-4f)
                {
                    glm::vec3 axis = glm::cross(forward, wanted);
                    if (glm::length(axis) < 1e-6f)
                        axis = orientation.value * kUp;
                    axis = glm::normalize(axis);

                    const float step = std::min(angle, turnRate.value * dt);
                    orientation.value = glm::normalize(glm::angleAxis(step, axis) * orientation.value);
                    forward = orientation.value * kForward;
                }
            }
        }
        position.value += forward * speed.value * dt;
    }
}

void Systems::UpdateProjectiles(float dt)
{
    auto bullets = registry.view<ProjectileFlag, Position, const Orientation, const Speed,
        GunBulletTTL, Health, Collider>();

    for (auto [entity, position, orientation, speed, ttl, health, collider] : bullets.each())
    {
        ttl.value -= dt * 1000.0f;
        if (ttl.value <= 0.0f)
        {
            health.value = 0;           
            continue;
        }

        const auto* owner = registry.try_get<Owner>(entity);
        if (owner && registry.valid(owner->entity) && registry.all_of<Turret>(owner->entity)
            && position.value.y > kCloudBottom)
        {
            health.value = 0;
            continue;
        }

        const float step = speed.value * dt;
        position.value += orientation.value * kForward * step;

        collider.length = step;
        collider.offset = glm::vec3(0.0f, 0.0f, step * 0.5f);
    }
}

void Systems::UpdateGuns(float dt)
{
    std::vector<entt::entity> shooters;
    for (auto [entity, gun] : registry.view<Gun>().each())
    {
        gun.cooldown = std::max(gun.cooldown - dt, 0.0f);
        if (gun.triggerHeld && gun.cooldown <= 0.0f)
        {
            gun.cooldown = gun.fireInterval;
            shooters.push_back(entity);
        }
    }
    for (entt::entity shooter : shooters)
        FireBullet(shooter);
}

void Systems::UpdateTargeting()
{
    auto players = registry.view<PlayerFlag, const Position, Target>();
    if (players.begin() == players.end())
        return;
    const entt::entity player = players.front();
    Target& target = registry.get<Target>(player);
    if (registry.valid(target.entity))
        return;

    const std::vector<entt::entity> order = BuildTargetOrder(registry.get<Position>(player).value);
    target.entity = order.empty() ? entt::null : order.front();
}

void Systems::UpdateMissileLaunchers(float dt)
{
    std::vector<entt::entity> shooters;
    for (auto [entity, launcher] : registry.view<MissileLauncher>().each())
    {
        launcher.cooldown = std::max(launcher.cooldown - dt, 0.0f);
        if (launcher.triggerHeld && launcher.cooldown <= 0.0f && HasMissileLock(entity))
        {
            launcher.cooldown = launcher.fireInterval;
            shooters.push_back(entity);
        }
    }
    for (entt::entity shooter : shooters)
        FireMissile(shooter);
}

void Systems::UpdateAATurrets()
{
    auto turrets = registry.view<Turret, Gun, const Position, const GunBulletTTL>();

    for (auto [entity, turret, gun, position, bulletTtl] : turrets.each())
    {
        gun.triggerHeld = false;
        const bool turretIsEnemy = registry.all_of<EnemyFlag>(entity);
        const glm::vec3 muzzle = position.value + glm::vec3(0.0f, turret.muzzleHeight, 0.0f);

        const entt::entity best = FindNearestHostilePlane(entity, muzzle, turret.range,kCloudBottom);
        if (best == entt::null)
            continue;

        const glm::vec3 targetPos = registry.get<const Position>(best).value;
        const glm::vec3 targetVelocity = registry.get<const Orientation>(best).value * kForward
            * registry.get<const Speed>(best).value;

        float t;
        if (!InterceptTime(targetPos - muzzle, targetVelocity, kBulletSpeed, t))
            continue;
        if (t > bulletTtl.value / 1000.0f)
            continue;

        const glm::vec3 aimPoint = targetPos + targetVelocity * t;
        if (aimPoint.y > kCloudBottom)
            continue;

        glm::vec3 direction = glm::normalize(aimPoint - muzzle);
        direction = glm::normalize(direction + glm::vec3(RandomSigned(), RandomSigned(), RandomSigned()) * turret.spread);

        const glm::vec3 up = std::abs(direction.y) > 0.99f ? glm::vec3(0.0f, 0.0f, 1.0f) : kUp;
        turret.aim = glm::quatLookAt(direction, up);
        gun.triggerHeld = true;
    }
}

void Systems::UpdateSAMs()
{
    auto sams = registry.view<const SAMFlag, MissileLauncher, Target, const Position, const MissleLockRange>();
    for (auto [entity, launcher, target, position, lockRange] : sams.each())
    {
        target.entity = FindNearestHostilePlane(entity, position.value, lockRange.value);
        launcher.triggerHeld = target.entity != entt::null;
    }
}

void Systems::UpdatePlaneAI(float dt)
{
    boidsHash.Clear();
    for (auto [entity, position] : registry.view<const AIPlaneFlag, const Position>().each())
        boidsHash.Insert(entity, position.value, position.value);

    std::unordered_map<entt::entity, float> nearestMissile;
    for (auto [missile, missilePos, missileTarget] : registry.view<const MissleFlag, const Position, const Target>().each())
    {
        if (!registry.valid(missileTarget.entity) || !registry.all_of<Position>(missileTarget.entity))
            continue;
        const float distance = glm::distance(missilePos.value, registry.get<Position>(missileTarget.entity).value);
        auto [it, inserted] = nearestMissile.try_emplace(missileTarget.entity, distance);
        if (!inserted)
            it->second = std::min(it->second, distance);
    }

    for (auto [bullet, bulletPos, bulletOrientation, owner] :
        registry.view<const ProjectileFlag, const Position, const Orientation, const Owner>().each())
    {
        const bool ownerKnown = registry.valid(owner.entity);
        const bool ownerIsEnemy = ownerKnown && registry.all_of<EnemyFlag>(owner.entity);
        const glm::vec3 bulletDir = bulletOrientation.value * kForward;

        boidsHash.ForEachNear(bulletPos.value, kBulletThreatRadius, [&](entt::entity plane)
            {
                if (ownerKnown && registry.all_of<EnemyFlag>(plane) == ownerIsEnemy)
                    return;                                                    
                const glm::vec3 toPlane = registry.get<Position>(plane).value - bulletPos.value;
                if (glm::length(toPlane) > kBulletThreatRadius || glm::dot(toPlane, bulletDir) <= 0.0f)
                    return;                                                    
                if (auto* ai = registry.try_get<PlaneAI>(plane))
                    ai->underFireTimer = kUnderFireDuration;
            });
    }

    auto planes = registry.view<PlaneAI, const Position, const Orientation, const Speed, const VisionRange,
        ControlInput, WantedSpeed, Target, Gun, MissileLauncher>();
    for (auto [entity, ai, position, orientation, speed, vision, input, wantedSpeed, target, gun, launcher] : planes.each())
    {
        const glm::vec3 forward = orientation.value * kForward;
        const float lookahead = std::max(80.0f, speed.value * 3.0f);
        ai.underFireTimer = std::max(ai.underFireTimer - dt, 0.0f);
        ai.breakOffTimer = std::max(ai.breakOffTimer - dt, 0.0f);

        const auto missile = nearestMissile.find(entity);
        const bool missileThreat = missile != nearestMissile.end() && missile->second < kDodgeTriggerDistance;

        entt::entity airTarget = FindNearestHostilePlane(entity, position.value, vision.value);
        entt::entity groundTarget = airTarget == entt::null
            ? FindNearestHostileGround(entity, position.value, vision.value) : entt::null;

        if (missileThreat || ai.underFireTimer > 0.0f) ai.state = AIState::Dodge;
        else if (airTarget != entt::null)              ai.state = AIState::Combat;
        else if (groundTarget != entt::null)           ai.state = AIState::GroundAttack;
        else                                           ai.state = AIState::Patrol;
        target.entity = airTarget != entt::null ? airTarget : groundTarget;   

        gun.triggerHeld = false;
        launcher.triggerHeld = false;
        glm::vec3 desired = forward;
        bool diving = false;      

        switch (ai.state)
        {
        case AIState::Dodge:
            ai.dodgeTimer -= dt;
            if (ai.dodgeTimer <= 0.0f || HitsGround(terrain, position.value, ai.dodgeDirection, lookahead, kGroundClearance))
            {
                ai.dodgeDirection = PickDodgeDirection(terrain, position.value, forward, lookahead);
                ai.dodgeTimer = 0.8f + (RandomSigned() * 0.5f + 0.5f) * 0.7f;
            }
            desired = ai.dodgeDirection;
            wantedSpeed.value = kMaxSpeed;
            break;

        case AIState::Combat:
        {
            const glm::vec3 targetPos = registry.get<Position>(airTarget).value;
            const glm::vec3 targetVelocity = registry.get<Orientation>(airTarget).value * kForward
                * registry.get<Speed>(airTarget).value;
            float t;
            const glm::vec3 aimPoint = InterceptTime(targetPos - position.value, targetVelocity, kBulletSpeed, t)
                ? targetPos + targetVelocity * t : targetPos;
            desired = glm::normalize(aimPoint - position.value);
            gun.triggerHeld = glm::distance(position.value, targetPos) < kGunRange && glm::dot(forward, desired) > kGunConeCos;
            launcher.triggerHeld = true;
            wantedSpeed.value = 45.0f;
            break;
        }

        case AIState::GroundAttack:
        {
            const glm::vec3 aimPoint = registry.get<Position>(groundTarget).value + glm::vec3(0.0f, 2.0f, 0.0f); // centre of the unit
            const float distance = glm::distance(position.value, aimPoint);
            const float altitude = position.value.y - GroundHeight(terrain, position.value.x, position.value.z);

            if (ai.breakOffTimer > 0.0f)
            {
                desired = glm::normalize(glm::vec3(forward.x, 0.0f, forward.z) + kUp);
                wantedSpeed.value = kMaxSpeed;
            }
            else if (distance < kBreakOffDistance || altitude < kMinAttackAltitude)
            {
                ai.breakOffTimer = kBreakOffDuration;   // too close or too low: abort this run
                desired = glm::normalize(glm::vec3(forward.x, 0.0f, forward.z) + kUp);
            }
            else
            {
                desired = glm::normalize(aimPoint - position.value);
                diving = true;
                gun.triggerHeld = distance < kGunRange && glm::dot(forward, desired) > kGunConeCos;
                launcher.triggerHeld = true;
                wantedSpeed.value = 40.0f;
            }
            break;
        }

        case AIState::Patrol:
            desired = BoidsDirection(entity, position.value, forward);
            wantedSpeed.value = 30.0f;
            break;
        }

        const float ground = GroundHeight(terrain, position.value.x, position.value.z);
        const float checkDistance = diving
            ? std::max(0.0f, glm::distance(position.value, registry.get<Position>(groundTarget).value) - kBreakOffDistance)
            : lookahead;
        if (position.value.y < ground + kGroundClearance)
            desired = kUp;
        else if (HitsGround(terrain, position.value, forward, checkDistance, kGroundClearance)
            || (!diving && HitsGround(terrain, position.value, desired, lookahead, kGroundClearance)))
        {
            desired = glm::normalize(glm::vec3(desired.x, 0.0f, desired.z) + kUp * 1.5f);
            if (diving)
                ai.breakOffTimer = kBreakOffDuration;   
        }

        input.value = StickTowards(orientation.value, desired);
    }
}

void Systems::UpdateTrails(float dt)
{
    std::vector<entt::entity> finished;
    for (auto [entity, trail, source] : registry.view<Trail, const TrailSource>().each())
    {
        for (TrailPoint& point : trail.points)
            point.age += dt;
        while (!trail.points.empty() && trail.points.front().age >= trail.lifetime)
            trail.points.pop_front();

        const bool parentAlive = registry.valid(source.parent) && registry.all_of<Position>(source.parent);
        if (!parentAlive)
        {
            if (trail.points.empty())
                finished.push_back(entity);          
            continue;
        }

        const auto* orientation = registry.try_get<Orientation>(source.parent);
        const glm::quat q = orientation ? orientation->value : glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        const glm::vec3 emitter = registry.get<Position>(source.parent).value + q * source.localOffset;

        const size_t n = trail.points.size();
        if (n >= 2 && glm::distance(trail.points[n - 2].position, emitter) < trail.spacing)
        {
            trail.points.back().position = emitter;
            trail.points.back().age = 0.0f;
        }
        else
            trail.points.push_back({ emitter, 0.0f });
    }
    registry.destroy(finished.begin(), finished.end());
}

void Systems::BindInput(EventList& events)
{
    events.GetPitchChangedEvent().Subscribe("systems", &Systems::OnPitchChanged, this);
    events.GetYawChangedEvent().Subscribe("systems", &Systems::OnYawChanged, this);
    events.GetRollChangedEvent().Subscribe("systems", &Systems::OnRollChanged, this);
    events.GetThrottleChangedEvent().Subscribe("systems", &Systems::OnThrottleChanged, this);

    events.GetMainWeaponHeldEvent().Subscribe("systems", &Systems::OnMainWeaponHeld, this);
    events.GetTargetChangedEvent().Subscribe("systems", &Systems::OnTargetChanged, this);
    events.GetSecondaryWeaponHeldEvent().Subscribe("systems", &Systems::OnSecondaryWeaponHeld, this);
}

void Systems::OnPitchChanged(float value)
{
    registry.view<PlayerFlag, ControlInput>().each([value](ControlInput& input) { input.value.x = value; });
}

void Systems::OnYawChanged(float value)
{
    registry.view<PlayerFlag, ControlInput>().each([value](ControlInput& input) { input.value.y = -value; });
}

void Systems::OnRollChanged(float value)
{
    registry.view<PlayerFlag, ControlInput>().each([value](ControlInput& input) { input.value.z = -value; });
}

void Systems::OnThrottleChanged(float value)
{
    registry.view<PlayerFlag, WantedSpeed>().each([value](WantedSpeed& wanted) {
        wanted.value = kMinSpeed + (kMaxSpeed - kMinSpeed) * value;
    });
}

void Systems::ResolveCollisions(const std::vector<Contact>& contacts)
{
    
    for (const Contact& c : contacts)
    {
        if (HandleProjectileHit(c.a, c.b) || HandleProjectileHit(c.b, c.a))
            continue;

        if (HandleMissileHit(c.a, c.b) || HandleMissileHit(c.b, c.a))
            continue;   

        KillIfFlyable(c.a);
        if (c.b == entt::null)
        {
            registry.get<Position>(c.a).value += c.info.normal * c.info.depth;
            continue;
        }
        KillIfFlyable(c.b);

        const bool moveA = registry.all_of<FlyableFlag>(c.a);
        const bool moveB = registry.all_of<FlyableFlag>(c.b);
        if (moveA && moveB)
        {
            registry.get<Position>(c.a).value += c.info.normal * (c.info.depth * 0.5f);
            registry.get<Position>(c.b).value -= c.info.normal * (c.info.depth * 0.5f);
        }
        else if (moveA)
            registry.get<Position>(c.a).value += c.info.normal * c.info.depth;
        else if (moveB)
            registry.get<Position>(c.b).value -= c.info.normal * c.info.depth;
    }
}

void Systems::KillIfFlyable(entt::entity entity)
{
    if (!registry.all_of<FlyableFlag>(entity))
        return;
    if (auto* health = registry.try_get<Health>(entity))
        health->value = 0;
}

bool Systems::HandleMissileHit(entt::entity missile, entt::entity other)
{
    if (missile == entt::null || !registry.all_of<MissleFlag>(missile))
        return false;

    if (const auto* owner = registry.try_get<Owner>(missile); owner && owner->entity == other)
        return true;

    auto& missileHealth = registry.get<Health>(missile);
    if (missileHealth.value <= 0)          
        return true;
    missileHealth.value = 0;               

    if (other != entt::null)               
    {
        const int damage = registry.all_of<Damage>(missile) ? registry.get<Damage>(missile).value : 30;
        if (auto* health = registry.try_get<Health>(other))
            health->value -= damage;
    }
    return true;
}

bool Systems::HandleProjectileHit(entt::entity projectile, entt::entity other)
{
    if (projectile == entt::null || !registry.all_of<Damage>(projectile))
        return false;

    if (const auto* owner = registry.try_get<Owner>(projectile); owner && owner->entity == other)
        return true;

    auto& projectileHealth = registry.get<Health>(projectile);
    if (projectileHealth.value <= 0)        
        return true;
    projectileHealth.value = 0;

    if (other != entt::null)                
        if (auto* health = registry.try_get<Health>(other))
            health->value -= registry.get<Damage>(projectile).value;   
    return true;

}

void Systems::FireBullet(entt::entity shooter)
{
    const glm::vec3 shooterPos = registry.get<Position>(shooter).value;
    glm::quat orientation;
    glm::vec3 muzzle;
    if (const auto* turret = registry.try_get<Turret>(shooter))
    {
        orientation = turret->aim;
        muzzle = shooterPos + glm::vec3(0.0f, turret->muzzleHeight, 0.0f);
    }
    else if (const auto* body = registry.try_get<Orientation>(shooter))
    {
        orientation = body->value;
        muzzle = shooterPos;
    }
    else
        return;

    const auto* ttlPtr = registry.try_get<GunBulletTTL>(shooter);
    const float ttl = ttlPtr ? ttlPtr->value : 1000.0f;

    const entt::entity bullet = registry.create();
    entityFactory.MakeProjectile(bullet);

    registry.replace<Position>(bullet, muzzle + orientation * kForward * 3.0f);
    registry.replace<Orientation>(bullet, Orientation{ orientation });
    registry.replace<Owner>(bullet, Owner{ shooter });
    registry.replace<GunBulletTTL>(bullet, GunBulletTTL{ ttl });
}

bool Systems::HasMissileLock(entt::entity shooter) const
{
    const auto* target = registry.try_get<Target>(shooter);
    const auto* range = registry.try_get<MissleLockRange>(shooter);
    if (!target || !range || !registry.valid(target->entity) || !registry.all_of<Position>(target->entity))
        return false;

    const glm::vec3 shooterPos = registry.get<Position>(shooter).value;
    const glm::vec3 toTarget = registry.get<Position>(target->entity).value - shooterPos;
    if (glm::length(toTarget) > range->value)
        return false;

    if (const auto* orientation = registry.try_get<Orientation>(shooter))
        if (glm::dot(orientation->value * kForward, glm::normalize(toTarget)) < std::cos(glm::radians(50.0f)))
            return false;
    return true;
}

void Systems::FireMissile(entt::entity shooter)
{
    const glm::vec3 shooterPos = registry.get<Position>(shooter).value;
    const Target target = registry.get<Target>(shooter);
    const auto* ttlPtr = registry.try_get<MissleTTL>(shooter);
    const float ttl = ttlPtr ? ttlPtr->value : 5000.0f;
    const bool isEnemy = registry.all_of<EnemyFlag>(shooter);

    glm::quat orientation;
    glm::vec3 launchPos;
    if (const auto* body = registry.try_get<Orientation>(shooter))
    {
        orientation = body->value;
        launchPos = shooterPos + orientation * kForward * 3.0f - orientation * kUp * 0.5f;
    }
    else
    {
        if (!registry.valid(target.entity) || !registry.all_of<Position>(target.entity))
            return;
        launchPos = shooterPos + glm::vec3(0.0f, 3.0f, 0.0f);
        const glm::vec3 toTarget = registry.get<Position>(target.entity).value - launchPos;
        glm::vec3 direction = glm::length(toTarget) > 1e-3f ? glm::normalize(toTarget) + kUp : kUp;
        direction = glm::length(direction) > 1e-3f ? glm::normalize(direction) : kUp;   
        const glm::vec3 up = std::abs(direction.y) > 0.99f ? glm::vec3(0.0f, 0.0f, 1.0f) : kUp;
        orientation = glm::quatLookAt(direction, up);
    }

    const entt::entity missile = registry.create();
    entityFactory.MakeMissle(missile, isEnemy);

    registry.replace<Position>(missile, launchPos);
    registry.replace<Orientation>(missile, Orientation{ orientation });
    registry.replace<Target>(missile, target);
    registry.replace<Owner>(missile, Owner{ shooter });
    registry.replace<MissleTTL>(missile, MissleTTL{ ttl });
}

glm::vec3 Systems::BoidsDirection(entt::entity self, const glm::vec3& position, const glm::vec3& forward) const
{
    const bool selfIsEnemy = registry.all_of<EnemyFlag>(self);
    glm::vec3 separation(0.0f), alignment(0.0f), centre(0.0f);
    int neighbors = 0;

    boidsHash.ForEachNear(position, kNeighborRadius, [&](entt::entity other)
        {
            if (other == self || registry.all_of<EnemyFlag>(other) != selfIsEnemy)
                return;
            const glm::vec3 otherPos = registry.get<Position>(other).value;
            const glm::vec3 offset = otherPos - position;
            const float distance = glm::length(offset);
            if (distance > kNeighborRadius || distance < 1e-3f)
                return;

            if (distance < kSeparationRadius)
                separation -= (offset / distance) * (1.0f - distance / kSeparationRadius);
            alignment += registry.get<Orientation>(other).value * kForward;
            centre += otherPos;
            ++neighbors;
        });

    glm::vec3 steer = forward;                              
    if (neighbors > 0)
    {
        steer += separation * kSeparationWeight;
        steer += glm::normalize(alignment) * kAlignmentWeight;
        const glm::vec3 toCentre = centre / static_cast<float>(neighbors) - position;
        if (glm::length(toCentre) > 1e-3f)
            steer += glm::normalize(toCentre) * kCohesionWeight;
    }

    const float size = terrain.GetTerrainSize();
    if (position.x < kMapMargin || position.x > size - kMapMargin || position.z < kMapMargin || position.z > size - kMapMargin)
        steer += glm::normalize(glm::vec3(size * 0.5f - position.x, 0.0f, size * 0.5f - position.z)) * 2.0f;

    const float floor = GroundHeight(terrain, position.x, position.z) + kMinAltitude;
    if (position.y < floor)        steer.y += 1.0f;
    if (position.y > kMaxAltitude) steer.y -= 1.0f;

    steer.y *= 0.5f;                                        
    return glm::length(steer) > 1e-3f ? glm::normalize(steer) : forward;
}

std::vector<entt::entity> Systems::BuildTargetOrder(const glm::vec3& playerPos) const
{
    struct Candidate { entt::entity entity; float distance; bool onScreen; };
    std::vector<Candidate> candidates;

    auto enemies = registry.view<const EnemyFlag, const Position, const Health>(entt::exclude<MissleFlag, ProjectileFlag>);
    for (auto [entity, position, health] : enemies.each())
        candidates.push_back({ entity, glm::distance(playerPos, position.value), camera.IsOnScreen(position.value) });

    const bool anyOnScreen = std::any_of(candidates.begin(), candidates.end(), [](const Candidate& c) { return c.onScreen; });
    if (anyOnScreen)
        candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [](const Candidate& c) { return !c.onScreen; }),
            candidates.end());

    std::sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) { return a.distance < b.distance; });

    std::vector<entt::entity> order;
    for (const Candidate& c : candidates)
        order.push_back(c.entity);
    return order;
}

entt::entity Systems::FindNearestHostilePlane(entt::entity shooter, const glm::vec3& from, float range, float maxAltitude) const
{
    const bool shooterIsEnemy = registry.all_of<EnemyFlag>(shooter);
    auto planes = registry.view<const FlyableFlag, const Position, const Health>(entt::exclude<MissleFlag, ProjectileFlag>);

    entt::entity best = entt::null;
    float bestDistance = range;
    for (auto [plane, position, health] : planes.each())
    {
        if (registry.all_of<EnemyFlag>(plane) == shooterIsEnemy)
            continue;
        const float distance = glm::distance(from, position.value);
        if (position.value.y > maxAltitude)
            continue;                                        
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = plane;
        }
    }
    return best;
}

entt::entity Systems::FindNearestHostileGround(entt::entity shooter, const glm::vec3& from, float range) const
{
    const bool shooterIsEnemy = registry.all_of<EnemyFlag>(shooter);
    entt::entity best = entt::null;
    float bestDistance = range;
    for (auto [unit, position, health] : registry.view<const Position, const Health>(entt::exclude<FlyableFlag>).each())
    {
        if (registry.all_of<EnemyFlag>(unit) == shooterIsEnemy)
            continue;
        const float distance = glm::distance(from, position.value);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = unit;
        }
    }
    return best;
}

void Systems::OnMainWeaponHeld(bool held)
{
    registry.view<PlayerFlag, Gun>().each([held](Gun& gun) { gun.triggerHeld = held; });

}

void Systems::OnTargetChanged()
{
    auto players = registry.view<PlayerFlag, const Position, Target>();
    if (players.begin() == players.end())
        return;
    const entt::entity player = players.front();
    Target& target = registry.get<Target>(player);

    const std::vector<entt::entity> order = BuildTargetOrder(registry.get<Position>(player).value);
    if (order.empty())
    {
        target.entity = entt::null;
        return;
    }

    auto current = std::find(order.begin(), order.end(), target.entity);
    if (current == order.end() || std::next(current) == order.end())
        target.entity = order.front();
    else
        target.entity = *std::next(current);
}

void Systems::OnSecondaryWeaponHeld(bool held)
{
    registry.view<PlayerFlag, MissileLauncher>().each([held](MissileLauncher& launcher) { launcher.triggerHeld = held; });
}
