#include <RendererTestStdafx.h>

#include <Renderer/RenderGraph/RenderGraphBuilder.h>

namespace GLEngine::Renderer::RG {
TEST(RenderGraph, Creation)
{
	RenderGraphBuilder builder;
	// clang-format off
	builder
	.Texture("depth", {.width = 1280, .height = 640, .format = E_TextureFormat::D16})
	.Texture("gbuffer_colour", {.width = 1280, .height = 720, .format = E_TextureFormat::RGBA16f})
	.Texture("lighting",       {.width = 1280, .height = 720, .format = E_TextureFormat::RGBA16f})
	.Node("depth_pre_pass", [](NodeBuilder& nodeBuilder) {
		nodeBuilder.RenderTarget("depth");
	})
	.Node("gbuffer_pass", [](NodeBuilder& nodeBuilder) {
		nodeBuilder.RenderTarget("depth")
			.RenderTarget("gbuffer_colour");
	})
	.Node("light_pass",[](NodeBuilder& nodeBuilder) {
		nodeBuilder.Sample("gbuffer_colour")
			.RenderTarget("lightning");
	});
	// clang-format on
	EXPECT_TRUE(builder.Build().has_value());
}

TEST(RenderGraph, UnknownResource)
{
	RenderGraphBuilder builder;
	builder.Node("light_pass", [](NodeBuilder& node) { node.Sample("typo"); });

	const auto graph = builder.Build();
	ASSERT_FALSE(graph.has_value());
	EXPECT_EQ(graph.error().type, RenderGraphBuilder::BuildError::Type::UnknownResource);
	EXPECT_EQ(graph.error().name, "typo");
}
} // namespace GLEngine::Renderer::RG
