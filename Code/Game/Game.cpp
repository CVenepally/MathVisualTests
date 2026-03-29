#include "Game.hpp"

#include "Game/GameCommon.hpp"
#include "Game/App.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/EngineCommon.hpp"

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
Game* g_game = nullptr;

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
Game::Game()
{
	m_gameClock = new Clock(Clock::GetSystemClock());
	m_screenCamera.m_viewportBounds.m_mins = Vec2::ZERO;
	m_screenCamera.m_viewportBounds.m_maxs = Vec2(static_cast<float>(g_theWindow->GetClientDimensions().x), static_cast<float>(g_theWindow->GetClientDimensions().y));
}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
Game::~Game()
{

	 
}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Game::UpdateScreenCamera()
{

	m_screenCamera.SetOrthographicView(m_cameraBounds.m_mins, m_cameraBounds.m_maxs);

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Game::KeyboardControls()
{

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Game::XboxControls()
{
	XboxController xboxController = g_inputSystem->GetController(0);

	if(xboxController.WasButtonJustPressed(XBOX_BUTTON_B))
	{
		g_theApp->RequestQuit();
	}
}


//----------------------------------------------------------------------------------------------------------------------------------
void Game::TimeManipulation()
{
	if(g_inputSystem->IsKeyDown('T'))
	{
		m_gameClock->SetTimeScale(0.1);
	}
	else
	{
		m_gameClock->SetTimeScale(m_timeScale);
	}

	if(g_inputSystem->WasKeyJustPressed('O'))
	{

		m_gameClock->StepSingleFrame();

	}

}
