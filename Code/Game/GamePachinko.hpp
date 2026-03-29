#pragma once

#include "Game/Game.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Engine/Math/Capsule2.hpp"
#include "Engine/Math/OBB2.hpp"
#include "Engine/Math/LineSegment2.hpp"
#include "Engine/Core/Timer.hpp"
//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
enum class BumperType
{
	DISC,
	CAPSULE,
	OBB,

	COUNT
};

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
struct Bumper
{
	BumperType m_type = BumperType::DISC;
	int m_radius = 0;
	int m_length = 0;
	int m_width = 0;
	float m_elasticity = 0.0f;

	Vec2 m_startPosition = Vec2::ZERO;
	Vec2 m_endPosition = Vec2::ZERO;

	Vec2 m_halfDims = Vec2::ZERO;
	Vec2 m_iBasis = Vec2::ZERO;

	Rgba8 m_color = Rgba8::MAGENTA;
};

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
struct Ball
{
public:

	Ball(Vec2 position, Vec2 velocity, float radius);
	~Ball();

	void UpdatePhysics(float deltaSeconds);
	void AddForce(Vec2 force);

	void BounceOffWallsAndFloor(AABB2 wallDimensions, bool bottomWarp, float wallElasticity = 0.9f);


public:
	Vec2 m_position;
	Vec2 m_velocity;
	Vec2 m_acceleration;
	float m_radius;
	float m_elasticity = 0.9f;
	Rgba8 m_color = Rgba8::WHITE;

};
//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
class GamePachinko : public Game
{

public:

	GamePachinko(App* owner);
	~GamePachinko();

	virtual void Update() override;
	virtual void Render() override;
	virtual void RandomizePositionsAndSizes() override;
	virtual void KeyboardControls() override;

	void UpdateBalls(float deltaSeconds);
	
	void PhysicsUpdate(float deltaSeconds);

	void RenderBalls();
	void RenderBumpers();
	void AddText(float deltaSeconds);
	void RenderAimingRay();

	void SpawnBall();
	void CreateBumpers();
	void CreateDiscBumpers();
	void CreateCapsuleBumpers();
	void CreateOBBBumpers();

	void BallCollisions();
	void BallVsBalls(Ball* ball);
	void BallVsBumpers(Ball* ball);

	// void DeleteBallsIfOutOfBounds();

public:

	App* m_theApp = nullptr;
	
	LineSegment2			m_ray;
	Vec2					m_rayFwdNormal;

	std::vector<Ball*>		m_balls;

	std::vector<Vertex_PCU> m_verts;
	std::vector<Vertex_PCU> m_bumperVerts;

	std::vector<Bumper> m_bumpers;
	
	FloatRange m_ballRadiusRange = FloatRange::ZERO_TO_ONE;

	int m_numDiscBumpers    = 1;
	int m_numCapsuleBumpers = 1;
	int m_numOBBBumpers     = 1;

	float m_ballElasticity = 0.90f;
	float m_wallElasticity = 0.90f;
	float m_timeStep = 0.005f;

	bool m_bottomWall = true;
	bool m_variableTimeStep = false;

	Vec2 m_gravity;

	Timer m_physicsTimer;

};