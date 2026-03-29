#pragma once

#include "Game/Game.hpp"
#include "Engine/Math/LineSegment2.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Engine/Math/EasingFunctions.hpp"
#include "Engine/Math/CurveUtils.hpp"
#include "Engine/Core/Timer.hpp"

#include <string>
//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
typedef float (EasingFuncPtr)(float time);

constexpr int NUM_EASING_FUNCS = 16;

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
struct EasingFunction
{
	std::string m_funcName;

	EasingFuncPtr* m_functPtr = nullptr;

};

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
class GameCurves2D : public Game
{
public:
	GameCurves2D(App* owner);
	void CreatePanes();
	~GameCurves2D();

	virtual void Update() override;
	virtual void Render() override;
	virtual void RandomizePositionsAndSizes() override;
	virtual void KeyboardControls() override;

	void RenderPanes();
	void RenderEasingFunctions();
	void RenderBezierCurve();
	void RenderHermiteCurve();
	void RenderSpline();

	void CreateBezierCurve();
	void CreateHermiteSpline();
	
	void ComputeDrivingDiscPosition();

	static float Custom(float time);

public:
	App* m_theApp = nullptr;
	
	bool m_isDebugRender = false;
	bool m_renderBezier = true;

	std::vector<AABB2> m_panes;
	std::vector<Vertex_PCU> m_verts;
	std::vector<Vertex_PCU> m_paneVerts;

	AABB2 m_easingCurveBounds;

	int m_numSubDivisions = 64;
	int m_currentEasingFunctionIndex;
	
	Disc2 m_easeDrivingDisc;
	std::vector<Disc2> m_bezierPoints;
	std::vector<LineSegment2> m_lineSegments;

	std::vector<Disc2> m_drivingDiscs;
	std::vector<Disc2> m_greenPoints;

	Timer m_timer;
	Timer m_splineTimer;

	CubicBezierCurve2D  m_curve;
	CubicHermiteCurve2D m_hCurve;
	Spline				m_spline;

	EasingFunction m_easingFunctions[NUM_EASING_FUNCS] = {

		{"SmoothStart2", SmoothStart2},
		{"SmoothStart3", SmoothStart3},
		{"SmoothStart4", SmoothStart4},
		{"SmoothStart5", SmoothStart5},
		{"SmoothStart6", SmoothStart6},
		{"SmoothStop2",  SmoothStop2},
		{"SmoothStop3",  SmoothStop3},
		{"SmoothStop4",  SmoothStop4},
		{"SmoothStop5",  SmoothStop5},
		{"SmoothStop6",  SmoothStop6},
		{"SmoothStep3",  SmoothStep3},
		{"SmoothStep5",  SmoothStep5},
		{"Hesitate3",    Hesitate3},
		{"Hesitate5",    Hesitate5},
		{"What is this???",		 Custom},	
		{"Linear",		 Linear}
	};

};