#pragma once

#include <Renderer/Descriptors/BufferDescriptor.h>
#include <Renderer/Textures/TextureDefinitions.h>
#include <Renderer/RenderGraph/Definitions.h>

#include <cstdint>

namespace GLEngine::Renderer::RG {


struct TextureInfo {
	std::size_t		width;
	std::size_t		height;
	E_TextureFormat format;
};

struct BufferInfo {
	std::size_t	 size;
	E_BufferType type;
};

struct ResourceInfo {
	bool external = false;
	union {
		BufferInfo bufferInfo;
		struct {
			// deliberately not TextureDescriptor (that could be 3d texture as well here I am still not supporting it)

			std::size_t width;
			std::size_t height;


			E_TextureFormat format;
			// VkImageUsageFlagBits

			LoadOp loadOp;

		} textureInfo;
	} info;
};

struct Resource {
	NodeHandle	   producer;
	ResourceHandle outputHandle;
	ResourceInfo   resourceInfo;
	RGResourceType type;

	std::uint32_t refCount = 0;

	std::string name;
};

struct GraphNode {
	// I will reconsider on vectors in the future
	std::vector<ResourceHandle> inputs;
	std::vector<ResourceHandle> outputs;

	std::vector<NodeHandle> edges;

	std::string name;
};
} // namespace GLEngine::Renderer::RG