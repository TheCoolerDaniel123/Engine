#pragma once

#include "input/InputHandler.h"
#include "camera/Camera.h"
#include "camera/FreeCameraController.h"

class Scene
{
	public:
		Scene(int framebufferWidth, int framebufferHeight);

		void OnResize(int w, int h);
		void Update(float dt, const InputHandler& input);
		void Render();   

		const Camera& ActiveCamera() const { return *activeCamera; }

	private:
		Camera freeCamera;
		FreeCameraController freeCtrl;
		Camera* activeCamera = &freeCamera;   
};