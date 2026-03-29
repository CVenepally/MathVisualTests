#include "Game/App.hpp"

#include "Game/GamePachinko.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Math/IntRange.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Core/DebugRender.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/NamedStrings.hpp"
#include "Engine/Core/Clock.hpp"

constexpr float TIMESTEP_DIVIDE = 1.f / 1.1f;

//------------------------------------------------------------------------------------------------------------------
GamePachinko::GamePachinko(App* owner)
	: m_theApp(owner)
{
	DebugRenderClear();

	m_ray.m_start = Vec2(200.f, 100.f);
	m_ray.m_end = Vec2(200.f, 600.f);

	RandomizePositionsAndSizes();

	m_ballRadiusRange = g_gameConfigBlackboard.GetValue("pachinkoBallRadius", m_ballRadiusRange);

	m_gravity = Vec2(0.f, -800.f);

	m_physicsTimer = Timer(m_timeStep, m_gameClock);
	m_physicsTimer.Start();

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GamePachinko::~GamePachinko()
{

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::Update()
{
	UpdateScreenCamera();
	TimeManipulation();
	KeyboardControls();
	
	float deltaSeconds = m_gameClock->GetDeltaSeconds();

	AddText(deltaSeconds);

	if(m_variableTimeStep)
	{
		PhysicsUpdate(deltaSeconds);
	}
	else
	{
		while(m_physicsTimer.DecrementPeriodIfElapsed())
		{
			PhysicsUpdate(m_timeStep);
		}
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::PhysicsUpdate(float deltaSeconds)
{
	UpdateBalls(deltaSeconds);
	BallCollisions();

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::UpdateBalls(float deltaSeconds)
{
	for(Ball* ball : m_balls)
	{
		ball->m_elasticity = m_ballElasticity;
		ball->AddForce(m_gravity);
		ball->UpdatePhysics(deltaSeconds);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::BallCollisions()
{
	for(Ball* ball : m_balls)
	{
		BallVsBalls(ball);
		BallVsBumpers(ball);
		ball->BounceOffWallsAndFloor(AABB2(Vec2(0.f, 0.f), Vec2(g_theWindow->GetClientDimensions())), m_bottomWall, m_wallElasticity);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::BallVsBalls(Ball* ball)
{
	for(Ball* otherBall : m_balls)
	{
		if(DoDiscsOverlap(ball->m_position, ball->m_radius, otherBall->m_position, otherBall->m_radius))
		{
			BounceDiscOutOfDisc(ball->m_position, ball->m_radius, ball->m_velocity, ball->m_elasticity, otherBall->m_position, otherBall->m_radius, otherBall->m_velocity, otherBall->m_elasticity);
		}
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::BallVsBumpers(Ball* ball)
{
	for(Bumper& bumper : m_bumpers)
	{
		switch(bumper.m_type)
		{
			case BumperType::DISC:
			{
				if(DoDiscsOverlap(ball->m_position, ball->m_radius, bumper.m_startPosition, static_cast<float>(bumper.m_radius)))
				{
					BounceDiscOutOfFixedDisc(ball->m_position, ball->m_radius, bumper.m_startPosition, static_cast<float>(bumper.m_radius),ball->m_velocity, ball->m_elasticity, bumper.m_elasticity);
				}

				break;
			}
			case BumperType::CAPSULE:
			{
				Vec2 pointOnCapsule = GetNearestPointOnCapsule2D(ball->m_position, bumper.m_startPosition, bumper.m_endPosition, static_cast<float>(bumper.m_radius));

				if(IsPointInsideDisc2D(pointOnCapsule, ball->m_position, ball->m_radius))
				{
					BounceDiscOutOfFixedPoint(ball->m_position, ball->m_radius, ball->m_velocity, ball->m_elasticity, pointOnCapsule, bumper.m_elasticity);
				}
				break;
			}
			case BumperType::OBB:
			{
				OBB2 bumperOBB = OBB2(bumper.m_startPosition, bumper.m_iBasis, bumper.m_halfDims);
				Vec2 pointOnOBB = GetNearestPointOnOBB2D(ball->m_position, bumperOBB);

				if(IsPointInsideDisc2D(pointOnOBB, ball->m_position, ball->m_radius))
				{
					BounceDiscOutOfFixedPoint(ball->m_position, ball->m_radius, ball->m_velocity, ball->m_elasticity, pointOnOBB, bumper.m_elasticity);
				}

				break;
			}

			default:
				break;
		}
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::Render()
{
	g_theRenderer->BeginCamera(m_screenCamera);

	m_verts.clear();

	RenderBumpers();

	RenderBalls();
	RenderAimingRay();

	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::ALPHA);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(nullptr);
	g_theRenderer->DrawVertexArray(m_verts);

	g_theRenderer->EndCamera(m_screenCamera);
	DebugRenderScreen(m_screenCamera);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::RandomizePositionsAndSizes()
{
	m_bumperVerts.clear();
	m_bumpers.clear();
	m_balls.clear();
	m_verts.clear();

	CreateBumpers();
}

//------------------------------------------------------------------------------------------------------------------
void GamePachinko::KeyboardControls()
{

	float moveSpeed = 250.f * m_gameClock->GetDeltaSeconds();

	// Moving the tail
	if(g_inputSystem->IsKeyDown('W'))
	{
		m_ray.TranslateStartPoint(Vec2(0.f, moveSpeed));
	}

	if(g_inputSystem->IsKeyDown('S'))
	{
		m_ray.TranslateStartPoint(Vec2(0.f, -moveSpeed));
	}

	if(g_inputSystem->IsKeyDown('A'))
	{
		m_ray.TranslateStartPoint(Vec2(-moveSpeed, 0.f));
	}

	if(g_inputSystem->IsKeyDown('D'))
	{
		m_ray.TranslateStartPoint(Vec2(moveSpeed, 0.f));
	}

	// Moving the head
	if(g_inputSystem->IsKeyDown('I'))
	{
		m_ray.TranslateEndPoint(Vec2(0.f, moveSpeed));
	}

	if(g_inputSystem->IsKeyDown('K'))
	{
		m_ray.TranslateEndPoint(Vec2(0.f, -moveSpeed));
	}

	if(g_inputSystem->IsKeyDown('J'))
	{
		m_ray.TranslateEndPoint(Vec2(-moveSpeed, 0.f));
	}

	if(g_inputSystem->IsKeyDown('L'))
	{
		m_ray.TranslateEndPoint(Vec2(moveSpeed, 0.f));
	}

	// Moving the entire ray
	if(g_inputSystem->IsKeyDown(KEYCODE_UP_ARROW))
	{
		m_ray.TranslateLineSegment(Vec2(0.f, moveSpeed));
	}

	if(g_inputSystem->IsKeyDown(KEYCODE_DOWN_ARROW))
	{
		m_ray.TranslateLineSegment(Vec2(0.f, -moveSpeed));
	}

	if(g_inputSystem->IsKeyDown(KEYCODE_LEFT_ARROW))
	{
		m_ray.TranslateLineSegment(Vec2(-moveSpeed, 0.f));
	}

	if(g_inputSystem->IsKeyDown(KEYCODE_RIGHT_ARROW))
	{
		m_ray.TranslateLineSegment(Vec2(moveSpeed, 0.f));
	}

	if(g_inputSystem->IsKeyDown(KEYCODE_LEFT_MOUSE))
	{
		Vec2 normalizedMousePosition = g_theWindow->GetNormalizedMouseUV();
		m_ray.m_start = m_cameraBounds.GetPointAtUV(normalizedMousePosition);
	}

	if(g_inputSystem->IsKeyDown(KEYCODE_RIGHT_MOUSE))
	{
		Vec2 normalizedMousePosition = g_theWindow->GetNormalizedMouseUV();
		m_ray.m_end = m_cameraBounds.GetPointAtUV(normalizedMousePosition);
	}

	if(g_inputSystem->WasKeyJustPressed(' '))
	{
		SpawnBall();
	}

	if(g_inputSystem->IsKeyDown('N'))
	{
		SpawnBall();
	}

	if(g_inputSystem->WasKeyJustPressed('B'))
	{
		m_bottomWall = !m_bottomWall;
	}

	if(g_inputSystem->WasKeyJustPressed('G'))
	{
		m_ballElasticity -= 0.05f;

		m_ballElasticity = GetClampedZeroToOne(m_ballElasticity);
	}

	if(g_inputSystem->WasKeyJustPressed('H'))
	{
		m_ballElasticity += 0.05f;

		m_ballElasticity = GetClampedZeroToOne(m_ballElasticity);
	}

	if(g_inputSystem->WasKeyJustPressed('P'))
	{
		m_physicsTimer.Restart();
		m_variableTimeStep = !m_variableTimeStep;
	}

	if(!m_variableTimeStep)
	{
		if(g_inputSystem->WasKeyJustPressed(KEYCODE_LEFT_BRACKET))
		{
			m_timeStep *= TIMESTEP_DIVIDE;
			m_physicsTimer.m_period = m_timeStep;
		}

		if(g_inputSystem->WasKeyJustPressed(KEYCODE_RIGHT_BRACKET))
		{
			m_timeStep *= 1.1f;
			m_physicsTimer.m_period = m_timeStep;
		}	
	}	
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::SpawnBall()
{
	Vec2 ballVelocity = (m_ray.m_end - m_ray.m_start) * 3.f;
	FloatRange ballRadiusRange = g_gameConfigBlackboard.GetValue("pachinkoBallRadius", FloatRange::ZERO);

	float ballRadius = ballRadiusRange.GetRandomFloat();

	Ball* newBall = new Ball(m_ray.m_start, ballVelocity, ballRadius);

	FloatRange scale = FloatRange(0.f, 1.f);

	float colorScale = scale.GetRandomFloat();

	newBall->m_color = Rgba8(static_cast<uchar>(255 * colorScale), static_cast<uchar>(255 * colorScale), 255);

	m_balls.push_back(newBall);
}

//------------------------------------------------------------------------------------------------------------------
void GamePachinko::RenderBalls()
{
	for(int discIndex = 0; discIndex < static_cast<int>(m_balls.size()); ++discIndex)
	{
		AddVertsForDisc2D(m_verts, m_balls[discIndex]->m_position, m_balls[discIndex]->m_radius, m_balls[discIndex]->m_color);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::RenderBumpers()
{
	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::ALPHA);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(nullptr);
	g_theRenderer->DrawVertexArray(m_bumperVerts);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::AddText(float deltaSeconds)
{
	AABB2 textPane = AABB2(Vec2(5.f, 10.f), Vec2(1595.f, 792.f));

	float correctedDelta = deltaSeconds * 1000.f;

	std::string bottomWall;
	std::string timeStep;

	if(m_bottomWall)
	{
		bottomWall = "On";
	}
	else
	{
		bottomWall = "Off";
	}

	if(m_variableTimeStep)
	{
		timeStep = Stringf("variable");
	}
	else
	{
		float timeStepVal = m_timeStep * 1000.f;
		timeStep = Stringf("%0.2fms", timeStepVal);
	}

	std::string modeText = Stringf("Mode Controls\n\n[LMB/RMB/WASD/IJKL/Arrows] Move\n[Space/(hold)N] Add Balls: %d\n[G/H] Elasticity(e): %0.2f\n[B] Bottom Wall: %s\
\n[P/[/]] Change Timestep: %s\ndt: %0.2fms", static_cast<int>(m_balls.size()), m_ballElasticity, bottomWall.c_str(), timeStep.c_str(), correctedDelta);

	DebugAddScreenText("Game Mode: Pachinko\n\n[F6] Previous\n[F7] Next Mode[F8]Randomize", textPane, 14.f, Vec2(0.f, 1.f), 0.f, Rgba8(0, 210, 220, 255));
	DebugAddScreenText(modeText, textPane, 14.f, Vec2(1.f, 1.f), 0.f, Rgba8(0, 210, 220, 255));
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::RenderAimingRay()
{
	m_ray = LineSegment2(m_ray.m_start, m_ray.m_end);
	AddVertsForRay2(m_verts, m_ray.m_start, m_ray.m_end, 20.f, 1.f, Rgba8::WHITE);
	AddVertsForRing(m_verts, m_ray.m_start, m_ballRadiusRange.m_min, 2.f, Rgba8::WHITE);
	AddVertsForRing(m_verts, m_ray.m_start, m_ballRadiusRange.m_max, 2.f, Rgba8::WHITE);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::CreateBumpers()
{
	m_numDiscBumpers	= g_gameConfigBlackboard.GetValue("pachinkoNumDiscBumpers",	   m_numDiscBumpers);
	m_numCapsuleBumpers = g_gameConfigBlackboard.GetValue("pachinkoNumCapsuleBumpers", m_numCapsuleBumpers);
	m_numOBBBumpers		= g_gameConfigBlackboard.GetValue("pachinkoNumObbBumpers",     m_numOBBBumpers);

	for(int type = 0; type < static_cast<int>(BumperType::COUNT); ++type)
	{
		switch(type)
		{
			case static_cast<int>(BumperType::DISC): 
			{
				CreateDiscBumpers();
				break;
			}
			case static_cast<int>(BumperType::CAPSULE):
			{
				CreateCapsuleBumpers();
				break;
			}
			case static_cast<int>(BumperType::OBB):
			{
				CreateOBBBumpers();
				break;
			}

		default:
			break;
		}
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::CreateDiscBumpers()
{
	for(int numBumpers = 0; numBumpers < m_numDiscBumpers; ++numBumpers)
	{
		Bumper discBumper;

		IntRange radiusRange = g_gameConfigBlackboard.GetValue("pachinkoDiscBumperRadius", IntRange());
		FloatRange elasicity = g_gameConfigBlackboard.GetValue("pachinkoBumperElasticity", FloatRange());
		FloatRange posXRange = FloatRange(30.f, 1570.f);
		FloatRange posYRange = FloatRange(30.f, 770.f);
		
		Vec2 position = Vec2(posXRange.GetRandomFloat(), posYRange.GetRandomFloat());

		discBumper.m_startPosition = position;
		discBumper.m_type = BumperType::DISC;
		discBumper.m_radius = radiusRange.GetRandomInt();
		discBumper.m_elasticity = elasicity.GetRandomFloat();
		discBumper.m_color = Rgba8::StaticColorLerp(Rgba8::RED, Rgba8::GREEN, discBumper.m_elasticity);

		AddVertsForDisc2D(m_bumperVerts, position, static_cast<float>(discBumper.m_radius), discBumper.m_color);

		m_bumpers.push_back(discBumper);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::CreateCapsuleBumpers()
{
	for(int numBumpers = 0; numBumpers < m_numCapsuleBumpers; ++numBumpers)
	{
		Bumper capsuleBumper;

		IntRange radiusRange = g_gameConfigBlackboard.GetValue("pachinkoCapsuleBumperRadius", IntRange());
		IntRange lengthRange = g_gameConfigBlackboard.GetValue("pachinkoCapsuleBumperLength", IntRange());
		
		FloatRange elasicity = g_gameConfigBlackboard.GetValue("pachinkoBumperElasticity", FloatRange());

		FloatRange posXRange = FloatRange(30.f, 1570.f);
		FloatRange posYRange = FloatRange(30.f, 770.f);

		capsuleBumper.m_type = BumperType::CAPSULE;
		capsuleBumper.m_radius = radiusRange.GetRandomInt();
		capsuleBumper.m_length = lengthRange.GetRandomInt();
		capsuleBumper.m_elasticity = elasicity.GetRandomFloat();
		capsuleBumper.m_color = Rgba8::StaticColorLerp(Rgba8::RED, Rgba8::GREEN, capsuleBumper.m_elasticity);

		Vec2 startPosition = Vec2(posXRange.GetRandomFloat(), posYRange.GetRandomFloat());
		Vec2 endPosition = startPosition + Vec2::MakeFromPolarDegrees(FloatRange(0.f, 360.f).GetRandomFloat(), static_cast<float>(capsuleBumper.m_length));

		capsuleBumper.m_startPosition = startPosition;
		capsuleBumper.m_endPosition = endPosition;

		AddVertsForCapsule2D(m_bumperVerts, startPosition, endPosition, static_cast<float>(capsuleBumper.m_radius), capsuleBumper.m_color);

		m_bumpers.push_back(capsuleBumper);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GamePachinko::CreateOBBBumpers()
{
	for(int numBumpers = 0; numBumpers < m_numOBBBumpers; ++numBumpers)
	{
		Bumper obbBumper;

		IntRange widthRange = g_gameConfigBlackboard.GetValue("pachinkoObbBumperWidth", IntRange());
		FloatRange elasicity = g_gameConfigBlackboard.GetValue("pachinkoBumperElasticity", FloatRange());

		FloatRange posXRange = FloatRange(30.f, 1570.f);
		FloatRange posYRange = FloatRange(30.f, 770.f);

		obbBumper.m_type = BumperType::OBB;
		obbBumper.m_width = widthRange.GetRandomInt();
		obbBumper.m_length = widthRange.GetRandomInt();
		obbBumper.m_elasticity = elasicity.GetRandomFloat();
		obbBumper.m_color = Rgba8::StaticColorLerp(Rgba8::RED, Rgba8::GREEN, obbBumper.m_elasticity);

		Vec2 center = Vec2(posXRange.GetRandomFloat(), posYRange.GetRandomFloat());
		Vec2 iBasis = Vec2::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(0.f, 360.f));
		Vec2 halfDims = Vec2(static_cast<float>(obbBumper.m_width), static_cast<float>(obbBumper.m_length));

		obbBumper.m_startPosition = center;
		obbBumper.m_iBasis = iBasis;
		obbBumper.m_halfDims = halfDims;

		OBB2 orientedBox = OBB2(center, iBasis, halfDims);

		AddVertsForOBB2D(m_bumperVerts, orientedBox, obbBumper.m_color);

		m_bumpers.push_back(obbBumper);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
Ball::Ball(Vec2 position, Vec2 velocity, float radius)
	: m_position(position)
	, m_velocity(velocity)
	, m_radius(radius)
{

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
Ball::~Ball()
{}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Ball::UpdatePhysics(float deltaSeconds)
{
	m_velocity += m_acceleration * deltaSeconds;
	m_position += m_velocity * deltaSeconds;
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Ball::AddForce(Vec2 force)
{
	m_acceleration = force;
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Ball::BounceOffWallsAndFloor(AABB2 wallDimensions, bool bottomWall, float wallElasticity)
{
	float warpHeight = g_gameConfigBlackboard.GetValue("pachinkoExtraWarpHeight", 0.f);

	Vec2 normal = Vec2(0.f, 0.f);

	if(m_position.x < wallDimensions.m_mins.x + m_radius)
	{
		m_position.x = wallDimensions.m_mins.x + m_radius;
		normal = Vec2(1.f, 0.f);
		
		Vec2 velocityAlongNormal = normal * DotProduct2D(normal, m_velocity);
		Vec2 tangentialVelocity = m_velocity - velocityAlongNormal;

		m_velocity = (tangentialVelocity) + (-velocityAlongNormal * (m_elasticity * wallElasticity));

	}
	
	if(m_position.x > 1600.f - m_radius)
	{
		m_position.x = 1600.f - m_radius;
		normal = Vec2(-1.f, 0.f);

		Vec2 velocityAlongNormal = normal * DotProduct2D(normal, m_velocity);
		Vec2 tangentialVelocity = m_velocity - velocityAlongNormal;

		m_velocity = (tangentialVelocity) + (-velocityAlongNormal * (m_elasticity * wallElasticity));
	}

	if(bottomWall && m_position.y < wallDimensions.m_mins.y + m_radius)
	{
		m_position.y = wallDimensions.m_mins.y + m_radius;
		normal = Vec2(0.f, 1.f);

		Vec2 velocityAlongNormal = normal * DotProduct2D(normal, m_velocity);
		Vec2 tangentialVelocity = m_velocity - velocityAlongNormal;

		m_velocity = (tangentialVelocity) + (-velocityAlongNormal * (m_elasticity * wallElasticity));

	}

	if(!bottomWall && m_position.y <= wallDimensions.m_mins.y - m_radius)
	{
		m_position.y = wallDimensions.m_maxs.y + warpHeight;
	}

}
