#pragma once

#include <Utils/ResourcePool.h>

namespace GLEngine::Renderer::RG {
struct Resource;
struct GraphNode;

struct NodeBadge;
struct ResourceBadge;
template <class Tag> using Handle = Utils::Handle<Tag>;

using NodeHandle	 = Handle<NodeBadge>;
using ResourceHandle = Handle<ResourceBadge>;

using NodeCache		= ::Utils::ResourcePool<NodeBadge, GraphNode>;
using ResourceCache = ::Utils::ResourcePool<ResourceBadge, Resource>;

enum class RGResourceType : std::uint8_t {
	Texture,
	Attachment,
	Buffer,
};
enum class LoadOp : std::uint_fast8_t {
	Clear,
	Load,
	DontCare,
};
} // namespace GLEngine::Renderer::RG