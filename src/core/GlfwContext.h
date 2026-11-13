#pragma once

#include <GLFW/glfw3.h>

#include <stdexcept>

class GlfwContext
{
	public:
		GlfwContext() { if (!glfwInit()) { throw std::runtime_error("glfwInit failed"); } }
		~GlfwContext() { glfwTerminate(); }

		GlfwContext(const GlfwContext&) = delete;
		GlfwContext& operator=(const GlfwContext&) = delete;
};