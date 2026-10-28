#include "Application.h"

#include <stdexcept>

Application::Application(const Config& cfg)
	: window(cfg.width, cfg.height, cfg.title, cfg.fullscreen)//,
	//: scenes(...)
{
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK) throw std::runtime_error("glewInit failed");
	
	glViewport(0, 0, window.FramebufferWidth(), window.FrameburrerHeight());
}

void Application::Run()
{
	//timer.Start();
	

	while (!window.Closing())
	{
		//timer.NewFrame();
		const float dt = 0.1f;//timer.GetDeltaTime();
		//input.PollEvents()

		ProcessInput();
		Update(dt);
		Render();

		window.SwapBuffers();
	}
}

void Application::ProcessInput() {}
void Application::Update(float dt) { /*scene.Update(dt, input);*/ }
void Application::Render()
{ 
	glClearColor(0.25f, 0.5f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	/*scene.Render();*/
}
