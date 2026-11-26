#pragma once

class AnimatedObject;

//Decides what an object does: asks it for clips, turns it. Input and AI are different controllers;
//the object does not care which one drives it.
class IController
{
	public:
		virtual ~IController() = default;

		//Called by AnimatedObject::SetController: validate bindings against the object's clips here
		virtual void OnAttach(const AnimatedObject&) {}

		//Once per frame, before the object updates. dt is the scaled delta.
		virtual void Update(AnimatedObject& object, float dt) = 0;
};
