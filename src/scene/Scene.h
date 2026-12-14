#pragma once

#include <GL/glew.h>

#include <array>
#include <filesystem>
#include <memory>
#include <optional>
#include <vector>

#include <glm/glm.hpp>

#include "camera/Camera.h"
#include "camera/FollowCameraController.h"
#include "camera/FreeCameraController.h"
#include "controllers/InputController.h"
#include "graphics/Skybox.h"
#include "graphics/lighting/Light.h"
#include "graphics/lighting/ShadowLimits.h"
#include "graphics/lighting/ShadowRenderer.h"
#include "input/InputHandler.h"
#include "objects/SceneObject.h"
#include "physics/PhysicsWorld.h"
#include "physics/RayHit.h"

class ShaderLibrary;
class ShaderProgram;
class TextureLibrary;
class AnimatedObject;

struct DebugOptions;
struct DebugTools;
class DepthViewer;

struct SceneConfig
{
	glm::vec3 freeCameraPosition{ 0.f, 4.f, 2.f };
	int toggleCameraKey = GLFW_KEY_C; //the free camera <-> the camera that follows the controlled object
	float mouseSensitivity = 0.1f; //degrees per pixel; the follow camera and the controller of the object share it
	float followDistance = 12.f;
	float followHeight = 6.f;
	float followPitch = -15.f; //degrees, when the follow camera is attached
	std::array<std::filesystem::path, 6> skybox{
		"skybox/right.jpg", "skybox/left.jpg", "skybox/top.jpg",
		"skybox/bottom.jpg", "skybox/front.jpg", "skybox/back.jpg" };
};

//One place of the world: physics, cameras, lights, shadows, the sky and the objects.
//The content is put in by whoever creates the scene, usually a subclass (see DemoScene).
class Scene
{
	public:
		Scene(ShaderLibrary& shaders, TextureLibrary& textures, const ShadowLimits& shadowLimits,
			int framebufferWidth, int framebufferHeight, const SceneConfig& config = {});

		Scene(const Scene&) = delete;
		Scene& operator=(const Scene&) = delete;
		virtual ~Scene();

		//---content---
		SceneObject& Add(std::unique_ptr<SceneObject> object);
		PhysicsWorld& Physics() { return physics; }
		LightSet& Lights() { return lights; }
		ShadowRenderer::Params& ShadowParams() { return shadows.params; }

		//The follow camera and the input controller act on this object, and the toggle key switches to them and back.
		//The object must belong to the scene. The mouse sensitivity of `controls` is replaced by the scene's.
		//Null releases the control.
		void Control(AnimatedObject* object, InputController::Config controls);

		//---frame---
		void OnResize(int w, int h);
		virtual void Update(float dt, const InputHandler& input);
		void Render();

		//The nearest thing along the view direction of the active camera. The movement colliders of characters
		//are skipped: their hitboxes are what a ray is meant to find.
		std::optional<RayHit> PickFromCamera(float range) const;

		const Camera& ActiveCamera() const { return *activeCamera; }

		//---debug---
		void RenderDebug(DebugTools& tools, const DebugOptions& options);
		void RenderOverlay(DepthViewer& viewer, const DebugOptions& options);
		int ShadowMapCount() const { return 1 + static_cast<int>(shadows.SpotMaps().size() + shadows.PointMaps().size()); }

	private:
		void ToggleFollow(const InputHandler& input);

		SceneConfig config;

		PhysicsWorld physics; //first of the world's parts: destroyed after every body

		Camera freeCamera;
		FreeCameraController freeCtrl;
		Camera followCamera;
		FollowCameraController followCtrl;
		Camera* activeCamera = &freeCamera;

		ShaderProgram& modelShader;

		std::vector<std::unique_ptr<SceneObject>> objects; //after `physics`: destroyed before the world
		AnimatedObject* controlled = nullptr; //not owned
		InputController::Config controls;

		LightSet lights;
		ShadowRenderer shadows;

		Skybox skybox;
};
