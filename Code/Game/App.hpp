#pragma once

#include "Engine/Math/Vec2.hpp"
#include "Engine/Renderer/Camera.hpp"
// #include "Game/GameCommon.hpp"
//------------------------------------------------------------------------------------------------------------------
class NamedStrings;
typedef NamedStrings EventArgs;

class Game;
//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
enum GameMode
{
	GAME_MODE_GET_NEAREST_POINT_2D,
	GAME_MODE_RAYCAST_VS_DISCS_2D,
	GAME_MODE_RAYCAST_VS_LINE_SEGMENTS_2D,
 	GAME_MODE_RAYCAST_VS_AABB2,
	GAME_MODE_TEST_SHAPES_3D,
	GAME_MODE_2D_CURVES,
	GAME_MODE_PACHINKO,

	GAME_MODE_COUNT
};
//------------------------------------------------------------------------------------------------------------------
class App
{

public:

	App();
	~App();

	void Startup();
	void Shutdown();
	void RunFrame();

	void RunMainFrame();
	void RequestQuit();
	static bool RequestQuitEvent(EventArgs& args);
	void ResetGame();

	void SetCursorVisibility();

	bool isQuitting() const;

private:

	Game* CreateNewGameForMode(GameMode newGameMode);

	void BeginFrame();
	void Update();
	void Render() const;
	void EndFrame();
	void LoadConfigFile(char const* configFilePath);

private:

	bool m_isQuitting = false;
	GameMode m_currentMode = GameMode::GAME_MODE_TEST_SHAPES_3D;
};