#pragma once

#include "Game/Game.hpp"
#include "Engine/Math/LineSegment2.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Engine/Math/FloatRange.hpp"

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------

class GameRaycastVsLineSegment : public Game
{
public:
	GameRaycastVsLineSegment(App* owner);
	~GameRaycastVsLineSegment();

	virtual void Update() override;
	virtual void Render() override;
	virtual void RandomizePositionsAndSizes() override;
	virtual void KeyboardControls() override;

	void RenderLineSegments();
	void RenderHitLineSegment();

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
	LineSegment2	m_hitLineSegment;
	Disc2			m_impactPoint;

	std::vector<LineSegment2>	m_lineSegments;
	std::vector<Vertex_PCU>		m_shapeVerts;
};