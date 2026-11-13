#pragma once

#include <string_view>
#include <source_location>

class Log
{
	public:
		Log() = delete;

		enum LogLevel
		{
			LOG_DEFAULT = 1 << 1,
			LOG_DEBUG =   1 << 2,
			LOG_INIT =    1 << 3,
			LOG_WARNING = 1 << 4,
			LOG_ERROR =   1 << 5,
		};

		static void Message(
			std::string_view message,
			LogLevel level = LOG_DEFAULT,
			std::source_location location = std::source_location::current());

		static void TryMessage(
			bool condition,
			std::string_view message,
			LogLevel level = LOG_DEFAULT,
			std::source_location location = std::source_location::current());

		static void SetFilter(unsigned mask) { filter = mask; }

		static constexpr unsigned AllLevels = LOG_DEFAULT | LOG_DEBUG | LOG_INIT | LOG_WARNING | LOG_ERROR;
		static constexpr unsigned Disabled = 0;

	private:
		static inline unsigned filter = AllLevels;
};