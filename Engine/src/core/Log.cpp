#include "Log.h"

#include <iostream>
#include <cstddef>

namespace
{
	std::string_view toString(Log::LogLevel level)
	{
		switch (level)
		{
			case Log::LOG_DEFAULT: return "DEFAULT";
			case Log::LOG_DEBUG:   return "DEBUG";
			case Log::LOG_INIT:    return "INIT";
			case Log::LOG_WARNING: return "WARNING";
			case Log::LOG_ERROR:   return "ERROR";
			default:               return "UNKNOWN";
		}
	}

	std::string_view ShortFunctionName(std::string_view sig)
	{
		int depth = 0;
		std::size_t end = sig.size();
		for (std::size_t i = 0; i < sig.size(); ++i)
		{
			const char c = sig[i];
			if (c == '<') ++depth;
			else if (c == '>' && depth > 0) --depth;
			else if (c == '(' && depth == 0) { end = i; break; }
		}
		std::string_view name = sig.substr(0, end);

		depth = 0;
		std::size_t start = 0;
		for (std::size_t i = 0; i < name.size(); ++i)
		{
			const char c = name[i];
			if (c == '<') ++depth;
			else if (c == '>' && depth > 0) --depth;
			else if (c == ' ' && depth == 0) start = i + 1;
		}
		name = name.substr(start);

		return name.empty() ? sig : name;   
	}

	std::string_view ShortFileName(std::string_view path)
	{
		const std::size_t pos = path.find_last_of("/\\");
		return pos == std::string_view::npos ? path : path.substr(pos + 1);
	}
}

void Log::Message(std::string_view message, LogLevel level, std::source_location location)
{
	if (!(filter & level)) return;

	std::ostream& out = (level >= LOG_WARNING) ? std::cerr : std::cout;
	out << '[' << toString(level) << "] "
		<< ShortFileName(location.file_name()) << ":" << location.line()
		<< ' ' << ShortFunctionName(location.function_name()) << ": " << message << '\n';

	if (level >= LOG_WARNING) out.flush();
}

void Log::TryMessage(bool condition, std::string_view message, LogLevel level, std::source_location location)
{
	if (condition)
		Message(message, level, location);
}