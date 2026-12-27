#pragma once

#include <Renderer/Descriptors/BufferDescriptor.h>
#include <Renderer/Descriptors/PipelineDescriptor.h>
#include <Renderer/Descriptors/TextureDescriptor.h>
#include <Renderer/Resources/RenderResourceHandle.h>

#include <Utils/ResourcePool.h>

namespace GLEngine::Renderer {

// question is, whether the badge should be generic one, or specific, specific one would make Handle API specific, but would avoid making mistakes
template<class Badge, class ConcreteResource>
using ResourcePool = ::Utils::ResourcePool<Badge, ConcreteResource, 4096>;

class ResourceManager {
public:
	ResourceManager()								  = default;
	virtual ~ResourceManager() noexcept				  = default;
	ResourceManager(const ResourceManager& other)	  = delete;
	ResourceManager(ResourceManager&& other) noexcept = delete;
	ResourceManager& operator=(const ResourceManager& other) = delete;
	ResourceManager& operator=(ResourceManager&& other) noexcept = delete;

	[[nodiscard]] virtual Handle<Shader>   createShader(const std::filesystem::path& path) = 0;
	virtual void						   destoryShader(Handle<Shader> handle)			   = 0;
	[[nodiscard]] virtual Handle<Pipeline> createPipeline(const PipelineDescriptor& desc) { return {}; }
	virtual void						   destoryPipeline(Handle<Pipeline> handle) {}
	[[nodiscard]] virtual Handle<Texture>  createTexture(const TextureDescriptor& desc)	  = 0;
	virtual void						   destoryTexture(Handle<Texture> handle)		  = 0;
	virtual const TextureDescriptor*	   getDescriptor(Handle<Texture> handle) { return nullptr; }
	[[nodiscard]] virtual Handle<Buffer>   createBuffer(const BufferDescriptor& desc)	  = 0;
	virtual void						   destroyBuffer(const Handle<Buffer>& handle)	  = 0;
	[[nodiscard]] virtual Handle<Sampler>  createSampler(const SamplerDescriptor2D& desc) = 0;
	virtual void						   destroySampler(const Handle<Sampler>& handle)  = 0;
};
} // namespace GLEngine::Renderer