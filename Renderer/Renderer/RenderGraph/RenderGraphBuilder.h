#pragma once

#include <Renderer/RenderGraph/Definitions.h>
#include <Renderer/RenderGraph/RenderGraph.h>
#include <Renderer/RenderGraph/RenderGraphResource.h>

#include <expected>

namespace GLEngine::Renderer::RG {

// here I am diverging from the book to give more meaning to the inputs
enum class ResourceAccess : std::uint8_t {
	// I put it here as I am not using this info inside the RenderGraph yet
	SampledTexture,
	Attachment,
	StorageRead,
	StorageWrite,
};

struct ResourceUsage {
	std::string			  name;
	ResourceAccess		  access;
	std::optional<LoadOp> loadOp;
};

struct NodeDeclaration {
public:
	std::string				   name;
	std::vector<ResourceUsage> usages;
};

struct NodeBuilder {
public:
	// reads
	NodeBuilder& Sample(std::string_view name)
	{
		m_Node.usages.push_back({.name = std::string(name), .access = ResourceAccess::SampledTexture, .loadOp = std::nullopt});
		return *this;
	}
	NodeBuilder& StorageRead(std::string_view name)
	{
		m_Node.usages.push_back({.name = std::string(name), .access = ResourceAccess::StorageRead, .loadOp = std::nullopt});
		return *this;
	}

	// writes
	NodeBuilder& RenderTarget(std::string_view name, LoadOp loadOp = LoadOp::Clear)
	{
		// The LoadOp::Load counts as read as well, so the graph needs to be connected as well
		m_Node.usages.push_back({.name = std::string(name), .access = ResourceAccess::Attachment, .loadOp = loadOp});
		return *this;
	}
	NodeBuilder& StorageWrite(std::string_view name)
	{
		m_Node.usages.push_back({.name = std::string(name), .access = ResourceAccess::StorageWrite, .loadOp = std::nullopt});
		return *this;
	}

private:
	NodeBuilder(NodeDeclaration& node)
		: m_Node(node)
	{
	}
	NodeDeclaration& m_Node;

	friend class RenderGraphBuilder;
};

class RenderGraphBuilder {
public:
	template <std::invocable<NodeBuilder&> Creation> RenderGraphBuilder& Node(std::string_view name, Creation&& creation)
	{
		NodeBuilder nodeBuilder(m_Nodes.emplace_back(std::string(name)));
		std::invoke(std::forward<Creation>(creation), nodeBuilder);
		return *this;
	}

	RenderGraphBuilder& Texture(std::string_view name, const TextureInfo& info);
	RenderGraphBuilder& Buffer(std::string_view name, const BufferInfo& info);
	RenderGraphBuilder& Output(std::string_view name);


	struct BuildError {
		enum class Type : std::uint8_t {
			UnknownResource,
			DuplicateName,
			Cycle
		};
		Type		type;
		std::string name; // offending node or resource
	};

	[[nodiscard]] std::expected<RenderGraph, BuildError> Build();

private:
	struct ResourceDeclaration {
		RGResourceType type;
		union {
			BufferInfo	bufferInfo;
			TextureInfo textureInfo;
		} info;
	};

	std::vector<NodeDeclaration>			   m_Nodes;
	std::map<std::string, ResourceDeclaration> m_Resources;
	std::vector<std::string>				   m_Outputs;
};
} // namespace GLEngine::Renderer::RG