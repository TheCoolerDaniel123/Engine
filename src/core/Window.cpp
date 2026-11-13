#include "Window.h"

#include <stdexcept>

Window::Window(unsigned int winWidth, unsigned int winHeight, std::string title, bool fullscreen, bool currentContext) : width(winWidth), height(winHeight)
{
	GLFWmonitor* mon = NULL;

	if (fullscreen)
	{
		mon = glfwGetPrimaryMonitor();
		const GLFWvidmode* vmode = glfwGetVideoMode(mon);
		width = vmode->width;
		height = vmode->height;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(width, height, title.c_str(), mon, NULL);
	if (!window) throw std::runtime_error("Failed to create window");

	glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);

	if (currentContext)
	{
		glfwMakeContextCurrent(window);
		glfwSwapInterval(1);
	}
}