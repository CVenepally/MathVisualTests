#include "Game/GameTestShapes3D.hpp"
#include "Game/GameCommon.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Core/DebugRender.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Core/Timer.hpp"

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
struct TestAABB3
{
	AABB3		   m_box;
	Texture*       m_texture = nullptr;
	RasterizerMode m_rasterMode = RasterizerMode::SOLID_CULL_BACK;

	Rgba8 m_tint  = Rgba8::WHITE;

	bool m_isOverlapping = false;
	bool m_isWireframe   = false;

};

struct TestOBB3
{
	OBB3					m_orientedBox;
	Texture*				m_texture		= nullptr;
	RasterizerMode			m_rasterMode	= RasterizerMode::SOLID_CULL_BACK;
	Rgba8					m_tint			= Rgba8::WHITE;
	bool					m_isOverlapping = false;
	bool					m_isWireframe	= false;
	EulerAngles				m_orientation	= EulerAngles();
};

struct TestSphere
{
	Sphere		   m_sphere;
	Texture*	   m_texture = nullptr;
	RasterizerMode m_rasterMode = RasterizerMode::SOLID_CULL_BACK;

	Rgba8 m_tint  = Rgba8::WHITE;

	int	 m_numSlices = 0;
	int	 m_numStacks = 0;
	bool m_isOverlapping = false;
	bool m_isWireframe   = false;

};

struct TestCylinder
{
	Cylinder3D		m_cylinder;
	Texture*		m_texture = nullptr;
	RasterizerMode	m_rasterMode = RasterizerMode::SOLID_CULL_BACK;

	Rgba8 m_tint = Rgba8::WHITE;

	int	 m_numSlices = 0;

	bool m_isOverlapping = false;
	bool m_isWireframe = false;


};

std::vector<TestAABB3>    m_testBoxes;
std::vector<TestSphere>   m_testSpheres;
std::vector<TestCylinder> m_testCylinders;
std::vector<TestOBB3>	  m_testOBB3;

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GameTestShapes3D::GameTestShapes3D(App* owner)
	:m_app(owner)
{
	
	textBox = AABB2(Vec2(5.f, 10.f), Vec2(1595.f, 792.f));
	m_texture = g_theRenderer->CreateOrGetTextureFromFile("Data/Images/Texture.png");

	RandomizePositionsAndSizes();
	AddGameModeText();
	InitializeOriginBasisVerts();

	m_raycastResult.m_rayMaxLength = 6.f;
	m_cameraPosition = Vec3(-4.0f, 2.f, 2.f);

	m_lerpTimer = Timer(1., &Clock::GetSystemClock());
	m_lerpTimer.Start();

	m_worldCamera.m_viewportBounds = AABB2(Vec2::ZERO, Vec2(static_cast<float>(g_theWindow->GetClientDimensions().x), static_cast<float>(g_theWindow->GetClientDimensions().y)));
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
GameTestShapes3D::~GameTestShapes3D()
{



}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::Update()
{
	KeyboardControls();
	UpdateCameras();
	
	MoveShape();

	m_fwdNormal = m_cameraOrientation.GetAsMatrix_IFwd_JLeft_KUp().GetIBasis3D();

	GetNearestPoints();
	
	RaycastResults();

	CheckShapeOverlaps();

	if(m_raycastResult.m_didImpact && !m_didGrabObject)
	{
		DebugAddScreenText("[LMB] Grab Object", textBox, 12.f, Vec2(1.f, 0.92f), 0.f, Rgba8(0, 210, 220, 255));
	}

	if(m_didGrabObject)
	{
		DebugAddScreenText("[LMB] Release Object", textBox, 12.f, Vec2(1.f, 0.92f), 0.f, Rgba8(0, 210, 220, 255));
	}

	if(m_didGrabObject && m_grabbedOBB)
	{
		int index = 0;
		for(int i = 0; i < static_cast<int>(m_testOBB3.size()); ++i)
		{
			if(&m_testOBB3[i].m_orientedBox == m_grabbedOBB)
			{
				index = i;
			}
		}

		int yaw		= static_cast<int>(m_testOBB3[index].m_orientation.m_yawDegrees);
		int pitch	= static_cast<int>(m_testOBB3[index].m_orientation.m_pitchDegrees);
		int roll	= static_cast<int>(m_testOBB3[index].m_orientation.m_rollDegrees);

		std::string orientationText = Stringf("Yaw: %d\nPitch: %d\nRoll: %d\n", yaw, pitch, roll);
		std::string toolTips = Stringf("[U/I] Yaw\n[J/K] Pitch\n[N/M] Roll\n[O]Set to Zero");

		DebugAddScreenText("Grabbed OBB\n" + orientationText + toolTips, textBox, 14.f, Vec2(1.f, 0.87f), 0.f, Rgba8::WHITE);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::Render()
{

	g_theRenderer->BeginCamera(m_worldCamera);

	RenderScreenCursor();
	RenderRaycast();
	RenderPlane(100.f);
	RenderShapes();
	RenderNearestPoints();

	g_theRenderer->EndCamera(m_worldCamera);
	DebugRenderWorld(m_worldCamera);

	g_theRenderer->BeginCamera(m_screenCamera);


	g_theRenderer->EndCamera(m_screenCamera);
	DebugRenderScreen(m_screenCamera);

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::KeyboardControls()
{

	Vec2 cursorDelta = g_inputSystem->GetCursorClientDelta();

	m_cameraOrientation.m_yawDegrees -= cursorDelta.x * m_lookSpeed * 0.025f;
	m_cameraOrientation.m_pitchDegrees += cursorDelta.y * m_lookSpeed * 0.025f;

	m_cameraOrientation.m_pitchDegrees = GetClamped(m_cameraOrientation.m_pitchDegrees, -89.9f, 89.9f);

	Vec3 fwdNormal;
	Vec3 leftNormal;
	Vec3 upNormal;

	m_cameraOrientation.GetAsVectors_IFwd_JLeft_KUp(fwdNormal, leftNormal, upNormal);

	fwdNormal = Vec3(fwdNormal.x, fwdNormal.y, 0.f);

	fwdNormal = fwdNormal.GetNormalized();

	if(g_inputSystem->IsKeyDown('W'))
	{
		m_cameraPosition += fwdNormal * m_moveSpeed * m_gameClock->GetDeltaSeconds();
	}
	
	if(g_inputSystem->IsKeyDown('S'))
	{
		m_cameraPosition -= fwdNormal * m_moveSpeed * m_gameClock->GetDeltaSeconds();
	}

	if(g_inputSystem->IsKeyDown('A'))
	{
		m_cameraPosition += leftNormal * m_moveSpeed * m_gameClock->GetDeltaSeconds();
	}

	if(g_inputSystem->IsKeyDown('D'))
	{
		m_cameraPosition -= leftNormal * m_moveSpeed * m_gameClock->GetDeltaSeconds();
	}
	
	if(g_inputSystem->IsKeyDown('E'))
	{
		m_cameraPosition += Vec3(0.f, 0.f, 1.f) * m_moveSpeed * m_gameClock->GetDeltaSeconds();
	}

	if(g_inputSystem->IsKeyDown('Q'))
	{
		m_cameraPosition -= Vec3(0.f, 0.f, 1.f) * m_moveSpeed * m_gameClock->GetDeltaSeconds();
	}

	if(g_inputSystem->WasKeyJustPressed(' '))
	{
		m_isRaycastLocked = !m_isRaycastLocked;
	}

	if(g_inputSystem->WasKeyJustPressed(KEYCODE_LEFT_MOUSE))
	{
		if(!m_didGrabObject)
		{
			if(m_grabbableBoxIndex >= 0)
			{
				m_grabbedBox = &m_testBoxes[m_grabbableBoxIndex].m_box;
				m_didGrabObject = true;

				Mat44 worldToCamTransform = m_worldCamera.GetWorldToCameraTransform();

				m_grabbedObjectCenter = worldToCamTransform.TransformPosition3D(m_grabbedBox->GetCenter());
				
			}

			if(m_grabbableOBBIndex >= 0)
			{
				m_grabbedOBB = &m_testOBB3[m_grabbableOBBIndex].m_orientedBox;
				m_didGrabObject = true;

				Mat44 worldToCamTransform = m_worldCamera.GetWorldToCameraTransform();

				m_grabbedObjectCenter = worldToCamTransform.TransformPosition3D(m_grabbedOBB->m_center);

			}

			if(m_grabbableSphereIndex >= 0)
			{
				m_grabbedSphere = &m_testSpheres[m_grabbableSphereIndex].m_sphere;
				m_didGrabObject = true;

				Mat44 worldToCamTransform = m_worldCamera.GetWorldToCameraTransform();

				m_grabbedObjectCenter = worldToCamTransform.TransformPosition3D(m_grabbedSphere->GetCenter());

			}			
			
			if(m_grabbableCylinderIndex >= 0)
			{
				m_grabbedCylinder = &m_testCylinders[m_grabbableCylinderIndex].m_cylinder;
				m_didGrabObject = true;

				Mat44 worldToCamTransform = m_worldCamera.GetWorldToCameraTransform();

				m_grabbedObjectCenter = worldToCamTransform.TransformPosition3D(m_grabbedCylinder->GetCenter());

			}
		}
		else
		{
			m_grabbedBox = nullptr;
			m_grabbedSphere = nullptr;
			m_grabbedCylinder = nullptr;
			m_grabbedOBB = nullptr;

			m_didGrabObject = false;
		}
	}

	if(m_didGrabObject)
	{
		if(m_grabbedOBB)
		{
			int index = 0;
			for(int i = 0; i < static_cast<int>(m_testOBB3.size()); ++i)
			{
				if(&m_testOBB3[i].m_orientedBox == m_grabbedOBB)
				{
					index = i;
				}
			}

			if(g_inputSystem->WasKeyJustPressed('U'))
			{	
				m_testOBB3[index].m_orientation.m_yawDegrees -= 10.f;
			}

			if(g_inputSystem->WasKeyJustPressed('I'))
			{
				m_testOBB3[index].m_orientation.m_yawDegrees += 10.f;
			}

			if(g_inputSystem->WasKeyJustPressed('J'))
			{
				m_testOBB3[index].m_orientation.m_pitchDegrees -= 10.f;
			}

			if(g_inputSystem->WasKeyJustPressed('K'))
			{
				m_testOBB3[index].m_orientation.m_pitchDegrees += 10.f;
			}

			if(g_inputSystem->WasKeyJustPressed('N'))
			{
				m_testOBB3[index].m_orientation.m_rollDegrees -= 10.f;
			}

			if(g_inputSystem->WasKeyJustPressed('M'))
			{
				m_testOBB3[index].m_orientation.m_rollDegrees += 10.f;
			}

			if(g_inputSystem->WasKeyJustPressed('O'))
			{
				m_testOBB3[index].m_orientation.m_yawDegrees	 = 0.f;
				m_testOBB3[index].m_orientation.m_pitchDegrees = 0.f;
				m_testOBB3[index].m_orientation.m_rollDegrees	 = 0.f;
			}

			m_testOBB3[index].m_orientation.GetAsVectors_IFwd_JLeft_KUp(m_grabbedOBB->m_iBasis, m_grabbedOBB->m_jBasis, m_grabbedOBB->m_kBasis);
		}
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RandomizePositionsAndSizes()
{
	
	m_testBoxes.clear();
	m_testSpheres.clear();
	m_testCylinders.clear();
	m_testOBB3.clear();

	RandomizeAABB3();
	RandomizeOBB3();
	RandomizeSpheres();
	RandomizeCylinders();
	RandomizePlane();
}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::UpdateWorldCamera()
{

	m_worldCamera.SetPositionAndOrientation(m_cameraPosition, m_cameraOrientation);

	Mat44 cameraToRenderMatrix;

	cameraToRenderMatrix.SetIJKT3D(Vec3(0.f, 0.f, 1.f), Vec3(-1.f, 0.f, 0.f), Vec3(0.f, 1.f, 0.f), Vec3(0.f, 0.f, 0.f));

	m_worldCamera.SetCameraToRenderTransform(cameraToRenderMatrix);
	m_worldCamera.SetPerspectiveView(g_theWindow->GetConfig().m_aspectRatio, 60.f, 0.1f, 100.f);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::UpdateCameras()
{

	UpdateScreenCamera();
	UpdateWorldCamera();

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::InitializeOriginBasisVerts()
{

	DebugAddWorldBasis(-1.f, DebugRenderMode::USE_DEPTH);

	EulerAngles xOrientation = EulerAngles(-90.f, 0.f, 0.f);
	Mat44 xOrientationMatrix = xOrientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 xTranslation = Vec3(0.2f, 0.f, 0.3f);
	xOrientationMatrix.SetTranslation3D(xTranslation);

	EulerAngles yOrientation = EulerAngles(180.f, 0.f, 0.f);
	Mat44 yOrientationMatrix = yOrientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 yTranslation = Vec3(0.f, 0.2f, 0.3f);
	yOrientationMatrix.SetTranslation3D(yTranslation);

	EulerAngles zOrientation = EulerAngles(180.f, 0.f, 90.f);
	Mat44 zOrientationMatrix = zOrientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 zTranslation = Vec3(0.f, -0.5f, 0.3f);
	zOrientationMatrix.SetTranslation3D(zTranslation);

	DebugAddWorldText("X - Forward", xOrientationMatrix, 0.125f, Vec2(0.f, 0.f), -1.f, Rgba8::RED, Rgba8::RED, DebugRenderMode::USE_DEPTH);
	DebugAddWorldText("Y - Left", yOrientationMatrix, 0.125f, Vec2(1.f, 0.f), -1.f, Rgba8::GREEN, Rgba8::GREEN, DebugRenderMode::USE_DEPTH);
	DebugAddWorldText("Z - Up", zOrientationMatrix, 0.125f, Vec2(0.f, 0.f), -1.f, Rgba8::BLUE, Rgba8::BLUE, DebugRenderMode::USE_DEPTH);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RenderScreenCursor()
{
	std::vector<Vertex_PCU> cursorVerts;
	Vec3 fwdNormal = m_cameraOrientation.GetAsMatrix_IFwd_JLeft_KUp().GetIBasis3D();

	Vec3 cursorPosition = m_cameraPosition + fwdNormal * 0.2f;

	Vec3 cursorFwdNormal = Vec3(1.f, 0.f, 0.f);
	Vec3 cursorLeftNormal = Vec3(0.f, 1.f, 0.f);
	Vec3 cursorUpNormal = Vec3(0.f, 0.f, 1.f);

	float headLength = 0.01f;
	float tailLength = 0.003f;
	float headRadius = 0.0003f;
	float tailRadius = 0.0009f;

	AddVertsForArrow3D(cursorVerts, cursorPosition, cursorFwdNormal, headLength, tailLength, headRadius, tailRadius, Rgba8::RED, AABB2::ZERO_TO_ONE, 4);
	AddVertsForArrow3D(cursorVerts, cursorPosition, cursorLeftNormal, headLength, tailLength, headRadius, tailRadius, Rgba8::GREEN, AABB2::ZERO_TO_ONE, 4);
	AddVertsForArrow3D(cursorVerts, cursorPosition, cursorUpNormal, headLength, tailLength, headRadius, tailRadius, Rgba8::BLUE, AABB2::ZERO_TO_ONE, 4);

	g_theRenderer->SetModelConstants();
	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::OPAQUE);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(nullptr);
	g_theRenderer->DrawVertexArray(cursorVerts);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::AddGameModeText()
{
	DebugAddScreenText("Mode: Test Shapes 3D\n\n[F7] Next Mode\n[F6] Previous Mode\n[F8] Randomize Shape Sizes and \n     Positions", textBox, 12.f, Vec2(0.f, 1.f), -1.f, Rgba8(0, 210, 220, 255));
	DebugAddScreenText("Mode Controls\n\n[WSAD] Fly Horizontal\n[QE] Fly Up and Down \n[Space Bar] Lock Raycast", textBox, 12.f, Vec2(1.f, 1.f), -1.f, Rgba8(0, 210, 220, 255));
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RenderRaycast()
{
	g_theRenderer->SetModelConstants();
	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::ALPHA);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(nullptr);
	g_theRenderer->DrawVertexArray(m_rayVerts);

	g_theRenderer->SetModelConstants();
	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::OPAQUE);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(nullptr);
	g_theRenderer->DrawVertexArray(m_rayVerts);

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RenderShapes()
{
	RenderAABB3();
	RenderSphere();
	RenderCylinder();
	RenderOBB3();
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RenderAABB3()
{

	for(size_t box = 0; box < m_testBoxes.size(); ++box)
	{
		std::vector<Vertex_PCU> verts;

		Rgba8 color = Rgba8::WHITE;

		if(m_testBoxes[box].m_isWireframe)
		{
			color = Rgba8(50, 80, 150, 255);
		}

		if(box == m_grabbableBoxIndex && !m_grabbedBox)
		{
			color = Rgba8(100, 150, 255, 255);
		}

		if(m_grabbedBox == &m_testBoxes[box].m_box)
		{
			color = Rgba8(255, 0, 0, 255);
		}

		AddVertsForAABB3D(verts, m_testBoxes[box].m_box, color, AABB2::ZERO_TO_ONE);

		if(m_testBoxes[box].m_isOverlapping)
		{
			if(m_lerpTimer.GetElapsedFraction() <= 1.)
			{
				m_testBoxes[box].m_tint.ColorLerp(Rgba8::WHITE, Rgba8(30, 30, 30, 255), static_cast<float>(m_lerpTimer.GetElapsedFraction()));
			}
			else if(m_lerpTimer.GetElapsedFraction() <= 2.)
			{
				m_testBoxes[box].m_tint.ColorLerp(Rgba8(30, 30, 30, 255), Rgba8::WHITE, static_cast<float>(m_lerpTimer.GetElapsedFraction() - 1.));
			}

			if(m_lerpTimer.GetElapsedFraction() > 2.)
			{
				m_lerpTimer.Stop();
				m_lerpTimer.Start();
			}

			g_theRenderer->SetModelConstants(Mat44(), m_testBoxes[box].m_tint);

		}
		else
		{
			g_theRenderer->SetModelConstants(Mat44(), Rgba8::WHITE);
		}

		g_theRenderer->SetRasterizerMode(m_testBoxes[box].m_rasterMode);
		g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
		g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
		g_theRenderer->SetBlendMode(BlendMode::OPAQUE);
		g_theRenderer->BindShader(nullptr);
		g_theRenderer->BindTexture(m_testBoxes[box].m_texture);
		g_theRenderer->DrawVertexArray(verts);
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RenderOBB3()
{

	for(size_t orientedBox = 0; orientedBox < m_testOBB3.size(); ++orientedBox)
	{
		std::vector<Vertex_PCU> verts;

		Rgba8 color = Rgba8::WHITE;

		if(m_testOBB3[orientedBox].m_isWireframe)
		{
			color = Rgba8(50, 80, 150, 255);
		}

		if(orientedBox == m_grabbableOBBIndex && !m_grabbedOBB)
		{
			color = Rgba8(100, 150, 255, 255);
		}

		if(m_grabbedOBB == &m_testOBB3[orientedBox].m_orientedBox)
		{
			color = Rgba8(255, 0, 0, 255);
		}

		AddVertsForOBB3D(verts, m_testOBB3[orientedBox].m_orientedBox, color, AABB2::ZERO_TO_ONE);

		if(m_testOBB3[orientedBox].m_isOverlapping)
		{
			if(m_lerpTimer.GetElapsedFraction() <= 1.)
			{
				m_testOBB3[orientedBox].m_tint.ColorLerp(Rgba8::WHITE, Rgba8(30, 30, 30, 255), static_cast<float>(m_lerpTimer.GetElapsedFraction()));
			}
			else if(m_lerpTimer.GetElapsedFraction() <= 2.)
			{
				m_testOBB3[orientedBox].m_tint.ColorLerp(Rgba8(30, 30, 30, 255), Rgba8::WHITE, static_cast<float>(m_lerpTimer.GetElapsedFraction() - 1.));
			}

			if(m_lerpTimer.GetElapsedFraction() > 2.)
			{
				m_lerpTimer.Stop();
				m_lerpTimer.Start();
			}

			g_theRenderer->SetModelConstants(Mat44(), m_testOBB3[orientedBox].m_tint);

		}
		else
		{
			g_theRenderer->SetModelConstants(Mat44(), Rgba8::WHITE);
		}

		g_theRenderer->SetRasterizerMode(m_testOBB3[orientedBox].m_rasterMode);
		g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
		g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
		g_theRenderer->SetBlendMode(BlendMode::OPAQUE);
		g_theRenderer->BindShader(nullptr);
		g_theRenderer->BindTexture(m_testOBB3[orientedBox].m_texture);
		g_theRenderer->DrawVertexArray(verts);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RenderSphere()
{

	for(size_t sphere = 0; sphere < m_testSpheres.size(); ++sphere)
	{
		std::vector<Vertex_PCU> verts;


		Rgba8 color = Rgba8::WHITE;

		if(m_testSpheres[sphere].m_isWireframe)
		{
			color = Rgba8(50, 80, 150, 255);
		}

		if(sphere == m_grabbableSphereIndex)
		{
			color = Rgba8(100, 150, 255, 255);
		}

		if(m_grabbedSphere && sphere == m_grabbableSphereIndex)
		{
			color = Rgba8(255, 0, 0, 255);
		}

		AddVertsForSphere3D(verts, m_testSpheres[sphere].m_sphere, color , AABB2::ZERO_TO_ONE, m_testSpheres[sphere].m_numSlices, m_testSpheres[sphere].m_numStacks);

		if(m_testSpheres[sphere].m_isOverlapping)
		{
			if(m_lerpTimer.GetElapsedFraction() <= 1.)
			{
				m_testSpheres[sphere].m_tint.ColorLerp(Rgba8::WHITE, Rgba8(30, 30, 30, 255), static_cast<float>(m_lerpTimer.GetElapsedFraction()));
			}

			else if(m_lerpTimer.GetElapsedFraction() <= 2.)
			{
				m_testSpheres[sphere].m_tint.ColorLerp(Rgba8(30, 30, 30, 255), Rgba8::WHITE, static_cast<float>(m_lerpTimer.GetElapsedFraction() - 1.f));
			}

			if(m_lerpTimer.GetElapsedFraction() > 2.)
			{
				m_lerpTimer.Stop();
				m_lerpTimer.Start();
			}

			g_theRenderer->SetModelConstants(Mat44(), m_testSpheres[sphere].m_tint);

		}
		else
		{
			g_theRenderer->SetModelConstants(Mat44(), Rgba8::WHITE);
		}

		g_theRenderer->SetRasterizerMode(m_testSpheres[sphere].m_rasterMode);
		g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
		g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
		g_theRenderer->SetBlendMode(BlendMode::OPAQUE);
		g_theRenderer->BindShader(nullptr);
		g_theRenderer->BindTexture(m_testSpheres[sphere].m_texture);
		g_theRenderer->DrawVertexArray(verts);
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RenderCylinder()
{

	for(size_t cylinder = 0; cylinder < m_testCylinders.size(); ++cylinder)
	{
		std::vector<Vertex_PCU> verts;


		Rgba8 color = Rgba8::WHITE;

		if(m_testCylinders[cylinder].m_isWireframe)
		{
			color = Rgba8(50, 80, 150, 255);
		}

		if(cylinder == m_grabbableCylinderIndex)
		{
			color = Rgba8(100, 150, 255, 255);
		}

		if(m_grabbedCylinder && cylinder == m_grabbableCylinderIndex)
		{
			color = Rgba8(255, 0, 0, 255);
		}

		AddVertsForZCylinder3D(verts, m_testCylinders[cylinder].m_cylinder, color, AABB2::ZERO_TO_ONE, m_testCylinders[cylinder].m_numSlices);

		if(m_testCylinders[cylinder].m_isOverlapping)
		{
			if(m_lerpTimer.GetElapsedFraction() <= 1.)
			{
				m_testCylinders[cylinder].m_tint.ColorLerp(Rgba8::WHITE, Rgba8(30, 30, 30, 255), static_cast<float>(m_lerpTimer.GetElapsedFraction()));
			}

			else if(m_lerpTimer.GetElapsedFraction() <= 2.)
			{
				m_testCylinders[cylinder].m_tint.ColorLerp(Rgba8(30, 30, 30, 255), Rgba8::WHITE, static_cast<float>(m_lerpTimer.GetElapsedFraction() - 1.f));
			}

			if(m_lerpTimer.GetElapsedFraction() > 2.)
			{
				m_lerpTimer.Stop();
				m_lerpTimer.Start();
			}

			g_theRenderer->SetModelConstants(Mat44(), m_testCylinders[cylinder].m_tint);

		}
		else
		{
			g_theRenderer->SetModelConstants(Mat44(), Rgba8::WHITE);
		}

		g_theRenderer->SetRasterizerMode(m_testCylinders[cylinder].m_rasterMode);
		g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
		g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
		g_theRenderer->SetBlendMode(BlendMode::OPAQUE);
		g_theRenderer->BindShader(nullptr);
		g_theRenderer->BindTexture(m_testCylinders[cylinder].m_texture);
		g_theRenderer->DrawVertexArray(verts);
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RenderPlane(float size)
{
	std::vector<Vertex_PCU> verts;
	
	AddVertsForCylinder3D(verts, m_plane.m_distanceFromOrigin, 0.02f, Rgba8(127, 127, 127, 100), AABB2::ZERO_TO_ONE, 4);

	Mat44 lineLookAt = GetLookAtTransform(Vec3::ZERO, m_plane.m_normal * m_plane.m_distanceFromOrigin);

	Mat44 tailTranslationMatrix = Mat44::MakeTranslation3D(Vec3::ZERO);

	lineLookAt.SetTranslation3D(Vec3::ZERO);

	TransformVertexArray3D(verts, lineLookAt);

	Ray3 fromGridCenter;
	fromGridCenter.m_startPos = m_plane.m_normal * m_plane.m_distanceFromOrigin;
	fromGridCenter.m_fwdNormal = m_plane.m_normal;
	fromGridCenter.m_maxLength = 1.f;

	AddVertsForArrow3D(verts, fromGridCenter, Rgba8(0, 120, 255, 255), AABB2::ZERO_TO_ONE, 4);
	AddVertsForSphere3D(verts, fromGridCenter.m_startPos, 0.05f, Rgba8::GREY);
	int halfSize = static_cast<int>(size * 0.5f);

	float gridLineHalfLength = static_cast<float>(halfSize);
	float gridLineHalfWidth = 0.02f;
	float gridLineHalfTickness = 0.02f; 

	OBB3 gridLinesAlongX;
	gridLinesAlongX.m_halfDimensions = Vec3(gridLineHalfTickness, gridLineHalfLength, gridLineHalfWidth);
	gridLinesAlongX.m_iBasis = m_plane.m_normal;

	if(fabsf(m_plane.m_normal.z) < 0.9999f)
	{
		gridLinesAlongX.m_jBasis = CrossProduct3D(Vec3::UP, m_plane.m_normal);
		gridLinesAlongX.m_kBasis = CrossProduct3D(gridLinesAlongX.m_iBasis, gridLinesAlongX.m_jBasis);
	}
	else
	{
		gridLinesAlongX.m_kBasis = CrossProduct3D(m_plane.m_normal, Vec3::LEFT);
		gridLinesAlongX.m_jBasis = CrossProduct3D(gridLinesAlongX.m_kBasis, gridLinesAlongX.m_iBasis);
	}

	OBB3 gridLinesAlongY;
	gridLinesAlongY.m_halfDimensions = Vec3(gridLineHalfTickness, gridLineHalfWidth, gridLineHalfLength);
	gridLinesAlongY.m_iBasis = m_plane.m_normal;

	if(fabsf(m_plane.m_normal.z) < 0.9999f)
	{
		gridLinesAlongY.m_jBasis = CrossProduct3D(Vec3::UP, m_plane.m_normal);
		gridLinesAlongY.m_kBasis = CrossProduct3D(gridLinesAlongY.m_iBasis, gridLinesAlongY.m_jBasis);
	}
	else
	{
		gridLinesAlongY.m_kBasis = CrossProduct3D(m_plane.m_normal, Vec3::LEFT);
		gridLinesAlongY.m_jBasis = CrossProduct3D(gridLinesAlongY.m_kBasis, gridLinesAlongY.m_iBasis);
	}

	for(int line = -halfSize; line <= halfSize; ++line)
	{

		Rgba8 xGridLinesColor = Rgba8(100, 100, 100, 255);
		Rgba8 yGridLinesColor = Rgba8(100, 100, 100, 255);

		if(line == 0)
		{
			xGridLinesColor = Rgba8::RED;
			yGridLinesColor = Rgba8::GREEN;
		}
		else if(line % 5 == 0)
		{
			xGridLinesColor = Rgba8(100, 0, 0, 255);
			yGridLinesColor = Rgba8(0, 100, 0, 255);
		}

		gridLinesAlongX.m_center = m_plane.m_normal * m_plane.m_distanceFromOrigin + gridLinesAlongX.m_kBasis * static_cast<float>(line);

		AddVertsForOBB3D(verts, gridLinesAlongX, xGridLinesColor);

		gridLinesAlongY.m_center = m_plane.m_normal * m_plane.m_distanceFromOrigin + gridLinesAlongY.m_jBasis * static_cast<float>(line);

		AddVertsForOBB3D(verts, gridLinesAlongY, yGridLinesColor);
	}
	
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::OPAQUE);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(nullptr);
	g_theRenderer->DrawVertexArray(verts);

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RenderNearestPoints()
{
	g_theRenderer->SetModelConstants();
	g_theRenderer->SetSamplerMode(SamplerMode::POINT_CLAMP);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetBlendMode(BlendMode::OPAQUE);
	g_theRenderer->BindShader(nullptr);
	g_theRenderer->BindTexture(nullptr);
	g_theRenderer->DrawVertexArray(m_nearestPointVerts);
}
//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RandomizeAABB3()
{
	int numSolids = m_numGenerator.RollIntInRangeOf(2, 3);

	for(int index = 0; index < numSolids; ++index)
	{

		TestAABB3 testSolidBox;

		AABB3 solidAABB3;
		solidAABB3.m_mins = Vec3::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(-60.f, 60.f), m_numGenerator.RollFloatInRangeOf(0.f, 360.f), m_numGenerator.RollFloatInRangeOf(4.f, 10.f));
		solidAABB3.m_maxs.x = solidAABB3.m_mins.x + m_numGenerator.RollFloatInRangeOf(1.f, 3.f);
		solidAABB3.m_maxs.y = solidAABB3.m_mins.y + m_numGenerator.RollFloatInRangeOf(1.f, 3.f);
		solidAABB3.m_maxs.z = solidAABB3.m_mins.z + m_numGenerator.RollFloatInRangeOf(1.f, 3.f);

		testSolidBox.m_box = solidAABB3;
		testSolidBox.m_texture = m_texture;
		testSolidBox.m_rasterMode = RasterizerMode::SOLID_CULL_BACK;
		testSolidBox.m_isWireframe = false;

		m_testBoxes.push_back(testSolidBox);
	}

 	int numWireframes = m_numGenerator.RollIntInRangeOf(2, 3);

	for(int index = 0; index < numWireframes; ++index)
	{

		TestAABB3 testWirebox;

		AABB3 wireframeAABB3;
		wireframeAABB3.m_mins = Vec3::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(-60.f, 60.f), m_numGenerator.RollFloatInRangeOf(0.f, 360.f), m_numGenerator.RollFloatInRangeOf(4.f, 10.f));
		wireframeAABB3.m_maxs.x = wireframeAABB3.m_mins.x + m_numGenerator.RollFloatInRangeOf(1.f, 3.f);
		wireframeAABB3.m_maxs.y = wireframeAABB3.m_mins.y + m_numGenerator.RollFloatInRangeOf(1.f, 3.f);
		wireframeAABB3.m_maxs.z = wireframeAABB3.m_mins.z + m_numGenerator.RollFloatInRangeOf(1.f, 3.f);

		testWirebox.m_box = wireframeAABB3;
		testWirebox.m_texture = nullptr;
		testWirebox.m_rasterMode = RasterizerMode::WIREFRAME_CULL_NONE;
		testWirebox.m_isWireframe = true;

		m_testBoxes.push_back(testWirebox);
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RandomizeSpheres()
{

	int numSolids = m_numGenerator.RollIntInRangeOf(2, 3);

	for(int index = 0; index < numSolids; ++index)
	{

		TestSphere testSolidSphere;

		Sphere solidSphere;
		solidSphere.m_center = Vec3::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(-60.f, 60.f), m_numGenerator.RollFloatInRangeOf(0.f, 360.f), m_numGenerator.RollFloatInRangeOf(4.f, 10.f));
		solidSphere.m_radius = m_numGenerator.RollFloatInRangeOf(1.f, 2.f);

		testSolidSphere.m_sphere = solidSphere;
		testSolidSphere.m_texture = m_texture;
		testSolidSphere.m_rasterMode = RasterizerMode::SOLID_CULL_BACK;
		testSolidSphere.m_numSlices = m_numGenerator.RollIntInRangeOf(4, 16);
		testSolidSphere.m_numStacks = m_numGenerator.RollIntInRangeOf(4, 16);
		testSolidSphere.m_isWireframe = false;

		m_testSpheres.push_back(testSolidSphere);
	}

	int numWireframes = m_numGenerator.RollIntInRangeOf(2, 3);

	for(int index = 0; index < numWireframes; ++index)
	{
		TestSphere testWireSphere;

		Sphere wireSphere;
		wireSphere.m_center = Vec3::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(-60.f, 60.f), m_numGenerator.RollFloatInRangeOf(0.f, 360.f), m_numGenerator.RollFloatInRangeOf(4.f, 10.f));
		wireSphere.m_radius = m_numGenerator.RollFloatInRangeOf(1.f, 2.f);

		testWireSphere.m_sphere = wireSphere;
		testWireSphere.m_texture = nullptr;
		testWireSphere.m_rasterMode = RasterizerMode::WIREFRAME_CULL_NONE;
		testWireSphere.m_numSlices = m_numGenerator.RollIntInRangeOf(4, 16);
		testWireSphere.m_numStacks = m_numGenerator.RollIntInRangeOf(4, 16);
		testWireSphere.m_isWireframe = true;

		m_testSpheres.push_back(testWireSphere);
	}

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RandomizeCylinders()
{

	int numSolids = m_numGenerator.RollIntInRangeOf(2, 3);

	for(int index = 0; index < numSolids; ++index)
	{
		TestCylinder testSolidCylinder;

		Cylinder3D solidCylinder;
		solidCylinder.m_startPosition = Vec3::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(-60.f, 60.f), m_numGenerator.RollFloatInRangeOf(0.f, 360.f), m_numGenerator.RollFloatInRangeOf(4.f, 10.f));
		solidCylinder.m_radius = m_numGenerator.RollFloatInRangeOf(1.f, 2.f);
		solidCylinder.m_height = m_numGenerator.RollFloatInRangeOf(1.f, 3.f);

		testSolidCylinder.m_cylinder = solidCylinder;
		testSolidCylinder.m_texture = m_texture;
		testSolidCylinder.m_rasterMode = RasterizerMode::SOLID_CULL_BACK;
		testSolidCylinder.m_numSlices = m_numGenerator.RollIntInRangeOf(4, 16);
		testSolidCylinder.m_isWireframe = false;

		m_testCylinders.push_back(testSolidCylinder);
	}

	int numWireframes = m_numGenerator.RollIntInRangeOf(2, 3);

	for(int index = 0; index < numWireframes; ++index)
	{
		TestCylinder testWireCylinder;

		Cylinder3D wireCylinder;
		wireCylinder.m_startPosition = Vec3::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(-60.f, 60.f), m_numGenerator.RollFloatInRangeOf(0.f, 360.f), m_numGenerator.RollFloatInRangeOf(4.f, 10.f));
		wireCylinder.m_radius = m_numGenerator.RollFloatInRangeOf(1.f, 2.f);
		wireCylinder.m_height = m_numGenerator.RollFloatInRangeOf(1.f, 3.f);

		testWireCylinder.m_cylinder = wireCylinder;
		testWireCylinder.m_texture = nullptr;
		testWireCylinder.m_rasterMode = RasterizerMode::WIREFRAME_CULL_NONE;
		testWireCylinder.m_numSlices = m_numGenerator.RollIntInRangeOf(4, 16);
		testWireCylinder.m_isWireframe = true;

		m_testCylinders.push_back(testWireCylinder);
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RandomizeOBB3()
{

	int numSolids = m_numGenerator.RollIntInRangeOf(2, 3);

	for(int index = 0; index < numSolids; ++index)
	{

		FloatRange halfDimsRange = FloatRange(0.5f, 1.5f);

		TestOBB3 testSolidOBB;

		testSolidOBB.m_orientation.m_yawDegrees   = m_numGenerator.RollFloatInRangeOf(0.f, 170.f);
		testSolidOBB.m_orientation.m_pitchDegrees = m_numGenerator.RollFloatInRangeOf(0.f, 170.f);

		Vec3 iBasis = Vec3::MakeFromPolarDegrees(testSolidOBB.m_orientation.m_pitchDegrees, testSolidOBB.m_orientation.m_yawDegrees).GetNormalized();
		Vec3 jBasis;
		Vec3 kBasis;

		if(iBasis.z < 0.99999f)
		{
			jBasis = CrossProduct3D(Vec3::UP, iBasis).GetNormalized();
			kBasis = CrossProduct3D(iBasis, jBasis).GetNormalized();
		}
		else
		{
			kBasis = CrossProduct3D(iBasis, Vec3::LEFT).GetNormalized();
			jBasis = CrossProduct3D(kBasis, iBasis).GetNormalized();
		}

		float length = halfDimsRange.GetRandomFloat();
		float width  = halfDimsRange.GetRandomFloat();
		float height = halfDimsRange.GetRandomFloat();
		
		Vec3 halfDims = Vec3(length, width, height);

		OBB3 testOBB;
		testOBB.m_center = Vec3::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(-60.f, 60.f), m_numGenerator.RollFloatInRangeOf(0.f, 360.f), m_numGenerator.RollFloatInRangeOf(4.f, 10.f));
		testOBB.m_iBasis = iBasis;
		testOBB.m_jBasis = jBasis;
		testOBB.m_kBasis = kBasis;
		testOBB.m_halfDimensions = halfDims;

		testSolidOBB.m_orientedBox = testOBB;
		testSolidOBB.m_texture = m_texture;
		testSolidOBB.m_rasterMode = RasterizerMode::SOLID_CULL_BACK;
		testSolidOBB.m_isWireframe = false;

		m_testOBB3.push_back(testSolidOBB);
	}

	int numWireframes = m_numGenerator.RollIntInRangeOf(2, 3);

	for(int index = 0; index < numWireframes; ++index)
	{

		TestOBB3 testWireOBB;

		testWireOBB.m_orientation.m_yawDegrees = m_numGenerator.RollFloatInRangeOf(0.f, 170.f);
		testWireOBB.m_orientation.m_pitchDegrees = m_numGenerator.RollFloatInRangeOf(0.f, 170.f);

		Vec3 iBasis = Vec3::MakeFromPolarDegrees(testWireOBB.m_orientation.m_pitchDegrees, testWireOBB.m_orientation.m_yawDegrees).GetNormalized();
		Vec3 jBasis;
		Vec3 kBasis;

		if(iBasis.z < 0.99999f)
		{
			jBasis = CrossProduct3D(Vec3::UP, iBasis).GetNormalized();
			kBasis = CrossProduct3D(iBasis, jBasis).GetNormalized();
		}
		else
		{
			kBasis = CrossProduct3D(iBasis, Vec3::LEFT).GetNormalized();
			jBasis = CrossProduct3D(kBasis, iBasis).GetNormalized();
		}

		Vec3 halfDims = Vec3(0.5f, 0.5f, 1.f);

		OBB3 testOBB;
		testOBB.m_center = Vec3::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(-60.f, 60.f), m_numGenerator.RollFloatInRangeOf(0.f, 360.f), m_numGenerator.RollFloatInRangeOf(4.f, 10.f));
		testOBB.m_iBasis = iBasis;
		testOBB.m_jBasis = jBasis;
		testOBB.m_kBasis = kBasis;
		testOBB.m_halfDimensions = halfDims;

		testWireOBB.m_orientedBox = testOBB;
		testWireOBB.m_texture = nullptr;
		testWireOBB.m_rasterMode = RasterizerMode::WIREFRAME_CULL_NONE;
		testWireOBB.m_isWireframe = true;

		m_testOBB3.push_back(testWireOBB);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RandomizePlane()
{
	m_plane.m_distanceFromOrigin = m_numGenerator.RollFloatInRangeOf(2.f, 5.f);
	m_plane.m_normal = Vec3::MakeFromPolarDegrees(m_numGenerator.RollFloatInRangeOf(-60.f, 60.f), m_numGenerator.RollFloatInRangeOf(0.f, 360.f));
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::GetNearestPoints()
{
	m_nearestPointVerts.clear();
	m_closestPointDistance = FLT_MAX;

	GetNearestPointsOnBoxes();
	GetNearestPointsOnSpheres();
	GetNearestPointsOnCylinders();
	GetNearestPointsOnOBBs();

	Vec3 nearestPoint = GetNearestPointOnPlane3D(m_raycastResult.m_rayStartPos, m_plane);
	float distanceSquared = GetVectorDistanceSquared3D(m_raycastResult.m_rayStartPos, nearestPoint);

	if(distanceSquared < m_closestPointDistance)
	{
		m_closestPointDistance = distanceSquared;
		m_closestPoint = nearestPoint;
	}

	AddVertsForSphere3D(m_nearestPointVerts, nearestPoint, 0.1f, Rgba8::ORANGE, AABB2::ZERO_TO_ONE, 16, 8);

	AddVertsForSphere3D(m_nearestPointVerts, m_closestPoint, 0.1f, Rgba8::GREEN, AABB2::ZERO_TO_ONE, 16, 8);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::GetNearestPointsOnBoxes()
{
	for(size_t boxIndex = 0; boxIndex < m_testBoxes.size(); ++boxIndex)
	{
		Vec3 nearestPoint = GetNearestPointOnAABB3D(m_raycastResult.m_rayStartPos, m_testBoxes[boxIndex].m_box);
		float distanceSquared = GetVectorDistanceSquared3D(m_raycastResult.m_rayStartPos, nearestPoint);

		if(distanceSquared < m_closestPointDistance)
		{
			m_closestPointDistance = distanceSquared;
			m_closestPoint = nearestPoint;
		}		
		AddVertsForSphere3D(m_nearestPointVerts, nearestPoint, 0.1f, Rgba8::ORANGE, AABB2::ZERO_TO_ONE, 16, 8);
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::GetNearestPointsOnSpheres()
{

	for(size_t sphereIndex = 0; sphereIndex < m_testSpheres.size(); ++sphereIndex)
	{
		Vec3 nearestPoint = GetNearestPointOnSphere(m_raycastResult.m_rayStartPos, m_testSpheres[sphereIndex].m_sphere);
		float distanceSquared = GetVectorDistanceSquared3D(m_raycastResult.m_rayStartPos, nearestPoint);

		if(distanceSquared < m_closestPointDistance)
		{
			m_closestPointDistance = distanceSquared;
			m_closestPoint = nearestPoint;
		}

		AddVertsForSphere3D(m_nearestPointVerts, nearestPoint, 0.1f, Rgba8::ORANGE, AABB2::ZERO_TO_ONE, 16, 8);

	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::GetNearestPointsOnCylinders()
{

	for(size_t cylinderIndex = 0; cylinderIndex < m_testCylinders.size(); ++cylinderIndex)
	{
		Vec3 nearestPoint = GetNearestPointOnCylinder3D(m_raycastResult.m_rayStartPos, m_testCylinders[cylinderIndex].m_cylinder);
		float distanceSquared = GetVectorDistanceSquared3D(m_raycastResult.m_rayStartPos, nearestPoint);

		if(distanceSquared < m_closestPointDistance)
		{
			m_closestPointDistance = distanceSquared;
			m_closestPoint = nearestPoint;
		}

		AddVertsForSphere3D(m_nearestPointVerts, nearestPoint, 0.1f, Rgba8::ORANGE, AABB2::ZERO_TO_ONE, 16, 8);

	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::GetNearestPointsOnOBBs()
{

	for(size_t obbIndex = 0; obbIndex < m_testOBB3.size(); ++obbIndex)
	{
		Vec3 nearestPoint = GetNearestPointOnOBB3D(m_raycastResult.m_rayStartPos, m_testOBB3[obbIndex].m_orientedBox);
		float distanceSquared = GetVectorDistanceSquared3D(m_raycastResult.m_rayStartPos, nearestPoint);

		if(distanceSquared < m_closestPointDistance)
		{
			m_closestPointDistance = distanceSquared;
			m_closestPoint = nearestPoint;
		}

		AddVertsForSphere3D(m_nearestPointVerts, nearestPoint, 0.1f, Rgba8::ORANGE, AABB2::ZERO_TO_ONE, 16, 8);
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::CheckShapeOverlaps()
{
	CheckBoxOverlaps();
	CheckSphereOverlaps();
	CheckCylinderOverlaps();
	CheckOBBOverlaps();
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::CheckBoxOverlaps()
{

	for(size_t index = 0; index < m_testBoxes.size(); index++)
	{
		m_testBoxes[index].m_isOverlapping = false;

		for(size_t boxIndex = 0; boxIndex < m_testBoxes.size(); boxIndex++)
		{
			if(index == boxIndex)
			{
				continue;
			}

			if(DoAABB3Overlap(m_testBoxes[index].m_box, m_testBoxes[boxIndex].m_box))
			{
				m_testBoxes[index].m_isOverlapping = true;
			}
				
		}

		for(size_t sphereIndex = 0; sphereIndex < m_testSpheres.size(); sphereIndex++)
		{
			if(DoesSphereAndAABB3Overlap(m_testSpheres[sphereIndex].m_sphere, m_testBoxes[index].m_box))
			{
				m_testBoxes[index].m_isOverlapping = true;
			}

		}

		for(size_t cylinderIndex = 0; cylinderIndex < m_testCylinders.size(); cylinderIndex++)
		{
			if(DoesCylinderAndBoxOverlap(m_testCylinders[cylinderIndex].m_cylinder, m_testBoxes[index].m_box))
			{
				m_testBoxes[index].m_isOverlapping = true;
			}

		}

		std::vector<Vec3> cornerPoints;

		m_testBoxes[index].m_box.GetCornerPoints(cornerPoints);

		bool isPointInFrontOfPlane = IsPointInFrontOfPlane(cornerPoints[0], m_plane);

		for(size_t pointIndex = 1; pointIndex < cornerPoints.size(); ++pointIndex)
		{
			bool pointSideCheck = IsPointInFrontOfPlane(cornerPoints[pointIndex], m_plane);

			if(pointSideCheck != isPointInFrontOfPlane)
			{
				m_testBoxes[index].m_isOverlapping = true;
				break;
			}

		}
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::CheckSphereOverlaps()
{

	for(size_t index = 0; index < m_testSpheres.size(); index++)
	{
		m_testSpheres[index].m_isOverlapping = false;

		Vec3 nearestPointOnPlaneFromCenter = GetNearestPointOnPlane3D(m_testSpheres[index].m_sphere.m_center, m_plane);

		m_testSpheres[index].m_isOverlapping = IsPointInsideSphere(nearestPointOnPlaneFromCenter, m_testSpheres[index].m_sphere);

		for(size_t sphereIndex = 0; sphereIndex < m_testSpheres.size(); sphereIndex++)
		{
			if(index == sphereIndex)
			{
				continue;
			}

			if(DoSpheresOverlap(m_testSpheres[index].m_sphere, m_testSpheres[sphereIndex].m_sphere))
			{
				m_testSpheres[index].m_isOverlapping = true;
			}

		}

		for(size_t boxIndex = 0; boxIndex < m_testBoxes.size(); boxIndex++)
		{
			if(DoesSphereAndAABB3Overlap(m_testSpheres[index].m_sphere, m_testBoxes[boxIndex].m_box))
			{
				m_testSpheres[index].m_isOverlapping = true;
			}
		}

		for(size_t obbIndex = 0; obbIndex < m_testBoxes.size(); obbIndex++)
		{
			if(DoesSphereAndOBB3Overlap(m_testSpheres[index].m_sphere, m_testOBB3[obbIndex].m_orientedBox))
			{
				m_testSpheres[index].m_isOverlapping = true;
			}
		}

		for(size_t cylinderIndex = 0; cylinderIndex < m_testCylinders.size(); cylinderIndex++)
		{
			if(DoesCylinderAndSphereOverlap(m_testCylinders[cylinderIndex].m_cylinder, m_testSpheres[index].m_sphere))
			{
				m_testSpheres[index].m_isOverlapping = true;
			}

		}
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::CheckCylinderOverlaps()
{

	for(size_t index = 0; index < m_testCylinders.size(); index++)
	{
		m_testCylinders[index].m_isOverlapping = false;

		for(size_t cylinderIndex = 0; cylinderIndex < m_testCylinders.size(); cylinderIndex++)
		{
			if(index == cylinderIndex)
			{
				continue;
			}

			if(DoCylindersOverlap(m_testCylinders[index].m_cylinder, m_testCylinders[cylinderIndex].m_cylinder))
			{
				m_testCylinders[index].m_isOverlapping = true;
			}

		}

		for(size_t boxIndex = 0; boxIndex < m_testBoxes.size(); boxIndex++)
		{
			if(DoesCylinderAndBoxOverlap(m_testCylinders[index].m_cylinder, m_testBoxes[boxIndex].m_box))
			{
				m_testCylinders[index].m_isOverlapping = true;
			}

		}

		for(size_t sphereIndex = 0; sphereIndex < m_testSpheres.size(); sphereIndex++)
		{
			if(DoesCylinderAndSphereOverlap(m_testCylinders[index].m_cylinder, m_testSpheres[sphereIndex].m_sphere))
			{
				m_testCylinders[index].m_isOverlapping = true;
			}

		}

	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::CheckOBBOverlaps()
{

	for(size_t obbIndex = 0; obbIndex < m_testOBB3.size(); ++obbIndex)
	{
		m_testOBB3[obbIndex].m_isOverlapping = false;

		for(size_t sphere = 0; sphere < m_testSpheres.size(); ++sphere)
		{
			if(DoesSphereAndOBB3Overlap(m_testSpheres[sphere].m_sphere, m_testOBB3[obbIndex].m_orientedBox))
			{
				m_testOBB3[obbIndex].m_isOverlapping = true;
			}
		}

		std::vector<Vec3> cornerPoints;

		m_testOBB3[obbIndex].m_orientedBox.GetEightCornerPoints(cornerPoints);

		bool isPointInFrontOfPlane = IsPointInFrontOfPlane(cornerPoints[0], m_plane);

		for(size_t pointIndex = 1; pointIndex < cornerPoints.size(); ++pointIndex)
		{
			bool pointSideCheck = IsPointInFrontOfPlane(cornerPoints[pointIndex], m_plane);

			if(pointSideCheck != isPointInFrontOfPlane)
			{
				m_testOBB3[obbIndex].m_isOverlapping = true;
				break;
			}

		}
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::MoveShape()
{
	Mat44 camToWorld = m_worldCamera.GetCameraToWorldTransform();

	if(m_grabbedBox)
	{
		m_grabbedBox->SetCenter(camToWorld.TransformPosition3D(m_grabbedObjectCenter));
	}

	if(m_grabbedOBB)
	{
		m_grabbedOBB->m_center = camToWorld.TransformPosition3D(m_grabbedObjectCenter);
	}

	if(m_grabbedSphere)
	{
		m_grabbedSphere->SetCenter(camToWorld.TransformPosition3D(m_grabbedObjectCenter));
	}

	if(m_grabbedCylinder)
	{
		m_grabbedCylinder->SetCenter(camToWorld.TransformPosition3D(m_grabbedObjectCenter));
	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void GameTestShapes3D::RaycastResults()
{

	// after comparing the closest raycast set the other grabbableBox indices to -1

	if(!m_isRaycastLocked)
	{
		m_raycastResult.m_rayStartPos      = m_cameraPosition;
		m_raycastResult.m_rayForwardNormal = m_fwdNormal;
	}

	m_rayVerts.clear();

	RaycastResult3D closestRaycast;

	RaycastResult3D boxRaycast = RaycastVsBoxes();
	RaycastResult3D sphereRaycast = RaycastVsSpheres();
	RaycastResult3D cylinderRaycast = RaycastVsCylinders();
	RaycastResult3D obbRaycast = RaycastVsOrientedBoxes();
	RaycastResult3D planeRaycast = RaycastVsPlane3D(m_raycastResult.m_rayStartPos, m_raycastResult.m_rayForwardNormal, m_raycastResult.m_rayMaxLength, m_plane);

	if(boxRaycast.m_impactDistance < sphereRaycast.m_impactDistance && boxRaycast.m_impactDistance < cylinderRaycast.m_impactDistance
	   && boxRaycast.m_impactDistance < obbRaycast.m_impactDistance && boxRaycast.m_impactDistance < planeRaycast.m_impactDistance)
	{
		closestRaycast = boxRaycast;
		m_grabbableSphereIndex = -1;
		m_grabbableCylinderIndex = -1;
		m_grabbableOBBIndex = -1;
		m_canGrabPlane = false;

	}
	else if(sphereRaycast.m_impactDistance < cylinderRaycast.m_impactDistance && sphereRaycast.m_impactDistance < obbRaycast.m_impactDistance && sphereRaycast.m_impactDistance < planeRaycast.m_impactDistance)
	{
		closestRaycast = sphereRaycast;
		m_grabbableBoxIndex = -1;
		m_grabbableCylinderIndex = -1;
		m_grabbableOBBIndex = -1;
		m_canGrabPlane = false;
	}
	else if(cylinderRaycast.m_impactDistance < obbRaycast.m_impactDistance && cylinderRaycast.m_impactDistance < planeRaycast.m_impactDistance)
	{
		closestRaycast = cylinderRaycast;
		m_grabbableBoxIndex = -1;
		m_grabbableSphereIndex = -1;
		m_grabbableOBBIndex = -1;
		m_canGrabPlane = false;
	}
	else if(obbRaycast.m_impactDistance < planeRaycast.m_impactDistance)
	{
		closestRaycast = obbRaycast;
		m_grabbableBoxIndex = -1;
		m_grabbableSphereIndex = -1;
		m_grabbableCylinderIndex = -1;
		m_canGrabPlane = false;
	}
	else
	{
		closestRaycast = planeRaycast;
		m_grabbableBoxIndex = -1;
		m_grabbableSphereIndex = -1;
		m_grabbableCylinderIndex = -1;
		m_grabbableOBBIndex = -1;
		m_canGrabPlane = true;
	}

	m_raycastResult.m_didImpact		 = closestRaycast.m_didImpact;
	m_raycastResult.m_impactDistance = closestRaycast.m_impactDistance;
	m_raycastResult.m_impactNormal	 = closestRaycast.m_impactNormal;
	m_raycastResult.m_impactPos		 = closestRaycast.m_impactPos;

	if(m_isRaycastLocked)
	{
		Rgba8 rayColor = m_raycastResult.m_didImpact ? Rgba8::GREY : Rgba8::GREEN;

		if(m_raycastResult.m_didImpact)
		{
			Ray3 originalRay = Ray3(m_raycastResult.m_impactPos, m_raycastResult.m_rayForwardNormal, m_raycastResult.m_rayMaxLength - m_raycastResult.m_impactDistance);
			AddVertsForArrow3D(m_rayVerts, originalRay, rayColor, AABB2::ZERO_TO_ONE, 4);

			Ray3 hitRay = Ray3(m_raycastResult.m_rayStartPos, m_raycastResult.m_rayForwardNormal, m_raycastResult.m_impactDistance);
			AddVertsForArrow3D(m_rayVerts, hitRay, Rgba8::RED, AABB2::ZERO_TO_ONE, 4);
		}
		else
		{
			Ray3 originalRay = Ray3(m_raycastResult.m_rayStartPos, m_raycastResult.m_rayForwardNormal, m_raycastResult.m_rayMaxLength);
			AddVertsForArrow3D(m_rayVerts, originalRay, rayColor, AABB2::ZERO_TO_ONE, 4);
		}
	
	}
	
	AddVertsForSphere3D(m_rayVerts, m_raycastResult.m_impactPos, 0.1f, Rgba8::WHITE, AABB2::ZERO_TO_ONE, 16, 8);

	Ray3 impactNormal = Ray3(m_raycastResult.m_impactPos, m_raycastResult.m_impactNormal, 2.f);
	AddVertsForArrow3D(m_rayVerts, impactNormal, Rgba8::YELLOW, AABB2::ZERO_TO_ONE, 4);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
RaycastResult3D GameTestShapes3D::RaycastVsBoxes()
{

	RaycastResult3D closestRaycast;
	closestRaycast.m_impactDistance = FLT_MAX;
	m_grabbableBoxIndex = -1;

	for(size_t boxIndex = 0; boxIndex < m_testBoxes.size(); ++boxIndex)
	{
		RaycastResult3D rayVsBox = RaycastVsAABB3D(m_raycastResult.m_rayStartPos, m_raycastResult.m_rayForwardNormal, m_raycastResult.m_rayMaxLength, m_testBoxes[boxIndex].m_box);
		
		if(rayVsBox.m_didImpact && rayVsBox.m_impactDistance < closestRaycast.m_impactDistance)
		{
			closestRaycast = rayVsBox;
			m_grabbableBoxIndex = static_cast<int>(boxIndex);
		}
	}

	return closestRaycast;
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
RaycastResult3D GameTestShapes3D::RaycastVsSpheres()
{
	RaycastResult3D closestRaycast;
	closestRaycast.m_impactDistance = FLT_MAX;
	m_grabbableSphereIndex = -1;
	
	for(size_t sphereIndex = 0; sphereIndex < m_testSpheres.size(); ++sphereIndex)
	{
		RaycastResult3D rayVsSphere = RaycastVsSphere3D(m_raycastResult.m_rayStartPos, m_raycastResult.m_rayForwardNormal, m_raycastResult.m_rayMaxLength, m_testSpheres[sphereIndex].m_sphere);

		if(rayVsSphere.m_didImpact && rayVsSphere.m_impactDistance < closestRaycast.m_impactDistance)
		{
			closestRaycast = rayVsSphere;
			m_grabbableSphereIndex = static_cast<int>(sphereIndex);
		}
	}

	return closestRaycast;
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
RaycastResult3D GameTestShapes3D::RaycastVsCylinders()
{
	RaycastResult3D closestRaycast;
	closestRaycast.m_impactDistance = FLT_MAX;
	m_grabbableCylinderIndex = -1;

	for(size_t cylinderIndex = 0; cylinderIndex < m_testCylinders.size(); ++cylinderIndex)
	{
		RaycastResult3D rayVsCylinder = RaycastVsCylinder3D(m_raycastResult.m_rayStartPos, m_raycastResult.m_rayForwardNormal, m_raycastResult.m_rayMaxLength, m_testCylinders[cylinderIndex].m_cylinder);

		if(rayVsCylinder.m_didImpact && rayVsCylinder.m_impactDistance < closestRaycast.m_impactDistance)
		{
			closestRaycast = rayVsCylinder;
			m_grabbableCylinderIndex = static_cast<int>(cylinderIndex);
		}
	}

	return closestRaycast;
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
RaycastResult3D GameTestShapes3D::RaycastVsOrientedBoxes()
{
	RaycastResult3D closestRaycast;
	closestRaycast.m_impactDistance = FLT_MAX;
	m_grabbableOBBIndex = -1;

	for(size_t obbIndex = 0; obbIndex < m_testOBB3.size(); ++obbIndex)
	{
		RaycastResult3D rayVsBox = RaycastVsOBB3D(m_raycastResult.m_rayStartPos, m_raycastResult.m_rayForwardNormal, m_raycastResult.m_rayMaxLength, m_testOBB3[obbIndex].m_orientedBox);

		if(rayVsBox.m_didImpact && rayVsBox.m_impactDistance < closestRaycast.m_impactDistance)
		{
			closestRaycast = rayVsBox;
			m_grabbableOBBIndex = static_cast<int>(obbIndex);
		}
	}
	return closestRaycast;
}
