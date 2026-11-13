#include "Application.h"
#include "graphics\ShadowLimits.h"
#include "core\Log.h"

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

Application::Application(const Config& cfg) :
	window(cfg.width, cfg.height, cfg.title, cfg.fullscreen),
	input(window),
	shaders(cfg.assetsPath / "shaders"),
	textures(cfg.assetsPath / "textures")
{
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK) throw std::runtime_error("glewInit failed");
	
	shaders.SetDefines(LightingDefines(QueryShadowLimits()));
	shaders.Load("model", { "test/model_lighting/vr.glsl", "test/model_lighting/fr.glsl" });
	shaders.Load("skybox", { "skybox/vr.glsl", "skybox/fr.glsl" });

	glEnable(GL_DEPTH_TEST);
	
	//TODO: window refresh callback for live resize (render during drag)
	input.SetResizeHandler(
		[this](int w, int h)
		{
			if (w == 0 || h == 0) return;
			glViewport(0, 0, w, h);
			scene->OnResize(w, h);
		});

	glViewport(0, 0, window.FramebufferWidth(), window.FramebufferHeight());
	scene = std::make_unique<Scene>(shaders, textures, window.FramebufferWidth(), window.FramebufferHeight());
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
		//const float realDt = clock.NewFrame();
		clock.NewFrame();
		const float scaledDt = clock.ScaledDelta();

		input.PollEvents();

		ProcessInput();
		Update(scaledDt);
		Render();

		input.EndFrame();
		window.SwapBuffers();
	}
}

void Application::ProcessInput()
{
	if (input.KeyPressed(GLFW_KEY_ESCAPE))
		glfwSetWindowShouldClose(window.Handle(), GLFW_TRUE);
	if (input.KeyPressed(GLFW_KEY_TAB))
		input.ToggleCursorCaptured();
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
}
