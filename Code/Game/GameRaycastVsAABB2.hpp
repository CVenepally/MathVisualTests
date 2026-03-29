#pragma once

#include "Game/Game.hpp"
#include "Engine/Math/LineSegment2.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Engine/Math/FloatRange.hpp"

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------

class GameRaycastVsAABB2 : public Game
{
public:
	GameRaycastVsAABB2(App* owner);
	~GameRaycastVsAABB2();

	virtual void Update() override;
	virtual void Render() override;
	virtual void RandomizePositionsAndSizes() override;
	virtual void KeyboardControls() override;

	void RenderAABB2s();
	void RenderHitAABB2();

	void CheckRaycast();

	void RenderText();

public:

	App* m_theApp = nullptr;

	LineSegment2	m_ray;
	Vec2			m_rayFwdNormal;
					
	LineSegment2	m_reflectedRay;
	Vec2			m_reflectedRayEndPos;
	
	FloatRange		m_lineSegmentLengthRange;

	Rgba8			m_originalRayColor;
					
	bool			m_didImpact;
	AABB2			m_hitAABB2;
	Disc2			m_impactPoint;

	std::vector<AABB2>			m_AABB2s;
	std::vector<Vertex_PCU>		m_shapeVerts;
};