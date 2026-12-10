#pragma once

//Collision filter bits of the engine, above the ones of Bullet itself (btBroadphaseProxy::CollisionFilterGroups).
namespace CollisionGroup
{
	inline constexpr int Character = 1 << 9; //movement colliders of characters: they push dynamic bodies, rays can skip them
	inline constexpr int Hitbox = 1 << 10; //bone hitboxes: they take part in queries only
	inline constexpr int Query = 1 << 11; //the group of every ray cast by PhysicsWorld; a hitbox lets only this one through
}