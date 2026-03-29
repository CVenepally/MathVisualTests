#include "Game/App.hpp"

#include "Game/GameCommon.hpp"
#include "Game/GameNearestPoint.hpp"
#include "Engine/Core/VertexUtils.hpp"

#include <string>

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GameNearestPoint::GameNearestPoint(App* owner)
	: m_theApp(owner)
{

	m_referencePoint = Disc2(Vec2(800.f, 400.f), 2.5f);
	
	RandomizePositionsAndSizes();
}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GameNearestPoint::~GameNearestPoint()
{


}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::Update()
{

	UpdateScreenCamera();
	TimeManipulation();
	KeyboardControls();

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::Render()
{
	g_theRenderer->BeginCamera(m_screenCamera);

	RenderShapes();
	RenderPointsOnShapes();
 	RenderText();

	g_theRenderer->EndCamera(m_screenCamera);
}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::KeyboardControls()
{

	float moveSpeed = 250.f * m_gameClock->GetDeltaSeconds();

	if(g_inputSystem->IsKeyDown('W') || g_inputSystem->IsKeyDown(KEYCODE_UP_ARROW))
	{
		m_referencePoint.Translation( Vec2(0.f, moveSpeed));
	}

	if(g_inputSystem->IsKeyDown('S') || g_inputSystem->IsKeyDown(KEYCODE_DOWN_ARROW))
	{
		m_referencePoint.Translation(Vec2(0.f, -moveSpeed));
	}

	if(g_inputSystem->IsKeyDown('A') || g_inputSystem->IsKeyDown(KEYCODE_LEFT_ARROW))
	{
		m_referencePoint.Translation(Vec2(-moveSpeed, 0.f));
	}

	if(g_inputSystem->IsKeyDown('D') || g_inputSystem->IsKeyDown(KEYCODE_RIGHT_ARROW))
	{
		m_referencePoint.Translation(Vec2(moveSpeed, 0.f));
	}

	if(g_inputSystem->IsKeyDown(KEYCODE_LEFT_MOUSE))
	{
		Vec2 normalizedMousePosition = g_theWindow->GetNormalizedMouseUV();
		m_referencePoint.SetCenter(m_cameraBounds.GetPointAtUV(normalizedMousePosition));
	}
}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
 void GameNearestPoint::RandomizePositionsAndSizes()
 { 
	m_shapeVerts.clear();

  	GenerateRandomDisc();
  	GenerateRandomCapsule();
  	GenerateRandomLine();
  	GenerateRandomLineSegment();
  	GenerateRandomAABB2();
 	GenerateRandomOBB2();
 	GenerateRandomTriangle2();
 }

 //-------------------------------------------------------------------------------------------------------------------------------------------------------------------
 void GameNearestPoint::RenderText()
 {
	 g_gameFont = g_theRenderer->CreateOrGetBitmapFont("Data/Fonts/Font");
	 std::vector<Vertex_PCU> textVerts;

	 float cellHeight = 12.f;
	 float fontAspect = 1.f;

	 std::string multiLineTextOne = "Mode: Nearest Point\n\n[F7] Next Mode\n[F6] Previous Mode\n[F8] Randomize Shape Sizes and \n     Positions";
	 std::string multiLineTextTwo = "Mode Controls\n\n[WASD / Arrow Keys] Move Point";
	
	 Vec2 textOneWidthAndHeight;
	 Vec2 textTwoWidthAndHeight;
	 
	 g_gameFont->GetWidthAndHeightForMultiLineText(textOneWidthAndHeight, cellHeight, multiLineTextOne, fontAspect);
	 g_gameFont->GetWidthAndHeightForMultiLineText(textTwoWidthAndHeight, cellHeight, multiLineTextTwo, fontAspect);

	 Vec2 boxOneMins = Vec2(5.f, 720.f);
	 Vec2 boxOneMaxs = Vec2(boxOneMins.x + textOneWidthAndHeight.x, boxOneMins.y + textOneWidthAndHeight.y);
	 AABB2 textBoxOne = AABB2(boxOneMins, boxOneMaxs);

	 Vec2 boxTwoMaxs = Vec2(1595.f, 790.f);
	 Vec2 boxTwoMins = Vec2(boxTwoMaxs.x - textTwoWidthAndHeight.x, boxTwoMaxs.y - textTwoWidthAndHeight.y);
	 AABB2 textBoxTwo = AABB2(boxTwoMins, boxTwoMaxs);

	
	g_gameFont->AddVertsForTextInBox2D(textVerts, multiLineTextOne, textBoxOne, cellHeight, Rgba8(0, 210, 220, 255), fontAspect, Vec2(0.f, 1.f), OVERRUN);
	g_gameFont->AddVertsForTextInBox2D(textVerts, multiLineTextTwo, textBoxTwo, cellHeight, Rgba8(0, 210, 220, 255), fontAspect, Vec2(1.f, 1.f), OVERRUN);

	g_theRenderer->BindTexture(&g_gameFont->GetTexture());
	g_theRenderer->DrawVertexArray(textVerts);
 
 }

 //-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::RenderShapes()
{

	m_shapeVerts.clear();



	// Disc
	AddVertsForDisc2D(m_shapeVerts, m_disc, Rgba8(50, 80, 150, 255));
 
 	if(IsPointInsideDisc2D(m_referencePoint.m_center, m_disc.m_center, m_disc.m_radius))
 	{ 		
		AddVertsForDisc2D(m_shapeVerts, m_disc, Rgba8(100, 150, 255, 255));
 	}


	// Capsule
	AddVertsForCapsule2D(m_shapeVerts, m_capsule, Rgba8(50, 80, 150, 255));
	if(IsPointInsideCapsule2D(m_referencePoint.m_center, m_capsule))
	{
		AddVertsForCapsule2D(m_shapeVerts, m_capsule, Rgba8(100, 150, 255, 255));
	}


	// AABB2
	AddVertsForAABB2D(m_shapeVerts, m_box, Rgba8(50, 80, 150, 255));

	if(IsPointInsideAABB2D(m_referencePoint.m_center, m_box))
	{

		AddVertsForAABB2D(m_shapeVerts, m_box, Rgba8(100, 150, 255, 255));

	}


	// OBB2
	AddVertsForOBB2D(m_shapeVerts, m_orientedBox, Rgba8(50, 80, 150, 255));

	if(IsPointInsideOBB2D(m_referencePoint.m_center, m_orientedBox))
	{
		AddVertsForOBB2D(m_shapeVerts, m_orientedBox, Rgba8(100, 150, 255, 255));
	}


	// Triangle2
	AddVertsForTriangle2D(m_shapeVerts, m_triangle, Rgba8(50, 80, 150, 255));
	if(IsPointInsideTriangle2D(m_referencePoint.m_center, m_triangle))
	{
		AddVertsForTriangle2D(m_shapeVerts, m_triangle, Rgba8(100, 150, 255, 255));
	}

	// Line and Line segment 
	AddVertsForLineSegment2D(m_shapeVerts, m_lineSegment, 2.f, Rgba8(50, 80, 150, 255));
 	
 	AddVertsForLineSegment2D(m_shapeVerts, m_infiniteLine, 2.f, Rgba8(100, 150, 255, 255));

	// Nearest points
	RenderPointsOnShapes();

	// Player Point
	AddVertsForDisc2D(m_shapeVerts, m_referencePoint.m_center, m_referencePoint.m_radius, Rgba8(255, 255, 255, 255));

	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::ALPHA);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(nullptr);
	g_theRenderer->DrawVertexArray(m_shapeVerts);


}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::GenerateRandomDisc()
{

	Vec2 center = Vec2(m_numGenerator.RollFloatInRangeOf(150.f, 1420.f), m_numGenerator.RollFloatInRangeOf(150.f, 620.f));
	float radius = m_numGenerator.RollFloatInRangeOf(20.f, 120.f);


	m_disc = Disc2(center, radius);
	

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::GenerateRandomCapsule()
{

	Vec2 start = Vec2(m_numGenerator.RollFloatInRangeOf(50.f, 1400.f), m_numGenerator.RollFloatInRangeOf(50.f, 700.f));
	Vec2 end = Vec2(start.x + m_numGenerator.RollFloatInRangeOf(0.f, 150.f), start.y + m_numGenerator.RollFloatInRangeOf(30.f, 0.f));
	float radius = m_numGenerator.RollFloatInRangeOf(20.f, 60.f);


	m_capsule = Capsule2(start, end, radius);

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::GenerateRandomLine()
{

	Vec2 boneStart = Vec2(-50.f, m_numGenerator.RollFloatInRangeOf(-50.f, 780.f));
	Vec2 boneEnd = Vec2(1650.f, m_numGenerator.RollFloatInRangeOf(100.f, 1300.f));


	m_infiniteLine = LineSegment2(boneStart, boneEnd);


}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::GenerateRandomLineSegment()
{

	Vec2 boneStart = Vec2(m_numGenerator.RollFloatInRangeOf(50.f, 1250.f), m_numGenerator.RollFloatInRangeOf(50.f, 450.f));
	Vec2 boneEnd = Vec2(boneStart.x + m_numGenerator.RollFloatInRangeOf(50.f, 300.f), boneStart.y + m_numGenerator.RollFloatInRangeOf(50.f, 300.f));


	m_lineSegment = LineSegment2(boneStart, boneEnd);

}



//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::GenerateRandomAABB2()
{

	Vec2 boxMins = Vec2(m_numGenerator.RollFloatInRangeOf(100.f, 1200.f), m_numGenerator.RollFloatInRangeOf(50.f, 550.f));
	Vec2 boxMaxs = Vec2(boxMins.x + m_numGenerator.RollFloatInRangeOf(50.f, 250.f), boxMins.y + m_numGenerator.RollFloatInRangeOf(50.f, 250.f));

	m_box = AABB2(boxMins, boxMaxs);

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::GenerateRandomOBB2()
{		

	Vec2 center = Vec2(m_numGenerator.RollFloatInRangeOf(180.f, 1400), m_numGenerator.RollFloatInRangeOf(180.f, 620.f));
	Vec2 iBasis = Vec2::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(0.f, 360.f));
	Vec2 halfDims = Vec2(m_numGenerator.RollFloatInRangeOf(50.f, 75.f), m_numGenerator.RollFloatInRangeOf(50.f, 150.f));

	m_orientedBox = OBB2(center, iBasis, halfDims);

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::GenerateRandomTriangle2()
{
	Vec2 randomPositionOne = Vec2(m_numGenerator.RollFloatInRangeOf(200.f, 1400.f), m_numGenerator.RollFloatInRangeOf(100.f, 700.f));
	Vec2 randomPositionTwo = Vec2(randomPositionOne.x + m_numGenerator.RollFloatInRangeOf(50.f, 200.f), randomPositionOne.y + m_numGenerator.RollFloatInRangeOf(0.f, 100.f));
	Vec2 randomPositionThree = Vec2(((randomPositionTwo.x - randomPositionOne.x) / 2) + randomPositionOne.x, randomPositionTwo.y + m_numGenerator.RollFloatInRangeOf(100.f, 200.f));

	m_triangle = Triangle2(randomPositionOne, randomPositionTwo, randomPositionThree);

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameNearestPoint::RenderPointsOnShapes()
{
	Vec2 nearestPointOnDisc = GetNearestPointOnDisc2D(m_referencePoint.m_center, m_disc.m_center, m_disc.m_radius);
	m_nearestPoints[0] = Disc2(nearestPointOnDisc, 4.f);

	Vec2 nearestPointOnCapsule = GetNearestPointOnCapsule2D(m_referencePoint.m_center, m_capsule);
	m_nearestPoints[1] = Disc2(nearestPointOnCapsule, 4.f);

	Vec2 nearestPointOnInfiniteLine = GetNearestPointOnInfiniteLine2D(m_referencePoint.m_center, m_infiniteLine);
	m_nearestPoints[2] = Disc2(nearestPointOnInfiniteLine, 4.f);

	Vec2 nearestPointOnLineSegment = GetNearestPointOnLineSegment2D(m_referencePoint.m_center, m_lineSegment);
	m_nearestPoints[3] = Disc2(nearestPointOnLineSegment, 4.f);

	Vec2 nearestPointOnAABB2 = GetNearestPointOnAABB2D(m_referencePoint.m_center, m_box);
	m_nearestPoints[4] = Disc2(nearestPointOnAABB2, 4.f);

	Vec2 nearestPointOnOBB2 = GetNearestPointOnOBB2D(m_referencePoint.m_center, m_orientedBox);
	m_nearestPoints[5] = Disc2(nearestPointOnOBB2, 4.f);

	Vec2 nearestPointOnTriangle = GetNearestPointOnTriangle2D(m_referencePoint.m_center, m_triangle);
	m_nearestPoints[6] = Disc2(nearestPointOnTriangle, 4.f);



	for(int shapeNum = 0; shapeNum < sizeof(m_nearestPoints) / sizeof(m_nearestPoints[0]); ++shapeNum)
	{
		AddVertsForDisc2D(m_shapeVerts, m_nearestPoints[shapeNum], Rgba8(250, 126, 0));
		AddVertsForLineSegment2D(m_shapeVerts, m_nearestPoints[shapeNum].m_center, m_referencePoint.m_center, 1.f, Rgba8(255, 255, 255, 30));
	}
}

