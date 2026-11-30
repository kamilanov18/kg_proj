#include "HudRenderer.h"
#include "Components.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <unordered_map>

namespace {
	const glm::vec3 kAllyColor(0.2f, 0.5f, 1.0f);
	const glm::vec3 kEnemyColor(0.0f, 1.0f, 0.0f);
	const glm::vec3 kLockColor(1.0f, 0.0f, 0.0f);
	const glm::vec3 kTgtColor(1.0f, 0.0f, 0.0f);
	const glm::vec3 kTextColor(0.9f, 0.95f, 1.0f);
	const glm::vec3 kWarnColor(1.0f, 0.2f, 0.2f);
	constexpr float kSquareHalfSize = 12.0f;
	constexpr float kLabelScale = 3.0f;    
	constexpr float kTextScale = 4.0f;     
	constexpr float kMargin = 24.0f;       
	constexpr int kLowHealth = 30;
	constexpr float kMissileWarningRange = 600.0f;   
	constexpr float kMissileRingRadius = 110.0f;
	constexpr float kTargetRingRadius = 122.0f;
	const glm::vec3 kRingColor(0.35f, 0.4f, 0.45f);
	const glm::vec3 kTargetArcColor(0.2f, 1.0f, 0.3f);
	constexpr float kCenterDeadZone = 0.08f;

	struct Segment { float x0, y0, x1, y1; };

	const std::vector<Segment>& GlyphSegments(char c)
	{
		static const std::unordered_map<char, std::vector<Segment>> font = {
			{ '0',{ { 0,0,3,0 },{ 3,0,3,5 },{ 3,5,0,5 },{ 0,5,0,0 },{ 0,0,3,5 } } },
			{ '1',{ { 1.5f,0,1.5f,5 },{ 0.5f,4,1.5f,5 },{ 0.5f,0,2.5f,0 } } },
			{ '2',{ { 0,5,3,5 },{ 3,5,3,2.5f },{ 3,2.5f,0,2.5f },{ 0,2.5f,0,0 },{ 0,0,3,0 } } },
			{ '3',{ { 0,5,3,5 },{ 3,5,3,0 },{ 3,0,0,0 },{ 0.5f,2.5f,3,2.5f } } },
			{ '4',{ { 0,5,0,2.5f },{ 0,2.5f,3,2.5f },{ 3,5,3,0 } } },
			{ '5',{ { 3,5,0,5 },{ 0,5,0,2.5f },{ 0,2.5f,3,2.5f },{ 3,2.5f,3,0 },{ 3,0,0,0 } } },
			{ '6',{ { 3,5,0,5 },{ 0,5,0,0 },{ 0,0,3,0 },{ 3,0,3,2.5f },{ 3,2.5f,0,2.5f } } },
			{ '7',{ { 0,5,3,5 },{ 3,5,1,0 } } },
			{ '8',{ { 0,0,3,0 },{ 3,0,3,5 },{ 3,5,0,5 },{ 0,5,0,0 },{ 0,2.5f,3,2.5f } } },
			{ '9',{ { 3,2.5f,0,2.5f },{ 0,2.5f,0,5 },{ 0,5,3,5 },{ 3,5,3,0 },{ 3,0,0,0 } } },
			{ 'A',{ { 0,0,0,4 },{ 0,4,1.5f,5 },{ 1.5f,5,3,4 },{ 3,4,3,0 },{ 0,2.5f,3,2.5f } } },
			{ 'B',{ { 0,0,0,5 },{ 0,5,2,5 },{ 2,5,3,4.2f },{ 3,4.2f,2,2.5f },{ 0,2.5f,2,2.5f },{ 2,2.5f,3,1.2f },{ 3,1.2f,2,0 },{ 2,0,0,0 } } },
			{ 'C',{ { 3,5,0,5 },{ 0,5,0,0 },{ 0,0,3,0 } } },
			{ 'D',{ { 0,0,0,5 },{ 0,5,2,5 },{ 2,5,3,4 },{ 3,4,3,1 },{ 3,1,2,0 },{ 2,0,0,0 } } },
			{ 'E',{ { 3,5,0,5 },{ 0,5,0,0 },{ 0,0,3,0 },{ 0,2.5f,2,2.5f } } },
			{ 'F',{ { 3,5,0,5 },{ 0,5,0,0 },{ 0,2.5f,2,2.5f } } },
			{ 'G',{ { 3,5,0,5 },{ 0,5,0,0 },{ 0,0,3,0 },{ 3,0,3,2.5f },{ 3,2.5f,1.5f,2.5f } } },
			{ 'H',{ { 0,0,0,5 },{ 3,0,3,5 },{ 0,2.5f,3,2.5f } } },
			{ 'I',{ { 0,5,3,5 },{ 1.5f,5,1.5f,0 },{ 0,0,3,0 } } },
			{ 'J',{ { 3,5,3,0 },{ 3,0,0,0 },{ 0,0,0,1.5f } } },
			{ 'K',{ { 0,0,0,5 },{ 3,5,0,2.5f },{ 0,2.5f,3,0 } } },
			{ 'L',{ { 0,5,0,0 },{ 0,0,3,0 } } },
			{ 'M',{ { 0,0,0,5 },{ 0,5,1.5f,2.5f },{ 1.5f,2.5f,3,5 },{ 3,5,3,0 } } },
			{ 'N',{ { 0,0,0,5 },{ 0,5,3,0 },{ 3,0,3,5 } } },
			{ 'O',{ { 0,0,3,0 },{ 3,0,3,5 },{ 3,5,0,5 },{ 0,5,0,0 } } },
			{ 'P',{ { 0,0,0,5 },{ 0,5,3,5 },{ 3,5,3,2.5f },{ 3,2.5f,0,2.5f } } },
			{ 'Q',{ { 0,0,3,0 },{ 3,0,3,5 },{ 3,5,0,5 },{ 0,5,0,0 },{ 1.5f,1.5f,3,0 } } },
			{ 'R',{ { 0,0,0,5 },{ 0,5,3,5 },{ 3,5,3,2.5f },{ 3,2.5f,0,2.5f },{ 1,2.5f,3,0 } } },
			{ 'S',{ { 3,5,0,5 },{ 0,5,0,2.5f },{ 0,2.5f,3,2.5f },{ 3,2.5f,3,0 },{ 3,0,0,0 } } },
			{ 'T',{ { 0,5,3,5 },{ 1.5f,5,1.5f,0 } } },
			{ 'U',{ { 0,5,0,0 },{ 0,0,3,0 },{ 3,0,3,5 } } },
			{ 'V',{ { 0,5,1.5f,0 },{ 1.5f,0,3,5 } } },
			{ 'W',{ { 0,5,0,0 },{ 0,0,1.5f,2.5f },{ 1.5f,2.5f,3,0 },{ 3,0,3,5 } } },
			{ 'X',{ { 0,0,3,5 },{ 0,5,3,0 } } },
			{ 'Y',{ { 0,5,1.5f,2.5f },{ 3,5,1.5f,2.5f },{ 1.5f,2.5f,1.5f,0 } } },
			{ 'Z',{ { 0,5,3,5 },{ 3,5,0,0 },{ 0,0,3,0 } } },
			{ ':',{ { 1.5f,1,1.5f,1.6f },{ 1.5f,3.4f,1.5f,4 } } },
			{ '.',{ { 1.5f,0,1.5f,0.6f } } },
			{ '-',{ { 0.5f,2.5f,2.5f,2.5f } } },
			{ '/',{ { 0,0,3,5 } } },
		};
		static const std::vector<Segment> none; 
		const auto it = font.find(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
		return it != font.end() ? it->second : none;
	}

	void ScreenDirection(const Camera& camera, const glm::vec3& world, float& angle, float& offAxis)
	{
		const glm::vec3 v = glm::mat3(camera.GetViewMatrix()) * (world - camera.GetPosition());   
		angle = std::atan2(v.y, v.x);
		offAxis = std::atan2(glm::length(glm::vec2(v.x, v.y)), -v.z);
	}
}

HudRenderer::HudRenderer()
	: shader(std::make_unique<Shader>("./shaders/hud.vert", "./shaders/hud.frag"))
{
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glBindVertexArray(0);
}

HudRenderer::~HudRenderer()
{
	glDeleteBuffers(1, &VBO);
	glDeleteVertexArrays(1, &VAO);
}

void HudRenderer::AddLine(glm::vec2 a, glm::vec2 b, const glm::vec3& color)
{
	vertices.insert(vertices.end(), { a.x, a.y, color.r, color.g, color.b,
									  b.x, b.y, color.r, color.g, color.b });
}

void HudRenderer::AddSquare(glm::vec2 c, float h, const glm::vec3& color)
{
	const glm::vec2 bl(c.x - h, c.y - h), br(c.x + h, c.y - h), tr(c.x + h, c.y + h), tl(c.x - h, c.y + h);
	AddLine(bl, br, color);
	AddLine(br, tr, color);
	AddLine(tr, tl, color);
	AddLine(tl, bl, color);
}

void HudRenderer::AddText(const std::string& text, glm::vec2 origin, float scale, const glm::vec3& color, TextAlign align)
{
	const float width = (text.empty() ? 0.0f : text.size() * 4.0f - 1.0f) * scale;   
	if (align == TextAlign::Center)     origin.x -= width * 0.5f;
	else if (align == TextAlign::Right) origin.x -= width;

	for (size_t i = 0; i < text.size(); ++i)
	{
		const glm::vec2 glyphOrigin = origin + glm::vec2(i * 4.0f * scale, 0.0f);
		for (const Segment& s : GlyphSegments(text[i]))
		{
			const glm::vec2 a = glyphOrigin + glm::vec2(s.x0, s.y0) * scale;
			const glm::vec2 b = glyphOrigin + glm::vec2(s.x1, s.y1) * scale;
			AddLine(a, b, color);
			AddLine(a + glm::vec2(1.0f), b + glm::vec2(1.0f), color);
		}
	}
}

void HudRenderer::Draw(const entt::registry& registry, const Camera& camera)
{
	vertices.clear();
	const glm::vec2 screen = camera.GetViewportSize();

	int enemies = 0, allies = 0;
	for (auto [entity, health] : registry.view<const Health>(entt::exclude<PlayerFlag, MissleFlag, ProjectileFlag>).each())
		++(registry.all_of<EnemyFlag>(entity) ? enemies : allies);
	const float topY = screen.y - kMargin - 5.0f * kTextScale;
	AddText("ENEMIES " + std::to_string(enemies), { screen.x * 0.5f - 30.0f, topY }, kTextScale, kEnemyColor, TextAlign::Right);
	AddText("ALLIES " + std::to_string(allies), { screen.x * 0.5f + 30.0f, topY }, kTextScale, kAllyColor, TextAlign::Left);

	if (enemies == 0)
	{
		const glm::vec3 kWinColor(0.2f, 1.0f, 0.3f);
		AddText("YOU WIN", screen * 0.5f, kTextScale * 3.0f, kWinColor, TextAlign::Center);
		AddText("ALL ENEMIES DESTROYED", screen * 0.5f - glm::vec2(0.0f, 8.0f * kTextScale), kTextScale, kTextColor, TextAlign::Center);
		Flush(screen);
		return;
	}

	auto players = registry.view<const PlayerFlag, const Position, const Target, const Speed, const Health>();
	if (players.begin() == players.end())
	{
		AddText("SHOT DOWN", screen * 0.5f, kTextScale * 2.0f, kWarnColor, TextAlign::Center);
		Flush(screen);
		return;
	}
	const entt::entity player = players.front();
	const glm::vec3 playerPos = registry.get<Position>(player).value;
	const entt::entity target = registry.get<Target>(player).entity;
	const auto* lockRange = registry.try_get<MissleLockRange>(player);

	float closestMissile = std::numeric_limits<float>::max();
	std::vector<glm::vec3> incoming;
	for (auto [missile, missilePos, missileTarget] : registry.view<const MissleFlag, const Position, const Target>().each())
	{
		if (missileTarget.entity != player)
			continue;
		const float distance = glm::distance(playerPos, missilePos.value);
		closestMissile = std::min(closestMissile, distance);
		if (distance < kMissileWarningRange)
			incoming.push_back(missilePos.value);
	}
	
	if (closestMissile < kMissileWarningRange)
	{
		const float closeness = 1.0f - closestMissile / kMissileWarningRange;
		const float flashesPerSecond = glm::mix(2.0f, 8.0f, closeness);
		const bool visible = std::fmod(static_cast<float>(glfwGetTime()) * flashesPerSecond, 1.0f) < 0.5f;
		if (visible)
		{
			const glm::vec2 warningPos(screen.x * 0.5f, screen.y * 0.5f + 120.0f);   
			AddText("MISSILE", warningPos, kTextScale * 1.5f, kWarnColor, TextAlign::Center);
			AddText(std::to_string(static_cast<int>(std::round(closestMissile))),
				warningPos - glm::vec2(0.0f, 6.0f * kTextScale), kTextScale, kWarnColor, TextAlign::Center);
		}
	}

	const glm::vec2 centre = screen * 0.5f;
	AddArc(centre, kMissileRingRadius, 0.0f, glm::two_pi<float>(), kRingColor, 1.0f);   
	AddArc(centre, kTargetRingRadius, 0.0f, glm::two_pi<float>(), kRingColor, 1.0f);

	for (const glm::vec3& missilePos : incoming)
	{
		float angle, offAxis;
		ScreenDirection(camera, missilePos, angle, offAxis);
		if (offAxis < kCenterDeadZone)
			continue;
		const float closeness = 1.0f - glm::distance(playerPos, missilePos) / kMissileWarningRange;
		const float halfWidth = glm::radians(glm::mix(8.0f, 25.0f, closeness));
		AddArc(centre, kMissileRingRadius, angle - halfWidth, angle + halfWidth, kWarnColor * glm::mix(0.6f, 1.0f, closeness), 4.0f);
	}

	if (registry.valid(target) && registry.all_of<Position>(target))
	{
		float angle, offAxis;
		ScreenDirection(camera, registry.get<Position>(target).value, angle, offAxis);
		if (offAxis >= kCenterDeadZone)
		{
			const float halfWidth = glm::radians(12.0f);
			AddArc(centre, kTargetRingRadius, angle - halfWidth, angle + halfWidth, kTargetArcColor, 4.0f);
		}
	}

	auto contacts = registry.view<const Position, const Health>(entt::exclude<PlayerFlag, MissleFlag, ProjectileFlag>);
	for (auto [entity, position, health] : contacts.each())
	{
		glm::vec2 pixel;
		if (!camera.WorldToScreen(position.value, pixel))
			continue;

		glm::vec3 color = kAllyColor;
		if (registry.all_of<EnemyFlag>(entity))
		{
			const bool inRange = lockRange && glm::distance(playerPos, position.value) <= lockRange->value;
			color = (entity == target && inRange) ? kLockColor : kEnemyColor;
		}
		AddSquare(pixel, kSquareHalfSize, color);

		if (entity == target)
		{
			const float distance = glm::distance(playerPos, position.value);
			const bool inRange = lockRange && distance <= lockRange->value;
			AddText("TGT", pixel + glm::vec2(0.0f, kSquareHalfSize + 4.0f), kLabelScale, kTgtColor, TextAlign::Center);
			AddText(std::to_string(static_cast<int>(std::round(distance))),
				pixel - glm::vec2(0.0f, kSquareHalfSize + 4.0f + 5.0f * kLabelScale),   
				kLabelScale, inRange ? kLockColor : kTextColor, TextAlign::Center);
		}
	}

	const float lineHeight = 7.0f * kTextScale;
	const int speed = static_cast<int>(std::round(registry.get<Speed>(player).value));
	const int health = std::max(registry.get<Health>(player).value, 0);
	AddText("SPD " + std::to_string(speed), { kMargin, kMargin + lineHeight }, kTextScale, kTextColor);
	AddText("HP " + std::to_string(health), { kMargin, kMargin }, kTextScale, health <= kLowHealth ? kWarnColor : kTextColor);

	const glm::vec2 bottomRight(screen.x - kMargin, kMargin);
	if (registry.valid(target) && registry.all_of<Position>(target))
	{
		const float distance = glm::distance(playerPos, registry.get<Position>(target).value);
		const bool inRange = lockRange && distance <= lockRange->value;
		AddText("TGT " + std::to_string(static_cast<int>(std::round(distance))), bottomRight, kTextScale,
			inRange ? kLockColor : kTextColor, TextAlign::Right);
	}
	else
		AddText("NO TGT", bottomRight, kTextScale, kTextColor, TextAlign::Right);

	Flush(screen);
}

void HudRenderer::Flush(const glm::vec2& screen)
{
	if (vertices.empty())
		return;

	shader->SetUniform("uScreenSize", glm::vec3(screen, 0.0f));
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);

	glDisable(GL_DEPTH_TEST);
	glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(vertices.size() / 5));
	glEnable(GL_DEPTH_TEST);
	glBindVertexArray(0);
}

void HudRenderer::AddArc(glm::vec2 center, float radius, float startAngle, float endAngle, const glm::vec3& color, float thickness)
{
	const int segments = std::max(4, static_cast<int>(std::abs(endAngle - startAngle) / glm::radians(4.0f)));
	for (float r = radius; r < radius + thickness; r += 1.0f)
		for (int i = 0; i < segments; ++i)
		{
			const float a0 = glm::mix(startAngle, endAngle, static_cast<float>(i) / segments);
			const float a1 = glm::mix(startAngle, endAngle, static_cast<float>(i + 1) / segments);
			AddLine(center + r * glm::vec2(std::cos(a0), std::sin(a0)),
				center + r * glm::vec2(std::cos(a1), std::sin(a1)), color);
		}
}
