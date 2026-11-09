#pragma once

#include <GL/glew.h>

#include "input/InputHandler.h"
#include "camera/Camera.h"
#include "camera/FreeCameraController.h"

class ShaderLibrary;
class ShaderProgram;

class Scene
{
	public:
		Scene(ShaderLibrary& shaders, int framebufferWidth, int framebufferHeight);
		~Scene();

		Scene(const Scene&) = delete;
		Scene& operator=(const Scene&) = delete;

		void OnResize(int w, int h);
		void Update(float dt, const InputHandler& input);
		void Render();   

		const Camera& ActiveCamera() const { return *activeCamera; }

	private:
		Camera freeCamera;
		FreeCameraController freeCtrl;
		Camera* activeCamera = &freeCamera;  

		ShaderProgram& simple;   // TODO: replace with Mesh/Renderer
		GLuint triangleVao = 0, triangleVbo = 0;
};