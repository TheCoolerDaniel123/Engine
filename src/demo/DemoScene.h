#pragma once

#include "objects/CharacterPrefab.h"
#include "scene/Scene.h"

class ModelLibrary;
class SceneObject;

//The showcase: a floor and a wall, steps and a ramp, a box to push around and a character
//that the input controls through the follow camera.
class DemoScene : public Scene
{
	public:
		DemoScene(ShaderLibrary& shaders, TextureLibrary& textures, ModelLibrary& models,
			const ShadowLimits& shadowLimits, int framebufferWidth, int framebufferHeight);

		void Update(float dt, const InputHandler& input) override;

	private:
		CharacterPrefab mutant;
		AnimatedObject* hero = nullptr; //not owned
		SceneObject* box = nullptr; //not owned
};
