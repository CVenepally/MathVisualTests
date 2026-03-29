#pragma once

#include "Game/GameCommon.hpp"

#include "Engine/Renderer/Camera.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/AABB2.hpp"



class Game
{

public:

	Game();
	virtual ~Game();

	virtual void Update() = 0;
	virtual void Render() = 0;
	
	void			UpdateScreenCamera();
	virtual void	KeyboardControls();
	virtual void	RandomizePositionsAndSizes() = 0;
	virtual void	TimeManipulation(); 
	virtual void	XboxControls();
	

public:

	Camera						m_screenCamera;
	RandomNumberGenerator		m_numGenerator;
	AABB2						m_cameraBounds = AABB2(Vec2(0.f, 0.f), Vec2(1600, 800));

	Clock*						m_gameClock = nullptr;

	double m_timeScale = 1.f;

private:

	bool m_isPaused = false;
	bool m_isSlowMo = false;
	bool m_pauseAfterUpdate = false;
};
