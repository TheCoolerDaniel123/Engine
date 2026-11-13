#include "InputHandler.h"
#include "core/Window.h"

InputHandler::InputHandler(Window& win) : window(win)
{
	glfwSetWindowUserPointer(window.Handle(), this);
	glfwSetKeyCallback(window.Handle(), KeyCallback);
	glfwSetMouseButtonCallback(window.Handle(), MouseButtonCallback);
	glfwSetCursorPosCallback(window.Handle(), CursorCallback);
	glfwSetScrollCallback(window.Handle(), ScrollCallback);
	glfwSetFramebufferSizeCallback(window.Handle(), FramebufferSizeCallback);
}

InputHandler::~InputHandler()
{
	glfwSetKeyCallback(window.Handle(), nullptr);
	glfwSetMouseButtonCallback(window.Handle(), nullptr);
	glfwSetCursorPosCallback(window.Handle(), nullptr);
	glfwSetScrollCallback(window.Handle(), nullptr);
	glfwSetWindowUserPointer(window.Handle(), nullptr);
	glfwSetFramebufferSizeCallback(window.Handle(), nullptr);
}

void InputHandler::SetCursorCaptured(bool value)
{
	captured = value;
	glfwSetInputMode(window.Handle(), GLFW_CURSOR,
		captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
	ResetMouse();
	mouseDelta = glm::vec2(0.f);
}

void InputHandler::EndFrame()
{
	keys.EndFrame();
	mouse.EndFrame();
	mouseDelta = glm::vec2(0.f);
	scroll = glm::vec2(0.f);
}

void InputHandler::KeyCallback(GLFWwindow* w, int key, int, int action, int)
{
	if (auto* self = Self(w)) self->keys.OnAction(key, action);
}

void InputHandler::MouseButtonCallback(GLFWwindow* w, int button, int action, int)
{
	if (auto* self = Self(w)) self->mouse.OnAction(button, action);
}

void InputHandler::CursorCallback(GLFWwindow* w, double x, double y)
{
	auto* self = Self(w);
	if (!self) return;

	const glm::vec2 pos{ static_cast<float>(x), static_cast<float>(y) };

	if (self->firstMouse)
	{
		self->mousePos = pos;
		self->firstMouse = false;
	}

	const glm::vec2 prev = self->mousePos;   
	self->mousePos = pos;                   

	if (self->captured)                     
	{
		self->mouseDelta.x += pos.x - prev.x;
		self->mouseDelta.y += prev.y - pos.y; //reversed due to coord system
	}
}

void InputHandler::ScrollCallback(GLFWwindow* w, double dx, double dy)
{
	if (auto* self = Self(w))
	{
		self->scroll.x += static_cast<float>(dx);
		self->scroll.y += static_cast<float>(dy);
	}
}

void InputHandler::FramebufferSizeCallback(GLFWwindow* w, int width, int height)
{
	auto* self = Self(w);
	if (self && self->onResize)
		self->onResize(width, height);
}