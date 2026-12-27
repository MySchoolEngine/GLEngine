#pragma once

#include <Utils/ResourcePool.h>


// make this more generic?
namespace GLEngine::Renderer {

template<class Badge>
using Handle = ::Utils::Handle<Badge>;

struct Buffer;	 // < does not need to be implemented, just badge
struct Shader;	 // < does not need to be implemented, just badge
struct Pipeline; // < does not need to be implemented, just badge
struct Texture;	 // < does not need to be implemented, just badge
struct Sampler;	 // < does not need to be implemented, just badge

} // namespace GLEngine::Renderer