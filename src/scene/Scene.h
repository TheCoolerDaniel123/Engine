#pragma once

#include <GL/glew.h>
#include <memory>

#include "input/InputHandler.h"
#include "camera/Camera.h"
#include "camera/FreeCameraController.h"
#include "graphics/model/ModelLoader.h"
#include "graphics/Skybox.h"
#include "graphics/lighting/Light.h"
#include "graphics/lighting/ShadowLimits.h"
#include "graphics/lighting/ShadowRenderer.h"
#include "animation/Animator.h"

#include "physics/PhysicsWorld.h"
#include "physics/RigidBody.h"

class ShaderLibrary;
class ShaderProgram;
class TextureLibrary;
class Texture;

class DebugOptions;
class DebugDraw;
class DepthViewer;
class NormalsViewer;

class Scene
{
	public:
		Scene(ShaderLibrary& shaders, TextureLibrary& textures, const ShadowLimits& shadowLimits, int framebufferWidth, int framebufferHeight);

		Scene(const Scene&) = delete;
		Scene& operator=(const Scene&) = delete;

		void OnResize(int w, int h);
		void Update(float dt, const InputHandler& input);
		void Render();

		const Camera& ActiveCamera() const { return *activeCamera; }

		//---debug---
		void RenderDebug(DebugDraw& debug, const NormalsViewer& normals, const DebugOptions& options);
		void RenderOverlay(DepthViewer& viewer, const DebugOptions& options);
		int ShadowMapCount() const { return 1 + static_cast<int>(shadows.SpotMaps().size() + shadows.PointMaps().size()); }

	private:
		PhysicsWorld physics;

		Camera freeCamera;
		FreeCameraController freeCtrl;
		Camera* activeCamera = &freeCamera;

		ShaderProgram& modelShader;

		ImportedModel imported;
		glm::mat4 modelMatrix;
		std::unique_ptr<Animator> animator;

		Mesh floor;
		Material floorMaterial;
		glm::mat4 floorMatrix;

		Mesh wall;
		Material wallMaterial;
		glm::mat4 wallMatrix;

		RigidBody floorBody; //static plane at y = 0, collider only
		Mesh box;
		Material boxMaterial;
		RigidBody boxBody; //dynamic test cube

		LightSet lights;
		ShadowRenderer shadows;

		Skybox skybox;
};