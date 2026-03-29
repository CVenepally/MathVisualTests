#pragma once

#include "Game/Game.hpp"
#include "Engine/Math/Capsule2.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/OBB2.hpp"
#include "Engine/Math/Triangle2.hpp"
#include <vector>


class GameNearestPoint : public Game
{

public:

	GameNearestPoint(App* owner);
	~GameNearestPoint();

	virtual void Update() override;
	virtual void Render() override;

	virtual void KeyboardControls() override;

	virtual void RandomizePositionsAndSizes() override;

private:

	void	RenderText();

	void	RenderShapes();

  	void	GenerateRandomDisc();
  	void	GenerateRandomCapsule();
 	void	GenerateRandomLine();
 	void	GenerateRandomLineSegment();
  	void	GenerateRandomAABB2();
  	void	GenerateRandomOBB2();
 	void	GenerateRandomTriangle2();

	void	RenderPointsOnShapes();


private:

	App*			m_theApp			= nullptr;
	Disc2			m_referencePoint;
	Disc2			m_nearestPoints[7] = {};
	Disc2			m_disc;
	Capsule2		m_capsule;
	LineSegment2	m_infiniteLine;
	LineSegment2	m_lineSegment;
	AABB2			m_box;
	OBB2			m_orientedBox;
	Triangle2		m_triangle;


	std::vector<Vertex_PCU>		m_shapeVerts;


};