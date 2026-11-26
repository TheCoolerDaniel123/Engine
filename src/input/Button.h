#pragma once

struct Button
{
	enum class Kind { Key, Mouse };

	Kind kind;
	int code; //GLFW

	static constexpr Button Key(int glfwKey) { return { Kind::Key, glfwKey }; }
	static constexpr Button Mouse(int glfwButton) { return { Kind::Mouse, glfwButton }; }

	bool operator==(const Button&) const = default;
};