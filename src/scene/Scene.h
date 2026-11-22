#pragma once

#include <GL/glew.h>
#include <memory>

#include "input/InputHandler.h"
#include "camera/Camera.h"
#include "camera/FreeCameraController.h"
#include "graphics/Skybox.h"
#include "graphics/lighting/Light.h"
#include "graphics/lighting/ShadowLimits.h"
#include "graphics/lighting/ShadowRenderer.h"
#include "animation/Animator.h"

#include "physics/PhysicsWorld.h"
#include "objects/SceneObject.h"

class ShaderLibrary;
class ShaderProgram;
class TextureLibrary;
class ModelLibrary;

struct DebugOptions;
struct DebugTools;
class DepthViewer;

class Scene
{
	public:
		Scene(
			ShaderLibrary& shaders, TextureLibrary& textures, ModelLibrary& models,
			const ShadowLimits& shadowLimits, int framebufferWidth, int framebufferHeight);

		Scene(const Scene&) = delete;
		Scene& operator=(const Scene&) = delete;

		void OnResize(int w, int h);
		void Update(float dt, const InputHandler& input);
		void Render();

		const Camera& ActiveCamera() const { return *activeCamera; }

		//---debug---
		void RenderDebug(DebugTools& tools, const DebugOptions& options);
		void RenderOverlay(DepthViewer& viewer, const DebugOptions& options);
		int ShadowMapCount() const { return 1 + static_cast<int>(shadows.SpotMaps().size() + shadows.PointMaps().size()); }

	private:
		PhysicsWorld physics;

		Camera freeCamera;
		FreeCameraController freeCtrl;
		Camera* activeCamera = &freeCamera;

		ShaderProgram& modelShader;

		std::shared_ptr<const Model> imported;
		glm::mat4 modelMatrix;
		std::unique_ptr<Animator> animator;

		std::vector<std::unique_ptr<SceneObject>> objects; 
		SceneObject* testBox = nullptr;

		LightSet lights;
		ShadowRenderer shadows;

		Skybox skybox;
};