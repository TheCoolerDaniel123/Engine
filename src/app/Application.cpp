#include "Application.h"
#include "graphics/lighting/ShadowLimits.h"
#include "core/Log.h"
#include "demo/DemoScene.h"

#include "debug_overlay/DebugOptions.h"
#include "debug_overlay/DebugDraw.h"
#include "debug_overlay/DepthViewer.h"
#include "debug_overlay/NormalsViewer.h"
#include "debug_overlay/PhysicsDebugDraw.h"
#include "debug_overlay/DebugTools.h"

#include <stdexcept>
#include <format>

namespace
{
	std::string_view GlString(GLenum name)
	{
		const auto* s = glGetString(name);
		return s ? reinterpret_cast<const char*>(s) : "unknown";
	}
}

Application::Application(const Config& cfg):
	window(cfg.width, cfg.height, cfg.title, cfg.fullscreen),
	input(window),
	shaders(cfg.assetsPath / "shaders"),
	textures(cfg.assetsPath / "textures"),
	models(cfg.assetsPath / "models", textures)
{
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK) throw std::runtime_error("glewInit failed");
	
	shadowLimits = QueryShadowLimits();
	ShaderDefines defines = LightingDefines(shadowLimits);
	defines.emplace_back("MAX_BONES", std::to_string(kMaxBones));
	shaders.SetDefines(defines);

	shaders.Load("model", { "model/model.vert", "model/model.frag" });
	shaders.Load("skybox", { "skybox/skybox.vert", "skybox/skybox.frag" });
	shaders.Load("shadow_dir", {
		"shadow_mapping/direct_mapping.vert",
		"shadow_mapping/direct_mapping.frag" });
	shaders.Load("shadow_omni", {
		"shadow_mapping/omnidir_mapping.vert",
		"shadow_mapping/omnidir_mapping.frag",
		"shadow_mapping/omnidir_mapping.geom" });

	//---debug---
	shaders.Load("debug_normals", {
		"debug_draw/display_normals/display_normals.vert",
		"debug_draw/display_normals/display_normals.frag",
		"debug_draw/display_normals/display_normals.geom" });
	shaders.Load("debug_lines", {
		"debug_draw/lines/lines.vert",
		"debug_draw/lines/lines.frag" });
	shaders.Load("debug_depth_2d", {
		"debug_draw/shadow_maps/quad.vert",
		"debug_draw/shadow_maps/depth_2d.frag" });
	shaders.Load("debug_depth_cube", {
		"debug_draw/shadow_maps/quad.vert",
		"debug_draw/shadow_maps/depth_cube.frag" });

	debugDraw = std::make_unique<DebugDraw>(shaders.Get("debug_lines"));
	normalsViewer = std::make_unique<NormalsViewer>(shaders.Get("debug_normals"));
	depthViewer = std::make_unique<DepthViewer>(shaders.Get("debug_depth_2d"), shaders.Get("debug_depth_cube"));
	physicsDebug = std::make_unique<PhysicsDebugDraw>(*debugDraw);
	baseTitle = cfg.title;
	//-----------

	glEnable(GL_DEPTH_TEST);
	
	//TODO: window refresh callback for live resize (render during drag)
	input.SetResizeHandler(
		[this](int w, int h)
		{
			if (w == 0 || h == 0) return;
			glViewport(0, 0, w, h);
			scene->OnResize(w, h);
		});

	int  w = window.FramebufferWidth(), h = window.FramebufferHeight();
	glViewport(0, 0, w, h);
	scene = std::make_unique<DemoScene>(shaders, textures, models, shadowLimits, w, h);
	input.SetCursorCaptured(true);

	std::string_view gl = GlString(GL_VERSION);
	std::string_view ren = GlString(GL_RENDERER);
	std::string_view glsl = GlString(GL_SHADING_LANGUAGE_VERSION);
	Log::Message(std::format("GL: {}; Renderer: {}; GLSL: {}", gl, ren, glsl), Log::LOG_INIT);
}

void Application::Run()
{
	while (!window.Closing())
	{
		const float realDt = clock.NewFrame();
		const float scaledDt = clock.ScaledDelta();

		input.PollEvents();

		ProcessInput();
		Update(scaledDt);
		Render();

		//---debug---
		++statsFrames;
		if (statsTimer.Update(realDt))
		{
			if (debugOptions.stats)
				window.SetTitle(std::format("{} | {} FPS, {:.2f} ms", baseTitle, statsFrames, 1000.f / statsFrames));
			statsFrames = 0;
		}
		//-----------

		input.EndFrame();
		window.SwapBuffers();
	}
}

void Application::ProcessInput()
{
	if (input.KeyPressed(GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(window.Handle(), GLFW_TRUE);
	if (input.KeyPressed(GLFW_KEY_TAB)) input.ToggleCursorCaptured();
	if (input.KeyPressed(GLFW_KEY_SPACE)) clock.SetPaused(!clock.IsPaused());

	//---debug---
	if (input.KeyPressed(GLFW_KEY_F1)) debugOptions.normals = !debugOptions.normals;
	if (input.KeyPressed(GLFW_KEY_F2)) debugOptions.lights = !debugOptions.lights;
	if (input.KeyPressed(GLFW_KEY_F3)) debugOptions.shadowMap = (debugOptions.shadowMap + 1) % (scene->ShadowMapCount() + 1);
	if (input.KeyPressed(GLFW_KEY_F4)) debugOptions.physics = (debugOptions.physics + 1) % 3;
	if (input.KeyPressed(GLFW_KEY_F5)) debugOptions.xray = !debugOptions.xray;
	if (input.KeyPressed(GLFW_KEY_F11))
	{
		debugOptions.stats = !debugOptions.stats;
		if (!debugOptions.stats)
			window.SetTitle(baseTitle);
	}
}

void Application::Update(float dt)
{
	scene->Update(dt, input);
}

void Application::Render()
{ 
	glClearColor(0.25f, 0.5f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	scene->Render();

	//---debug---
	if (debugOptions.NeedsWorldPass())
	{
		DebugTools tools{ *debugDraw, *normalsViewer, *physicsDebug };
		scene->RenderDebug(tools, debugOptions);
		debugDraw->Flush(scene->ActiveCamera(), !debugOptions.xray);
	}
	if (debugOptions.NeedsOverlay())
		scene->RenderOverlay(*depthViewer, debugOptions);
}

Application::~Application() {}