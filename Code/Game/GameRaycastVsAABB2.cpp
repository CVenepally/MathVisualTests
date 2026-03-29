#include "Game/GameRaycastVsAABB2.hpp"
#include "Game/App.hpp"

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GameRaycastVsAABB2::GameRaycastVsAABB2(App* owner)
	: m_theApp(owner)
{
	m_ray.m_start = Vec2(200.f, 100.f);
	m_ray.m_end = Vec2(200.f, 600.f);

	m_lineSegmentLengthRange = FloatRange(50.f, 150.f);
	RandomizePositionsAndSizes();

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GameRaycastVsAABB2::~GameRaycastVsAABB2()
{}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsAABB2::Update()
{

	UpdateScreenCamera();
	TimeManipulation();
	KeyboardControls();

	CheckRaycast();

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
void GameRaycastVsAABB2::Render()
{

	g_theRenderer->BeginCamera(m_screenCamera);

	m_shapeVerts.clear();

	RenderAABB2s();
	RenderHitAABB2();

	m_ray = LineSegment2(m_ray.m_start, m_ray.m_end);
	AddVertsForRay2(m_shapeVerts, m_ray.m_start, m_ray.m_end, 20.f, 1.f, m_originalRayColor);

	if(m_didImpact)
	{
		AddVertsForRay2(m_shapeVerts, m_ray.m_start, m_impactPoint.m_center, 20.f, 1.f, Rgba8::ORANGE);
	}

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
void GameRaycastVsAABB2::RandomizePositionsAndSizes()
{

	m_AABB2s.clear();

	for(int lineSegmentNum = 0; lineSegmentNum < 8; ++lineSegmentNum)
	{
		Vec2 boxMins = Vec2(m_numGenerator.RollFloatInRangeOf(100.f, 1200.f), m_numGenerator.RollFloatInRangeOf(50.f, 550.f));
		Vec2 boxMaxs = Vec2(boxMins.x + m_numGenerator.RollFloatInRangeOf(50.f, 250.f), boxMins.y + m_numGenerator.RollFloatInRangeOf(50.f, 250.f));

		AABB2 box(boxMins, boxMaxs);

		m_AABB2s.push_back(box);
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsAABB2::KeyboardControls()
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
void GameRaycastVsAABB2::RenderAABB2s()
{

	for(int boxNum = 0; boxNum < static_cast<int>(m_AABB2s.size()); ++boxNum)
	{
		//AddVertsForAABB2D(m_shapeVerts, m_AABB2s[boxNum], 1.f, Rgba8(50, 80, 150, 255));
		AddVertsForAABB2D(m_shapeVerts, m_AABB2s[boxNum], Rgba8(50, 80, 150, 255));
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsAABB2::RenderHitAABB2()
{

	if(m_didImpact)
	{
		AddVertsForAABB2D(m_shapeVerts, m_hitAABB2, Rgba8(100, 150, 255, 255));
		AddVertsForRay2(m_shapeVerts, m_impactPoint.m_center, m_impactPoint.m_center + m_reflectedRayEndPos, 20.f, 1.f, Rgba8::CYAN);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameRaycastVsAABB2::CheckRaycast()
{

	m_didImpact = false;

	RaycastResult2D closestRayCastResult;
	closestRayCastResult.m_impactDistance = 9999999.f;

	for(int boxIndex = 0; boxIndex < static_cast<int>(m_AABB2s.size()); ++boxIndex)
	{
		RaycastResult2D rayVsBox = RaycastVsAABB2D(m_ray.m_start, m_rayFwdNormal, (m_ray.m_end - m_ray.m_start).GetLength(), m_AABB2s[boxIndex]);

		if(rayVsBox.m_didImpact && rayVsBox.m_impactDistance < closestRayCastResult.m_impactDistance)
		{
			closestRayCastResult = rayVsBox;
			m_hitAABB2			 = m_AABB2s[boxIndex];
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
void GameRaycastVsAABB2::RenderText()
{
	g_gameFont = g_theRenderer->CreateOrGetBitmapFont("Data/Fonts/Font");
	std::vector<Vertex_PCU> textVerts;

	float cellHeight = 12.f;
	float fontAspect = 1.f;

	std::string multiLineTextOne = "Mode: Raycast vs AABB2\n\n[F7] Next Mode\n[F6] Previous Mode\n[F8] Randomize Shape Sizes and \n     Positions";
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
