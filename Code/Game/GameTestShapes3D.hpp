#pragma once
#include "Game/Game.hpp"
#include "Engine/Core/Timer.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/RaycastUtils.hpp"

#include <vector>

class Texture;
struct RaycastResult3D;

class GameTestShapes3D : public Game
{
public:

	GameTestShapes3D(App* owner);
	~GameTestShapes3D();
	
	virtual void Update() override;
	virtual void Render() override;
	
	virtual void KeyboardControls() override;
	virtual void RandomizePositionsAndSizes() override;


private:

	void UpdateCameras();
	void UpdateWorldCamera();

	void InitializeOriginBasisVerts();
	void RenderScreenCursor();
	void AddGameModeText();
	
	void RenderRaycast();
	void RenderShapes();
	void RenderAABB3();
	void RenderOBB3();
	void RenderSphere();
	void RenderCylinder();
	void RenderPlane(float size);
	void RenderNearestPoints();

	void RandomizeAABB3();
	void RandomizeSpheres();
	void RandomizeCylinders();
	void RandomizeOBB3();
	void RandomizePlane();

	void GetNearestPoints();
	void GetNearestPointsOnBoxes();
	void GetNearestPointsOnSpheres();
	void GetNearestPointsOnCylinders();
	void GetNearestPointsOnOBBs();

	void CheckShapeOverlaps();
	void CheckBoxOverlaps();
	void CheckSphereOverlaps();
	void CheckCylinderOverlaps();
	void CheckOBBOverlaps();

	void MoveShape();

	void            RaycastResults();
	RaycastResult3D RaycastVsBoxes();
	RaycastResult3D RaycastVsSpheres();
	RaycastResult3D RaycastVsCylinders();
	RaycastResult3D RaycastVsOrientedBoxes();
private:
	
	App*   m_app = nullptr;
	Camera m_worldCamera;

	float m_moveSpeed			  = 5.f;
	float m_lookSpeed			  = 5.f;
	float m_closestPointDistance  = 0.f;

	int	  m_grabbableBoxIndex      = -1;
	int	  m_grabbableOBBIndex      = -1;
	int	  m_grabbableSphereIndex   = -1;
	int	  m_grabbableCylinderIndex = -1;
	bool  m_canGrabPlane		   = false;

	Vec3 m_cameraPosition;
	Vec3 m_fwdNormal;
	Vec3 m_closestPoint;
	Vec3 m_grabbedObjectCenter;

	bool m_isRaycastLocked = false;
	bool m_didGrabObject = false;

	RaycastResult3D  m_raycastResult;
	EulerAngles		 m_cameraOrientation;

	AABB2 textBox;

	std::vector<Vertex_PCU> m_rayVerts;
	std::vector<Vertex_PCU> m_nearestPointVerts;

	AABB3*      m_grabbedBox      = nullptr;
	OBB3*		m_grabbedOBB      = nullptr;
	Sphere*     m_grabbedSphere   = nullptr;
	Cylinder3D* m_grabbedCylinder = nullptr;
	Plane3*		m_grabbedPlane    = nullptr;

	Texture* m_texture       = nullptr;
	Timer    m_lerpTimer;

	Plane3 m_plane;
};