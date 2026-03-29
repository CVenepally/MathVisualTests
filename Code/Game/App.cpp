#include "Game/App.hpp"
#include "Game/Game.hpp"

#include "Game/GameNearestPoint.hpp"
#include "Game/GameRaycastVsDisc.hpp"
#include "Game/GameRaycastVsLineSegment.hpp"
#include "Game/GameRaycastVsAABB2.hpp"
#include "Game/GameTestShapes3D.hpp"
#include "Game/GameCurves2D.hpp"
#include "Game/GamePachinko.hpp"

#include "Engine/Core/Time.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/XMLUtils.hpp"
#include "Engine/Core/NamedStrings.hpp"

#include "Engine/Core/DevConsole.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/DebugRender.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Window/Window.hpp"


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
App* g_theApp = nullptr;
Renderer* g_theRenderer = nullptr;
BitmapFont* g_gameFont = nullptr;
extern Game* g_game;

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
App::App()
{

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
App::~App()
{

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::Startup()
{

	LoadConfigFile("Data/GameConfig.xml");


	InputConfig inputConfig;
	g_inputSystem = new InputSystem(inputConfig);

	WindowConfig windowConfig;
	windowConfig.m_aspectRatio = 2.f;
	windowConfig.m_theInputSystem = g_inputSystem;
	windowConfig.m_windowTitle = "Math Visual Tests";
	g_theWindow = new Window(windowConfig);

	RenderConfig renderConfig;
	renderConfig.m_window = g_theWindow;
	g_theRenderer = new Renderer(renderConfig);

	EventSystemConfig eventSystemConfig;
	g_eventSystem = new EventSystem(eventSystemConfig);

	DevConsoleConfig devConsoleConfig;
	devConsoleConfig.m_fontSize = 20.f;
	devConsoleConfig.m_fontAspect = 0.7f;
	devConsoleConfig.m_fontFileNamePath = "Data/Fonts/Font";
	g_devConsole = new DevConsole(devConsoleConfig);

	DegbugRenderConfig debugConfig;
	debugConfig.m_renderer = g_theRenderer;
	debugConfig.m_fontName = "Font";

	g_eventSystem->Startup();
	g_devConsole->Startup();
	g_inputSystem->Startup();
	g_theWindow->Startup();
	g_theRenderer->Startup();
	DebugRenderSystemStartup(debugConfig);
	g_gameFont = g_theRenderer->CreateOrGetBitmapFont("Data/Fonts/Font");

	g_game = CreateNewGameForMode(m_currentMode);

	g_devConsole->AddLine(DevConsole::INFO_MAJOR, "Type 'Help' to get a list of registered events");
	g_devConsole->AddLine(DevConsole::INFO_MAJOR, "---------------------------------------------------------------------------");

	SubscribeEventCallbackFunction("Quit", RequestQuitEvent);

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::Shutdown()
{

	UnsubscribeEventCallbackFunction("Quit", RequestQuitEvent);

	delete g_game;
	g_game = nullptr;

	g_theRenderer->Shutdown();
	g_theRenderer = nullptr;

	g_theWindow->Shutdown();
	g_theWindow = nullptr;

	g_inputSystem->Shutdown();
	g_inputSystem = nullptr;

	g_devConsole->Shutdown();
	g_devConsole = nullptr;

	g_eventSystem->Shutdown();
	g_eventSystem = nullptr;

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::BeginFrame()
{

	Clock::TickSystemClock();

	g_inputSystem->BeginFrame();
	g_theWindow->BeginFrame();
	g_theRenderer->BeginFrame();
	g_devConsole->BeginFrame();

	DebugRenderBeginFrame();
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::EndFrame()
{

	g_theRenderer->EndFrame();
	g_theWindow->EndFrame();
	g_inputSystem->EndFrame();
	DebugRenderEndFrame();

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
Game* App::CreateNewGameForMode(GameMode newGameMode)
{

	switch(newGameMode)
	{
	
		case GAME_MODE_GET_NEAREST_POINT_2D: return new GameNearestPoint(this);
	
		case GAME_MODE_RAYCAST_VS_DISCS_2D: return new GameRaycastVsDisc(this);
	
		case GAME_MODE_RAYCAST_VS_LINE_SEGMENTS_2D: return new GameRaycastVsLineSegment(this);

 		case GAME_MODE_RAYCAST_VS_AABB2: return new GameRaycastVsAABB2(this);

		case GAME_MODE_TEST_SHAPES_3D: return new GameTestShapes3D(this);

		case GAME_MODE_2D_CURVES: return new GameCurves2D(this);

		case GAME_MODE_PACHINKO: return new GamePachinko(this);

	default:
		return 0;
	}

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::RunMainFrame()
{
	while(!g_theApp->isQuitting())
	{
		g_theApp->RunFrame();
	}
}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::RunFrame()
{
	BeginFrame();
	Update();
	Render();
	EndFrame();
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::Update()
{

	SetCursorVisibility();

	if(g_inputSystem->WasKeyJustPressed(KEYCODE_TILDE))
	{
		g_devConsole->ToggleMode(OPEN_FULL);
	}

	if(g_inputSystem->WasKeyJustPressed(KEYCODE_ESC))
	{
		g_theApp->RequestQuit();
	}


	if(g_inputSystem->WasKeyJustPressed(KEYCODE_F8))
	{
		g_game->RandomizePositionsAndSizes();
	}

	if(g_inputSystem->WasKeyJustPressed(KEYCODE_F7))
	{
		m_currentMode = static_cast<GameMode>((m_currentMode + 1) % GAME_MODE_COUNT);
		g_game = nullptr;
		g_game = CreateNewGameForMode(m_currentMode);
	}

 	if(g_inputSystem->WasKeyJustPressed(KEYCODE_F6))
 	{
 		m_currentMode = static_cast<GameMode>((m_currentMode - 1));

		if(m_currentMode < 0)
		{
			m_currentMode = static_cast<GameMode>(GameMode::GAME_MODE_COUNT + m_currentMode);
		}

 		g_game = nullptr;
 		g_game = CreateNewGameForMode(m_currentMode);
 	}

	g_game->Update();

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::Render() const
{
	g_theRenderer->ClearScreen(Rgba8(0, 0, 0, 255));
	g_game->Render();
	g_devConsole->Render(AABB2(Vec2(0.f, 0.f), Vec2(1600.f, 800.f)), g_theRenderer);

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::ResetGame()
{
	delete g_game;
	g_game = new GameNearestPoint(this);
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::SetCursorVisibility()
{
  	if(!g_theWindow->IsWindowActive() || m_currentMode != GAME_MODE_TEST_SHAPES_3D || g_devConsole->IsOpen())
  	{
  		g_inputSystem->SetCursorMode(CursorMode::POINTER);
  	}
  	else
  	{
		g_inputSystem->SetCursorMode(CursorMode::FPS);
  	}
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
bool App::isQuitting() const
{

	return m_isQuitting;

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::RequestQuit()
{

	m_isQuitting = true;

}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
bool App::RequestQuitEvent(EventArgs& args)
{
	UNUSED(args);

	g_theApp->RequestQuit();

	return false;
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------------
void App::LoadConfigFile(char const* configFilePath)
{

	XmlDocument configFile;

	XmlResult result = configFile.LoadFile(configFilePath);

	if(result == tinyxml2::XML_SUCCESS)
	{
		XmlElement* configRootElement = configFile.RootElement();

		if(configRootElement)
		{
			g_gameConfigBlackboard.PopulateFromXMLElementAttributes(*configRootElement);
		}
		else
		{
			DebuggerPrintf("Config from \"%s\" could not be found. Config root missing or invalid\n", configFilePath);
		}
	}
	else
	{
		DebuggerPrintf("Config File from \"%s\" could not be loaded\n", configFilePath);

	}

}