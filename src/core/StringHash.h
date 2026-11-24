#pragma once 

struct StringHash
{
	using is_transparent = void;
	std::size_t operator()(std::string_view s) const { return std::hash<std::string_view>{}(s); }
};