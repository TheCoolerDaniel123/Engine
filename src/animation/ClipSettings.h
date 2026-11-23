#pragma once


//How one clip is used: the motion it implies, how long it runs and how it can be interrupted.
//Motion is in the object's own frame (forward -Z, right +X, up +Y). Plain data, shared by all users of a set.
struct ClipSettings
{
	enum class Direction { None, Forward, Backward, Left, Right };
	
	float moveSpeed = 0.f; //world units per second along `direction`
	Direction direction = Direction::None;
	float turnSpeed = 0.f; //degrees per second around the vertical axis; positive turns right

	float cycles = 1.f; //how many loops of the clip one run lasts
	float repeatChance = 0.f; //0..1: chance to run it again when it ends and nothing is queued
	unsigned maxRepeats = 1; //how many runs in a row may be repeated that way

	bool uninterruptible = false; //cannot be replaced before the run ends, requests are queued instead
	bool queueable = false; //may be queued behind an uninterruptible clip

	bool blocksMouse = false; //for controllers: ignore mouse look while this clip runs
	bool blocksKeys = false; //the same for the keyboard
};