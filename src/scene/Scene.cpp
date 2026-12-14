#include "scene/Scene.h"

#include <cmath>
#include <stdexcept>

#include <glm/gtc/matrix_transform.hpp>

#include "debug_overlay/DebugDraw.h"
#include "debug_overlay/DebugOptions.h"
#include "debug_overlay/DebugTools.h"
#include "debug_overlay/DepthViewer.h"
#include "debug_overlay/NormalsViewer.h"
#include "debug_overlay/PhysicsDebugDraw.h"
#include "graphics/model/Model.h"
#include "graphics/shader/ShaderLibrary.h"
#include "graphics/shader/ShaderNames.h"
#include "graphics/texture/TextureLibrary.h"
#include "objects/AnimatedObject.h"
#include "physics/CollisionGroups.h"

Scene::Scene(ShaderLibrary& shaders, TextureLibrary& textures, const ShadowLimits& shadowLimits,
	int width, int height, const SceneConfig& sceneConfig)
	:
	config(sceneConfig),
	modelShader(shaders.Get("model")),
	shadows(shaders.Get("shadow_dir"), shaders.Get("shadow_omni"), shadowLimits),
	skybox(shaders.Get("skybox"), textures.LoadCube(sceneConfig.skybox))
{
	OnResize(width, height);

	freeCamera.SetPosition(config.freeCameraPosition);

	followCtrl.sensitivity = config.mouseSensitivity;
	followCtrl.distance = config.followDistance;
	followCtrl.height = config.followHeight;
}

Scene::~Scene() = default;

SceneObject& Scene::Add(std::unique_ptr<SceneObject> object)
{
	if (!object)
		throw std::invalid_argument("Scene::Add: null object");

	objects.push_back(std::move(object));
	return *objects.back();
}

void Scene::Control(AnimatedObject* object, InputController::Config newControls)
{
	if (activeCamera == &followCamera) //release the previous object first
	{
		controlled->SetController(nullptr);
		activeCamera = &freeCamera;
	}

	controlled = object;
	newControls.look.degreesPerPixel = config.mouseSensitivity; //the scene owns the sensitivity
	controls = std::move(newControls);
}

void Scene::OnResize(int w, int h)
{
	if (w == 0 || h == 0) return;
	const float aspect = static_cast<float>(w) / h;
	freeCamera.SetAspect(aspect);
	followCamera.SetAspect(aspect);
}

void Scene::Update(float dt, const InputHandler& input)
{
	if (controlled && input.KeyPressed(config.toggleCameraKey))
		ToggleFollow(input);

	for (const auto& object : objects)
		object->Update(dt);
	physics.Step(dt);

	//The cameras go last: they read the pose the objects have just been moved to.
	if (activeCamera == &followCamera)
		followCtrl.Update(followCamera, controlled->Position(), controlled->HeadingDegrees(), input);
	else
		freeCtrl.Update(freeCamera, input, dt);
}

void Scene::ToggleFollow(const InputHandler& input)
{
	if (activeCamera == &followCamera)
	{
		controlled->SetController(nullptr);
		activeCamera = &freeCamera;
		return;
	}

	controlled->SetController(std::make_unique<InputController>(input, controls)); //may throw: nothing has changed yet
	followCamera.SetOrientation(controlled->HeadingDegrees(), config.followPitch); //look along the heading
	activeCamera = &followCamera;
}

std::optional<RayHit> Scene::PickFromCamera(float range) const
{
	constexpr int mask = btBroadphaseProxy::AllFilter & ~CollisionGroup::Character;

	const glm::vec3 from = activeCamera->Position();
	return physics.RayCast(from, from + activeCamera->Front() * range, mask);
}

void Scene::Render()
{
	shadows.Render(lights, [this](const ShaderProgram& depth)
		{
			for (const auto& object : objects)
				if (object->CastsShadow())
					object->DrawGeometry(depth);
		});

	modelShader.Use();
	modelShader.Set(ShaderNames::Matrices::View, activeCamera->View());
	modelShader.Set(ShaderNames::Matrices::Projection, activeCamera->Projection());

	modelShader.Set(ShaderNames::Lighting::Uniforms::ViewPos, activeCamera->Position());
	modelShader.Set(ShaderNames::Settings::UseLighting, true);
	lights.Upload(modelShader);

	shadows.Bind(modelShader);

	for (const auto& object : objects)
		object->Draw(modelShader);

	skybox.Draw(*activeCamera);
}

void Scene::RenderDebug(DebugTools& tools, const DebugOptions& options)
{
	if (options.normals)
		for (const auto& o : objects)
			if (o->GetVisual().model)
			{
				tools.normals.Draw(*activeCamera, *o, .2f, 1);
				tools.lines.Axes(o->PoseMatrix(), 1.f); //object's frame, not the model matrix: scale would shrink the axes

				const Aabb& b = o->GetVisual().model->Bounds();
				tools.lines.Box(o->ModelMatrix() * glm::translate(glm::mat4(1.f), b.Center()),
					b.Size() / 2.f, glm::vec3(1.f, 0.f, 1.f));
			}

	if (options.lights)
	{
		for (const PointLight& l : lights.point)
			tools.lines.Sphere(l.position, 0.15f, l.diffuse);

		for (const SpotLight& l : lights.spot)
			tools.lines.Cone(l.position, l.direction, 2.f, std::acos(l.outerCutOff), l.diffuse);

		if (lights.dir)
			tools.lines.Frustum(shadows.DirLightSpace(), glm::vec3(1.f, 1.f, 0.f)); //the sun's shadow volume
		for (const glm::mat4& m : shadows.SpotLightSpaces())
			tools.lines.Frustum(m, glm::vec3(0.f, 1.f, 1.f));
	}

	if (options.physics > 0)
	{
		tools.physics.Draw(
			physics,
			options.physics == 1 ? PhysicsDebugDraw::Detail::Shapes : PhysicsDebugDraw::Detail::Everything);
	}
}

void Scene::RenderOverlay(DepthViewer& viewer, const DebugOptions& options)
{
	const float aspect = activeCamera->Aspect();
	constexpr float margin = -0.98f, height = 0.6f; //NDC: 0.3 of the window height
	const glm::vec4 square(margin, margin, margin + height / aspect, margin + height);
	const glm::vec4 cross(margin, margin, margin + height * 4.f / 3.f / aspect, margin + height);

	int index = options.shadowMap - 1; //0 = the sun
	if (index == 0)
	{
		viewer.ShowPlanar(shadows.DirMap(), false, 0.f, 0.f, square);
		return;
	}
	--index;

	const auto& spots = shadows.SpotMaps();
	if (index < static_cast<int>(spots.size()))
	{
		viewer.ShowPlanar(spots[index], true, shadows.params.spot.nearPlane, shadows.params.spot.farPlane, square);
		return;
	}
	index -= static_cast<int>(spots.size());

	const auto& points = shadows.PointMaps();
	if (index < static_cast<int>(points.size()))
		viewer.ShowCube(points[index], cross);
}
