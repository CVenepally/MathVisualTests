#include "Game/GameRaycastVsLineSegment.hpp"
#include "Game/App.hpp"

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GameRaycastVsLineSegment::GameRaycastVsLineSegment(App* owner)
	: m_theApp(owner)
{
	m_ray.m_start = Vec2(200.f, 100.f);
	m_ray.m_end = Vec2(200.f, 600.f);

	m_lineSegmentLengthRange = FloatRange(50.f, 150.f);
	RandomizePositionsAndSizes();

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GameRaycastVsLineSegment::~GameRaycastVsLineSegment()
{}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsLineSegment::Update()
{

	UpdateScreenCamera(); 
	TimeManipulation();
	KeyboardControls();

	CheckRaycast();

	m_hitLineSegment = LineSegment2();
	m_rayFwdNormal = (m_ray.m_end - m_ray.m_start).GetNormalized();

	if(m_didImpact)
	{
		m_originalRayColor = Rgba8::GREY;
	}

	if(!m_didImpact)
	{
		m_originalRayColor = Rgba8::WHITE;
	}

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsLineSegment::Render()
{
	g_theRenderer->BeginCamera(m_screenCamera);

	m_shapeVerts.clear();

	RenderLineSegments();

	m_ray = LineSegment2(m_ray.m_start, m_ray.m_end);
	AddVertsForRay2(m_shapeVerts, m_ray.m_start, m_ray.m_end, 20.f, 1.f, m_originalRayColor);

	if(m_didImpact)
	{
		AddVertsForRay2(m_shapeVerts, m_ray.m_start, m_impactPoint.m_center, 20.f, 1.f, Rgba8::ORANGE);
	}

	RenderHitLineSegment();

	AddVertsForDisc2D(m_shapeVerts, m_impactPoint, Rgba8::WHITE);

	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::ALPHA);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(nullptr);
	g_theRenderer->DrawVertexArray(m_shapeVerts);

	RenderText();

	g_theRenderer->EndCamera(m_screenCamera);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsLineSegment::RandomizePositionsAndSizes()
{

	m_lineSegments.clear();

	for(int lineSegmentNum = 0; lineSegmentNum < 15; ++lineSegmentNum)
	{
		
		Vec2 startPoint = Vec2(m_numGenerator.RollFloatInRangeOf(50.f, 1500.f), m_numGenerator.RollFloatInRangeOf(5.f, 700.f));
		Vec2 endPoint = startPoint + Vec2::MakeFromPolarDegrees(m_numGenerator.RollNewAngleInRange(10.f, 180.f), m_numGenerator.RollFloatInRangeOf(100.f, 300.f));

		LineSegment2 lineSegment(startPoint, endPoint);

		m_lineSegments.push_back(lineSegment);
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsLineSegment::KeyboardControls()
{

	float moveSpeed = 250.f * m_gameClock->GetDeltaSeconds();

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

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsLineSegment::RenderLineSegments()
{

	for(int lineSegIndex = 0; lineSegIndex < static_cast<int>(m_lineSegments.size()); ++lineSegIndex)
	{
		AddVertsForLineSegment2D(m_shapeVerts, m_lineSegments[lineSegIndex], 1.f, Rgba8(50, 80, 150, 255));
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsLineSegment::RenderHitLineSegment()
{

	if(m_didImpact)
	{
		AddVertsForLineSegment2D(m_shapeVerts, m_hitLineSegment, 1.f, Rgba8(100, 150, 255, 255));
		AddVertsForRay2(m_shapeVerts, m_impactPoint.m_center, m_impactPoint.m_center + m_reflectedRayEndPos, 20.f, 1.f, Rgba8::CYAN);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsLineSegment::CheckRaycast()
{

	m_didImpact = false;

	RaycastResult2D closestRayCastResult;
	closestRayCastResult.m_impactDistance = 9999999.f;

	for(int segIndex = 0; segIndex < static_cast<int>(m_lineSegments.size()); ++segIndex)
	{
		RaycastResult2D rayVsLineSegment = RaycastVsLineSegment2D(m_ray.m_start, m_rayFwdNormal, (m_ray.m_end - m_ray.m_start).GetLength(), m_lineSegments[segIndex]);

		if(rayVsLineSegment.m_didImpact && rayVsLineSegment.m_impactDistance < closestRayCastResult.m_impactDistance)
		{
			closestRayCastResult = rayVsLineSegment;
			m_hitLineSegment	 = m_lineSegments[segIndex];
			m_didImpact			 = true;
		}
	}
	m_reflectedRayEndPos = (m_ray.m_end - m_ray.m_start).GetReflected(closestRayCastResult.m_impactNormal);
	m_reflectedRayEndPos.Normalize();
	m_reflectedRayEndPos.SetLength(100.f);
	m_reflectedRay = LineSegment2(m_impactPoint.m_center, m_impactPoint.m_center + m_reflectedRayEndPos);
	m_impactPoint = Disc2(closestRayCastResult.m_impactPos, 5.f);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsLineSegment::RenderText()
{

	g_gameFont = g_theRenderer->CreateOrGetBitmapFont("Data/Fonts/Font");
	std::vector<Vertex_PCU> textVerts;

	float cellHeight = 12.f;
	float fontAspect = 1.f;

	std::string multiLineTextOne = "Mode: Raycast vs Linesegment 2D\n\n[F7] Next Mode\n[F6] Previous Mode\n[F8] Randomize Shape Sizes and \n     Positions";
	std::string multiLineTextTwo = "Mode Controls\n\n[Left Click / WSAD] Set and Move Ray Start Point\n[Right Click / IJKL] Set and move ray endpoint\n[Arrow Keys] Move Ray";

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

	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::ALPHA);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(&g_gameFont->GetTexture());
	g_theRenderer->DrawVertexArray(textVerts);

}
