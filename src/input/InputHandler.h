#pragma once

#include <array>
#include <cstddef>
#include <functional>

#include <glm/vec2.hpp> 
#include <GLFW/glfw3.h>

#include "Button.h"

class Window;

class InputHandler
{
	public:
		explicit InputHandler(Window& win);
		~InputHandler();

		InputHandler(const InputHandler&) = delete;
		InputHandler& operator=(const InputHandler&) = delete;

		using ResizeHandler = std::function<void(int width, int height)>;
		void SetResizeHandler(ResizeHandler handler) { onResize = std::move(handler); }

		void PollEvents() { glfwPollEvents(); }  

		void EndFrame();  

		void SetCursorCaptured(bool captured);
		bool CursorCaptured() const { return captured; }
		void ToggleCursorCaptured() { SetCursorCaptured(!captured); }

		bool ButtonDown(Button button) const { return button.kind == Button::Kind::Key ? KeyDown(button.code) : MouseDown(button.code); }
		bool ButtonPressed(Button button) const { return button.kind == Button::Kind::Key ? KeyPressed(button.code) : MousePressed(button.code); }
		bool ButtonReleased(Button button) const { return button.kind == Button::Kind::Key ? KeyReleased(button.code) : MouseReleased(button.code); }

		//keyboard
		bool KeyDown(int key) const { return keys.Valid(key) && keys.down[key]; }
		bool KeyPressed(int key) const { return keys.Valid(key) && keys.pressed[key]; }  
		bool KeyReleased(int key) const { return keys.Valid(key) && keys.released[key]; } 

		//mouse
		bool MouseDown(int button) const { return mouse.Valid(button) && mouse.down[button]; }
		bool MousePressed(int button) const { return mouse.Valid(button) && mouse.pressed[button]; }
		bool MouseReleased(int button) const { return mouse.Valid(button) && mouse.released[button]; }

		glm::vec2 MousePos() const { return mousePos; }
		glm::vec2 MouseDelta() const { return mouseDelta; } //per frame
		glm::vec2 Scroll() const { return scroll; } //per frame

	private:
		template <std::size_t N>
		struct ButtonSet
		{
			std::array<bool, N> down{}, pressed{}, released{};

			static bool Valid(int i) { return i >= 0 && static_cast<std::size_t>(i) < N; }

			void OnAction(int i, int action)
			{
				if (!Valid(i)) return;   // GLFW_KEY_UNKNOWN == -1
				if (action == GLFW_PRESS) { down[i] = true;  pressed[i] = true; }
				else if (action == GLFW_RELEASE) { down[i] = false; released[i] = true; }
				//GLFW_REPEAT: no changes if already pressed
			}

			void EndFrame() { pressed.fill(false); released.fill(false); }
		};

		static InputHandler* Self(GLFWwindow* w) { return static_cast<InputHandler*>(glfwGetWindowUserPointer(w)); }

		static void FramebufferSizeCallback(GLFWwindow* w, int width, int height);

		static void KeyCallback(GLFWwindow* w, int key, int scancode, int action, int mods);
		static void MouseButtonCallback(GLFWwindow* w, int button, int action, int mods);
		static void CursorCallback(GLFWwindow* w, double x, double y);
		static void ScrollCallback(GLFWwindow* w, double dx, double dy);

		void ResetMouse() { firstMouse = true; } //after changing mode

		Window& window;

		ButtonSet<GLFW_KEY_LAST + 1> keys;
		ButtonSet<GLFW_MOUSE_BUTTON_LAST + 1> mouse;

		glm::vec2 mousePos{ 0.f };
		glm::vec2 mouseDelta{ 0.f };
		glm::vec2 scroll{ 0.f };

		bool firstMouse = true;
		bool captured = false;

		//Lives here because GLFW allows only one window user pointer, and InputHandler owns it.
		//Consider moving to Window if more window events appear.
		ResizeHandler onResize;
};
