#pragma once

class CountdownTimer
{
	public:
		explicit CountdownTimer(float duration = 0.f, bool repeating = false):
			duration(duration), repeating(repeating) {}

		bool Update(float dt)
		{
			if (finished) return false;
			elapsed += dt;
			if (elapsed < duration) return false;

			if (repeating) elapsed -= duration; //leftover to the next frame 
			else { elapsed = duration; finished = true; }
			return true;
		}

		void Reset() { elapsed = 0.f; finished = false; }
		void Reset(float newDuration) { duration = newDuration; Reset(); }

		float Elapsed() const { return elapsed; }
		float Remaining() const { return duration - elapsed; }
		float Progress() const { return duration > 0.f ? elapsed / duration : 1.f; } // 0..1
		bool Finished() const { return finished; }

	private:
		float duration;
		float elapsed = 0.f;
		bool repeating;
		bool finished = false;
};