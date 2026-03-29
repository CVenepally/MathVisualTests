#include "Game/GameCurves2D.hpp"
#include "Engine/Core/DebugRender.hpp"
#include "Game/App.hpp"
#include "Game/GameCommon.hpp"
#include "Engine/Math/IntRange.hpp"
#include "Engine/Math/CurveUtils.hpp"

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GameCurves2D::GameCurves2D(App* owner)
	: m_theApp(owner)
{
	
	DebugRenderClear();

	CreatePanes();
	RandomizePositionsAndSizes();

	m_timeScale = 0.5f;

	m_currentEasingFunctionIndex = 0;

	m_timer = Timer(1.f, m_gameClock);
	m_timer.Start();	

	m_easingCurveBounds = AABB2(Vec2(260.f, 460.f), Vec2(524.f, 740.f));
	CreateBezierCurve();
	CreateHermiteSpline();
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GameCurves2D::~GameCurves2D()
{}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::Update()
{
	UpdateScreenCamera(); 
	TimeManipulation();
	KeyboardControls();

	ComputeDrivingDiscPosition();

	if(m_timer.HasPeriodElapsed())
	{
		m_timer.Stop();
		m_timer.Start();
	}

	if(m_splineTimer.HasPeriodElapsed())
	{
		m_splineTimer.Stop();
		m_splineTimer.Start();
	}

	AABB2 textPane;
	textPane = AABB2(Vec2(10.f, 765.f), Vec2(1590.f, 790.f));

	std::string hermiteText;

	if(m_renderBezier)
	{
		hermiteText = "Render Hermite";
	}
	else
	{
		hermiteText = "Rendering Bezier";
	}

	DebugAddScreenText("[F6/F7] Switch Modes, Mode: Curves 2D", textPane, 14.f, Vec2(0.f, 1.f), 0.f, Rgba8(0, 210, 220, 255));
	DebugAddScreenText(Stringf("[F8] Randomize, [W/E] Prev / Next Easing Funtion, [N/M] Curve Sub divisions(%d), [T] Slow Down, [H] %s", m_numSubDivisions, hermiteText.c_str()),
					   textPane, 12.f, Vec2(0.f, 0.f), 0.f, Rgba8(0, 210, 220, 255));

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::Render()
{
	g_theRenderer->BeginCamera(m_screenCamera);

	if(m_isDebugRender)
	{
		RenderPanes();
	}

	RenderEasingFunctions();

	if(m_renderBezier)
	{
		RenderBezierCurve();
	}
	else
	{
		RenderHermiteCurve();
	}

	RenderSpline();

	for(size_t index = 0; index < m_drivingDiscs.size(); ++index)
	{
		AddVertsForDisc2D(m_verts, m_drivingDiscs[index], Rgba8::WHITE);
	}

	for(size_t index = 0; index < m_greenPoints.size(); ++index)
	{
		AddVertsForDisc2D(m_verts, m_greenPoints[index], Rgba8::GREEN);
	}
	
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
void GameCurves2D::RenderPanes()
{
	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::ALPHA);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(nullptr);
	g_theRenderer->DrawVertexArray(m_paneVerts);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::RenderEasingFunctions()
{
	m_verts.clear();

	AddVertsForAABB2D(m_verts, m_easingCurveBounds, Rgba8(0, 0, 80, 255));

	for(int segment = 0; segment < 64; ++segment)
	{
		float currentSegmentStartTime = static_cast<float>(segment) / 64.f;
		float currentSegmentEndTime = static_cast<float>(segment + 1) / 64.f;

		float easedStartTime = m_easingFunctions[m_currentEasingFunctionIndex].m_functPtr(currentSegmentStartTime);
		float easedEndTime = m_easingFunctions[m_currentEasingFunctionIndex].m_functPtr(currentSegmentEndTime);

		float startX = Lerp(m_easingCurveBounds.m_mins.x, m_easingCurveBounds.m_maxs.x, currentSegmentStartTime);
		float startY = Lerp(m_easingCurveBounds.m_mins.y, m_easingCurveBounds.m_maxs.y, easedStartTime);

		float endX = Lerp(m_easingCurveBounds.m_mins.x, m_easingCurveBounds.m_maxs.x, currentSegmentEndTime);
		float endY = Lerp(m_easingCurveBounds.m_mins.y, m_easingCurveBounds.m_maxs.y, easedEndTime);

		LineSegment2 lineSegment = LineSegment2(Vec2(startX, startY), Vec2(endX, endY));
		AddVertsForLineSegment2D(m_verts, lineSegment, 1.f, Rgba8::GREY);
	}

	for(int segment = 0; segment < m_numSubDivisions; ++segment)
	{
		float currentSegmentStartTime = static_cast<float>(segment) / m_numSubDivisions;
		float currentSegmentEndTime = static_cast<float>(segment + 1) / m_numSubDivisions;

		float easedStartTime = m_easingFunctions[m_currentEasingFunctionIndex].m_functPtr(currentSegmentStartTime);
		float easedEndTime = m_easingFunctions[m_currentEasingFunctionIndex].m_functPtr(currentSegmentEndTime);

		float startX = Lerp(m_easingCurveBounds.m_mins.x, m_easingCurveBounds.m_maxs.x, currentSegmentStartTime);
		float startY = Lerp(m_easingCurveBounds.m_mins.y, m_easingCurveBounds.m_maxs.y, easedStartTime);

		float endX = Lerp(m_easingCurveBounds.m_mins.x, m_easingCurveBounds.m_maxs.x, currentSegmentEndTime);
		float endY = Lerp(m_easingCurveBounds.m_mins.y, m_easingCurveBounds.m_maxs.y, easedEndTime);

		LineSegment2 lineSegment = LineSegment2(Vec2(startX, startY), Vec2(endX, endY));
		AddVertsForLineSegment2D(m_verts, lineSegment, 1.f, Rgba8::GREEN);
	}

	AABB2 easingFuncNameBounds = AABB2(m_easingCurveBounds.m_mins.x, 410.f, m_easingCurveBounds.m_maxs.x, m_easingCurveBounds.m_mins.y);
	for(size_t index = 0; index < m_lineSegments.size(); ++index)
	{
		AddVertsForLineSegment2D(m_verts, m_lineSegments[index], 0.5f, Rgba8(Rgba8(50, 80, 150, 255)));
	}


	DebugAddScreenText(m_easingFunctions[m_currentEasingFunctionIndex].m_funcName, easingFuncNameBounds, 12.f, Vec2(0.5f, 0.5f),  0.f, Rgba8::GREEN);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::RenderBezierCurve()
{

	for(size_t index = 0; index < m_bezierPoints.size() - 1; ++index)
	{

		LineSegment2 line = LineSegment2(m_bezierPoints[index].m_center, m_bezierPoints[index + 1].m_center);

		AddVertsForLineSegment2D(m_verts, line, 1.f, Rgba8(30, 50, 180, 255));
	}

	for(int segment = 0; segment < 64; ++segment)
	{
		float currentSegmentStartTime = static_cast<float>(segment) / 64.f;
		float currentSegmentEndTime = static_cast<float>(segment + 1) / 64.f;

		Vec2 start = m_curve.EvaluateAtParametric(currentSegmentStartTime);
		Vec2 end = m_curve.EvaluateAtParametric(currentSegmentEndTime);

		LineSegment2 lineSegment = LineSegment2(start, end);
		AddVertsForLineSegment2D(m_verts, lineSegment, 1.f, Rgba8::GREY);
	}

	for(int segment = 0; segment < m_numSubDivisions; ++segment)
	{
		float currentSegmentStartTime = static_cast<float>(segment) / m_numSubDivisions;
		float currentSegmentEndTime = static_cast<float>(segment + 1) / m_numSubDivisions;

		Vec2 start = m_curve.EvaluateAtParametric(currentSegmentStartTime);
		Vec2 end = m_curve.EvaluateAtParametric(currentSegmentEndTime);

		LineSegment2 lineSegment = LineSegment2(start, end);
		AddVertsForLineSegment2D(m_verts, lineSegment, 1.f, Rgba8::GREEN);
	}

	for(size_t index = 0; index < m_bezierPoints.size(); ++index)
	{
		AddVertsForDisc2D(m_verts, m_bezierPoints[index], Rgba8(50, 80, 150, 255));
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::RenderHermiteCurve()
{

	for(int segment = 0; segment < 64; ++segment)
	{
		float currentSegmentStartTime = static_cast<float>(segment) / 64.f;
		float currentSegmentEndTime = static_cast<float>(segment + 1) / 64.f;

		Vec2 start = m_hCurve.EvaluateAtParametric(currentSegmentStartTime);
		Vec2 end = m_hCurve.EvaluateAtParametric(currentSegmentEndTime);

		LineSegment2 lineSegment = LineSegment2(start, end);
		AddVertsForLineSegment2D(m_verts, lineSegment, 1.f, Rgba8::GREY);
	}

	for(int segment = 0; segment < m_numSubDivisions; ++segment)
	{
		float currentSegmentStartTime = static_cast<float>(segment) / m_numSubDivisions;
		float currentSegmentEndTime = static_cast<float>(segment + 1) / m_numSubDivisions;

		Vec2 start = m_hCurve.EvaluateAtParametric(currentSegmentStartTime);
		Vec2 end = m_hCurve.EvaluateAtParametric(currentSegmentEndTime);

		LineSegment2 lineSegment = LineSegment2(start, end);
		AddVertsForLineSegment2D(m_verts, lineSegment, 1.f, Rgba8::GREEN);
	}

	AddVertsForDisc2D(m_verts, m_hCurve.m_startPoint, 5.f, Rgba8(50, 80, 150, 255));
	AddVertsForDisc2D(m_verts, m_hCurve.m_endPoint, 5.f, Rgba8(50, 80, 150, 255));
	AddVertsForRay2(m_verts, m_hCurve.m_startPoint, m_hCurve.m_initialVelocity, 10.f, 1.f,  Rgba8::RED);
	AddVertsForRay2(m_verts, m_hCurve.m_endPoint, m_hCurve.m_finalVelocity, 10.f, 1.f,  Rgba8::RED);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::RenderSpline()
{

	std::vector<CubicHermiteCurve2D> hermiteCurves;

	m_spline.GetHermiteCurves(hermiteCurves);

	for(int index = 0; index < static_cast<int>(hermiteCurves.size()); ++index)
	{
		CubicHermiteCurve2D currentCurve = hermiteCurves[index];

		for(int segment = 0; segment < 64; ++segment)
		{
			float currentSegmentStartTime = static_cast<float>(segment) / 64.f;
			float currentSegmentEndTime = static_cast<float>(segment + 1) / 64.f;

			Vec2 start = currentCurve.EvaluateAtParametric(currentSegmentStartTime);
			Vec2 end = currentCurve.EvaluateAtParametric(currentSegmentEndTime);

			LineSegment2 lineSegment = LineSegment2(start, end);
			AddVertsForLineSegment2D(m_verts, lineSegment, 1.f, Rgba8::GREY);
		}

		for(int segment = 0; segment < m_numSubDivisions; ++segment)
		{
			float currentSegmentStartTime = static_cast<float>(segment) / m_numSubDivisions;
			float currentSegmentEndTime = static_cast<float>(segment + 1) / m_numSubDivisions;

			Vec2 start = currentCurve.EvaluateAtParametric(currentSegmentStartTime);
			Vec2 end = currentCurve.EvaluateAtParametric(currentSegmentEndTime);

			LineSegment2 lineSegment = LineSegment2(start, end);
			AddVertsForLineSegment2D(m_verts, lineSegment, 1.f, Rgba8::GREEN);
		}
	}

	for(int posIndex = 0; posIndex < static_cast<int>(m_spline.m_positions.size()); ++posIndex)
	{
		AddVertsForDisc2D(m_verts, m_spline.m_positions[posIndex], 5.f, Rgba8(50, 80, 150, 255));
		if(m_spline.m_velocities[posIndex] != Vec2::ZERO)
		{
			AddVertsForDisc2D(m_verts, m_spline.m_velocities[posIndex], 5.f, Rgba8(50, 80, 150, 255));
			AddVertsForRay2(m_verts, m_spline.m_positions[posIndex], m_spline.m_velocities[posIndex], 10.f, 1.f, Rgba8::RED);
		}
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::CreateBezierCurve()
{

	m_bezierPoints.clear();

	FloatRange range = FloatRange(0.1f, 0.9f);

	Vec2 startUV = Vec2(range.GetRandomFloat(), range.GetRandomFloat());
	Vec2 guideOneUV = Vec2(range.GetRandomFloat(), range.GetRandomFloat());
	Vec2 guideTwoUV = Vec2(range.GetRandomFloat(), range.GetRandomFloat());
	Vec2 endUV = Vec2(range.GetRandomFloat(), range.GetRandomFloat());

	Vec2 startPoint = m_panes[2].GetPointAtUV(startUV);
	Vec2 guideOnePoint = m_panes[2].GetPointAtUV(guideOneUV);
	Vec2 guideTwoPoint = m_panes[2].GetPointAtUV(guideTwoUV);
	Vec2 endPoint = m_panes[2].GetPointAtUV(endUV);

	 m_curve = CubicBezierCurve2D(startPoint, guideOnePoint, guideTwoPoint, endPoint);

	 Disc2 dStartPoint = Disc2(m_curve.m_startPos, 5.f);
	 Disc2 dGuidePoint1 = Disc2(m_curve.m_guidePos1, 5.f);
	 Disc2 dGuidePoint2 = Disc2(m_curve.m_guidePos2, 5.f);
	 Disc2 dEndPoint = Disc2(m_curve.m_endPos, 5.f);

	 m_bezierPoints.push_back(dStartPoint);
	 m_bezierPoints.push_back(dGuidePoint1);
	 m_bezierPoints.push_back(dGuidePoint2);
	 m_bezierPoints.push_back(dEndPoint);

	 m_hCurve = CubicHermiteCurve2D(m_curve);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::CreateHermiteSpline()
{

	std::vector<Vec2> positions;

	IntRange numExtraPoints = IntRange(1, 4);
	FloatRange vRange = FloatRange(0.1f, 0.9f);
	FloatRange uOffsetRange = FloatRange(0.1f, 0.3f);

	int numPoints = numExtraPoints.GetRandomInt();
	float currentUValue = 0.1f;

	Vec2 startPointUV;
	startPointUV.x = currentUValue;
	startPointUV.y = vRange.GetRandomFloat();
	Vec2 startPos = m_panes[0].GetPointAtUV(startPointUV);

	positions.push_back(startPos);

	for(int point = 0; point < numPoints; ++point)
	{

		currentUValue += uOffsetRange.GetRandomFloat();

		currentUValue = GetClamped(currentUValue, currentUValue, 0.9f);

		Vec2 newPointUV;
		newPointUV.x = currentUValue;
		newPointUV.y = vRange.GetRandomFloat();

		Vec2 newPos = m_panes[0].GetPointAtUV(newPointUV);
		
		positions.push_back(newPos);
	}

	m_spline = Spline(positions);

	m_splineTimer = Timer(static_cast<float>(m_spline.m_hermiteCurves.size()), m_gameClock);
	m_splineTimer.Start();
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::ComputeDrivingDiscPosition()
{	
	m_drivingDiscs.clear();
	m_greenPoints.clear();
	m_lineSegments.clear();

	float elapsedTime = static_cast<float>(m_timer.GetElapsedTime());
	float elapsedFraction = static_cast<float>(m_timer.GetElapsedFraction());

	// easing
	float easeTime = m_easingFunctions[m_currentEasingFunctionIndex].m_functPtr(elapsedTime);
	Disc2 easingDisc;
	easingDisc.m_center.x =  Lerp(m_easingCurveBounds.m_mins.x, m_easingCurveBounds.m_maxs.x, elapsedTime);
	easingDisc.m_center.y = Lerp(m_easingCurveBounds.m_mins.y, m_easingCurveBounds.m_maxs.y, easeTime);
	easingDisc.m_radius = 5.f;
	m_drivingDiscs.push_back(easingDisc);

	LineSegment2 ls1 = LineSegment2(easingDisc.m_center, Vec2(easingDisc.m_center.x, m_easingCurveBounds.m_mins.y));
	LineSegment2 ls2 = LineSegment2(easingDisc.m_center, Vec2(m_easingCurveBounds.m_mins.x, easingDisc.m_center.y));

	m_lineSegments.push_back(ls1);
	m_lineSegments.push_back(ls2);

	if(m_renderBezier)
	{
		// bezier
		Disc2 bezierDisc;
		bezierDisc.m_center = m_curve.EvaluateAtParametric(elapsedTime);
		bezierDisc.m_radius = 5.f;
		m_drivingDiscs.push_back(bezierDisc);

		// green bezier
		Disc2 greenDiscBezier;
		float distance = m_curve.GetApproximateLength(m_numSubDivisions) * elapsedFraction;
		greenDiscBezier.m_center = m_curve.EvaluateAtApproximateDistance(distance, m_numSubDivisions);
		greenDiscBezier.m_radius = 5.f;
		m_greenPoints.push_back(greenDiscBezier);
	}
	else
	{
		// bezier
		Disc2 bezierDisc;
		bezierDisc.m_center = m_hCurve.EvaluateAtParametric(elapsedTime);
		bezierDisc.m_radius = 5.f;
		m_drivingDiscs.push_back(bezierDisc);

		// green bezier
		Disc2 greenDiscBezier;
		float distance = m_hCurve.GetApproximateLength(m_numSubDivisions) * elapsedFraction;
		greenDiscBezier.m_center = m_hCurve.EvaluateAtApproximateDistance(distance, m_numSubDivisions);
		greenDiscBezier.m_radius = 5.f;
		m_greenPoints.push_back(greenDiscBezier);
	}

	// spline
	Disc2 splineDisc;
	splineDisc.m_center = m_spline.EvaluateAtParametric(static_cast<float>(m_splineTimer.GetElapsedTime()));
	splineDisc.m_radius = 5.f;
	m_drivingDiscs.push_back(splineDisc);

	// green spline
	Disc2 greenDiscSpline;
	float distance = m_spline.GetApproximateLength(m_numSubDivisions) * static_cast<float>(m_splineTimer.GetElapsedFraction());
	greenDiscSpline.m_center = m_spline.EvaluateAtApproximateDistance(distance, m_numSubDivisions);
	greenDiscSpline.m_radius = 5.f;
	m_greenPoints.push_back(greenDiscSpline);
	
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
float GameCurves2D::Custom(float time)
{

	float newTime = CosDegrees(180.f * SmoothStep3(time)) * 0.8f;

	float t = (CosDegrees(360.f * SmoothStart2(newTime)) * SinDegrees(360.f * SmoothStop2(newTime))) * 0.5f + 0.5f;
	
	return t;
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::RandomizePositionsAndSizes()
{

	IntRange range = IntRange(0, NUM_EASING_FUNCS - 1);

	m_currentEasingFunctionIndex = range.GetRandomInt();

	CreateBezierCurve();
	CreateHermiteSpline();

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::KeyboardControls()
{

	if(g_inputSystem->WasKeyJustPressed(KEYCODE_F1))
	{
		m_isDebugRender = !m_isDebugRender;
	}

	if(g_inputSystem->WasKeyJustPressed('N') && m_numSubDivisions > 1)
	{
		m_numSubDivisions = static_cast<int>(m_numSubDivisions * 0.5f);
	}
	
	if(g_inputSystem->WasKeyJustPressed('M'))
	{
		m_numSubDivisions *= 2;
	}

	if(g_inputSystem->WasKeyJustPressed('E'))
	{
		m_currentEasingFunctionIndex = (m_currentEasingFunctionIndex + 1) % NUM_EASING_FUNCS;
	}

	if(g_inputSystem->WasKeyJustPressed('W'))
	{
		m_currentEasingFunctionIndex = (m_currentEasingFunctionIndex - 1);

		if(m_currentEasingFunctionIndex < 0)
		{
			m_currentEasingFunctionIndex = NUM_EASING_FUNCS - 1;
		}
	}

	
	if(g_inputSystem->WasKeyJustPressed('H'))
	{
		m_renderBezier = !m_renderBezier;
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameCurves2D::CreatePanes()
{
	AABB2 splinePane = AABB2(Vec2(10.f, 10.f), Vec2(1590.f, 395.f));
	m_panes.push_back(splinePane);

	AABB2 easingFuncPane;
	easingFuncPane = AABB2(Vec2(10.f, 405.f), Vec2(795.f, 755.f));
	m_panes.push_back(easingFuncPane);

	AABB2 bezierPane;
	bezierPane = AABB2(Vec2(805.f, 405.f), Vec2(1590.f, 755.f));
	m_panes.push_back(bezierPane);

	for(size_t paneIndex = 0; paneIndex < m_panes.size(); ++paneIndex)
	{
		AddVertsForAABB2D(m_paneVerts, m_panes[paneIndex], Rgba8(120, 0, 0, 150));
	}

}
