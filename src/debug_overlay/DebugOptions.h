#pragma once

//What the debug overlay shows. Toggled in Application::ProcessInput.
struct DebugOptions
{
	bool normals = false; //F1: normals, tangents and bitangents of the models
	bool lights = false; //F2: light gizmos and shadow volumes
	int shadowMap = 0; //F3: 0 = hidden, then the sun, the spot lights and the point lights in turn


	bool stats = false; //F11: FPS and frame time in the window title

	bool NeedsWorldPass() const { return normals || lights; }
	bool NeedsOverlay() const { return shadowMap > 0; }
};