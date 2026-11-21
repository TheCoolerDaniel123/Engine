#pragma once

//What the debug overlay shows. Toggled in Application::ProcessInput.
struct DebugOptions
{
	bool normals = false; //F1: normals, tangents and bitangents of the models
	bool lights = false; //F2: light gizmos and shadow volumes
	int shadowMap = 0; //F3: 0 = hidden, then the sun, the spot lights and the point lights in turn
	int physics = 0; //F4: 0 = hidden, 1 = colliders, 2 = colliders + bounding boxes + contact points
	bool xray = false; //F5: draw the line batch through geometry

	bool stats = false; //F11: FPS and frame time in the window title

	bool NeedsWorldPass() const { return normals || lights || physics > 0; }
	bool NeedsOverlay() const { return shadowMap > 0; }
};