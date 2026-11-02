#pragma once

#include <algorithm>
#include <chrono>

class Clock
{
	public:
		float NewFrame()
		{
			const auto now = Source::now();
			const float raw = std::chrono::duration<float>(now - last).count();
			last = now;

			realDelta = std::min(raw, MaxDelta);

			realTotal += realDelta;
			scaledTotal += ScaledDelta();

			return realDelta;
		}

		float RealDelta() const { return realDelta; }
		float ScaledDelta() const { return paused ? 0.f : realDelta * timeScale; }

		double RealTotal() const { return realTotal; }
		double ScaledTotal() const { return scaledTotal; }
		double WallTime() const { return std::chrono::duration<double>(Source::now() - start).count(); }

		void SetPaused(bool p) { paused = p; }
		bool IsPaused() const { return paused; }
		void SetTimeScale(float s) { timeScale = std::max(s, 0.f); }

	private:
		using Source = std::chrono::steady_clock;
		static constexpr float MaxDelta = 0.1f;

		Source::time_point start = Source::now();
		Source::time_point last = start;

		float realDelta = 0.f;
		float timeScale = 1.f;

		double realTotal = 0.0;
		double scaledTotal = 0.0;

		bool paused = false;
};

