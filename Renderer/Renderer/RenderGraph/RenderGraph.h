#pragma once

#include <Renderer/RenderGraph/RenderGraphResource.h>

#include <Utils/ResourcePool.h>

namespace GLEngine::Renderer::RG {
class RenderGraph final {
public:
	ResourceHandle CreateResource(const std::string& name);
	ResourceHandle GetResource(const std::string& name);
	NodeHandle	   CreateNode(const std::string& name);

private:
	NodeCache				m_Nodes;
	std::vector<NodeHandle> m_DeclaredNodes;

	ResourceCache m_Resources;
};

} // namespace GLEngine::Renderer::RG