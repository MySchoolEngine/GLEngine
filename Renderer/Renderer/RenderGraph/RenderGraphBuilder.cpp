#include "RendererStdafx.h"
#include <Renderer/RenderGraph/RenderGraphBuilder.h>

namespace GLEngine::Renderer::RG {
//=================================================================================
RenderGraphBuilder& RenderGraphBuilder::Texture(std::string_view name, const TextureInfo& info) {
	if (m_Resources.contains(std::string(name)))
	{
		GLE_ERROR("redefinition of resources");
	}
	m_Resources[std::string(name)] = {.type = RGResourceType::Texture, .info = {.textureInfo = info}};
	return *this;
}

//=================================================================================
RenderGraphBuilder& RenderGraphBuilder::Buffer(std::string_view name, const BufferInfo& info) {
	if (m_Resources.contains(std::string(name)))
	{
		GLE_ERROR("redefinition of resources");
	}
	m_Resources[std::string(name)] = {.type = RGResourceType::Buffer, .info = {.bufferInfo = info}};
	return *this;
}

//=================================================================================
RenderGraphBuilder& RenderGraphBuilder::Output(std::string_view name) {
	m_Outputs.emplace_back(name);
	return *this;
}

//=================================================================================
std::expected<RenderGraph, RenderGraphBuilder::BuildError> RenderGraphBuilder::Build() {
	// check existence of all resources
	for (const auto& node : m_Nodes)
	{
		for ()
	}

	return {};
}
} // namespace GLEngine::Renderer::RG