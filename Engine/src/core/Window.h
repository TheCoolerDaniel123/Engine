#pragma once

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <string>

class Window
{
	public:
		Window(unsigned int width, unsigned int height, std::string title = "window", bool fullscreen = false, bool currentContext = true);
		~Window() { glfwDestroyWindow(window); }

		void EnableCursorInputMode() { glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); }

		int Width() const { return width; }
		int Height() const { return height; }

		int FramebufferWidth() const { return framebufferWidth; }
		int FrameburrerHeight() const { return framebufferHeight; }

		void SwapBuffers() { glfwSwapBuffers(window); }
		bool Closing() const { return glfwWindowShouldClose(window); }

		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;

	private:
		GLFWwindow* window;

		int width;
		int height;

		int framebufferWidth;
		int framebufferHeight;
};