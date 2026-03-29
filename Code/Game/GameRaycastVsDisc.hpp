#pragma once

#include "Game/Game.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Engine/Math/LineSegment2.hpp"


class GameRaycastVsDisc : public Game
{

public:

	GameRaycastVsDisc(App* owner);
	~GameRaycastVsDisc();

	virtual void Update() override;
	virtual void Render() override;
	virtual void RandomizePositionsAndSizes() override;
	virtual void KeyboardControls() override;
	
	bool CheckRaycast();

	void RenderDiscs();
	void RenderHitDisc();
	void RenderText();

public:

	App* m_theApp = nullptr;
	
	LineSegment2			m_ray;
	Vec2					m_rayFwdNormal;

	LineSegment2			m_reflectedRay;
	Vec2					m_reflectedRayEndPos;

	std::vector<Disc2>		m_discs;
	std::vector<Vertex_PCU> m_shapeVerts;

	Disc2					m_hitDisc;
	Disc2					m_impactPoint;

	Rgba8					m_originalRayColor;

	bool					m_didImpact;
};