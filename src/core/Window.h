#pragma once

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <string>

class Window
{
	public:
		Window(unsigned int width, unsigned int height, std::string title = "window", bool fullscreen = false, bool currentContext = true);
		~Window() { glfwDestroyWindow(window); }

		int Width() const { return width; }
		int Height() const { return height; }

		int FramebufferWidth() const { return framebufferWidth; }
		int FramebufferHeight() const { return framebufferHeight; }

		void SwapBuffers() { glfwSwapBuffers(window); }
		void Close() { glfwSetWindowShouldClose(window, GLFW_TRUE); }
		bool Closing() const { return glfwWindowShouldClose(window); }
		GLFWwindow* Handle() const { return window; }

		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;

		void SetTitle(const std::string& title) { glfwSetWindowTitle(window, title.c_str()); }

	private:
		GLFWwindow* window;

		int width;
		int height;

		int framebufferWidth;
		int framebufferHeight;
};