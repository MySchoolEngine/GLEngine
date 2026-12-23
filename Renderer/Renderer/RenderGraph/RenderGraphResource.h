#pragma once

#include <cstdint>

namespace GLEngine::Renderer::RG {
enum class RGResourceType : std::uint8_t {
	Texture,
	Buffer,
};
struct Resource {
	RGResourceType type;

	RGNodeHandle	 producer;
	RGResourceHandle outputHandle;

	std::uint_32t refCount = 0;

	std::string name;
};
} // namespace GLEngine::Renderer::RG