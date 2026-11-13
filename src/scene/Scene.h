#pragma once

#include <GL/glew.h>
#include <memory>

#include "input/InputHandler.h"
#include "camera/Camera.h"
#include "camera/FreeCameraController.h"
#include "graphics/ModelLoader.h"
#include "graphics/Skybox.h"
#include "graphics/Light.h"

class ShaderLibrary;
class ShaderProgram;
class TextureLibrary;
class Texture;

class Scene
{
	public:
		Scene(ShaderLibrary& shaders, TextureLibrary& textures, int framebufferWidth, int framebufferHeight);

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

		ShaderProgram& modelShader;
		ImportedModel imported;
		Skybox skybox;
		LightSet lights;
};