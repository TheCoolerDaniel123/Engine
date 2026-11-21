#pragma once

class DebugDraw;
class NormalsViewer;
class PhysicsDebugDraw;

//Non-owning bundle of the world-space debug tools, handed to Scene::RenderDebug.
struct DebugTools
{
	DebugDraw& lines;
	NormalsViewer& normals;
	PhysicsDebugDraw& physics;
};