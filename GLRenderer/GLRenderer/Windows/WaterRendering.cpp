#include <GLRendererStdafx.h>

#include <GLRenderer/Commands/GLClear.h>
#include <GLRenderer/Commands/GLViewport.h>
#include <GLRenderer/Commands/HACK/LambdaCommand.h>
#include <GLRenderer/FBO/Framebuffer.h>
#include <GLRenderer/GLRendererInterface2D.h>
#include <GLRenderer/OGLDevice.h>
#include <GLRenderer/OGLRenderer.h>
#include <GLRenderer/RenderInterface.h>
#include <GLRenderer/Shaders/ShaderManager.h>
#include <GLRenderer/Textures/TextureUnitManager.h>
#include <GLRenderer/Windows/WaterRendering.h>

#include <Renderer/Descriptors/TextureDescriptor.h>
#include <Renderer/Render/CPURasterizer.h>
#include <Renderer/Render/PhysicsRenderer.h>

#include <Editor/Editors/Image/Tools/BrickGenerator.h>

#include <GUI/ReflectionGUI.h>
#include <GUI/Tools/DragPoint.h>
#include <GUI/Tools/LambdaToolbarButton.h>
#include <GUI/Tools/RectTool.h>

#include <Physics/2D/Plane2D.h>
#include <Physics/Constants.h>

#include <Core/Application.h>
#include <Core/Math/Rect.h>

#include <Utils/StdVectorUtils.h>

#include <IconsFontAwesome6.h>

#include <algorithm>

static constexpr int s_MaxParticles = 1000;


namespace GLEngine::GLRenderer {


static constexpr bool s_UseGrid = true;

static constexpr bool		s_SimulateOnGPU = false;
static constexpr glm::uvec2 s_Dimensions{800, 600};
static constexpr bool		s_indexed = false;
static const std::array		s_Planes  = {
	Physics::Primitives::Plane2D{.Normal = glm::normalize(glm::vec2{0.5f, 0.5f}), .Position = {200, 200}},
	Physics::Primitives::Plane2D{.Normal = glm::normalize(glm::vec2{-0.5f, 0.5f}), .Position = {s_Dimensions.x - 200, 200}},
	// Physics::Primitives::Plane2D{.Normal = glm::normalize(glm::vec2{0, 1.f}), .Position = {0, 200}}
};
//=================================================================================
class C_WaterTool final : public GUI::I_ImageViewerTool {
public:
	C_WaterTool(C_WaterRendering& rendering)
		: m_WaterRendering(rendering)
	{
	}
	const char* GetName() const override { return "WaterTool"; }
	const char* GetIcon() const override { return ICON_FA_DROPLET; }

	void OnUpdate(const GUI::S_ToolInput& input, GUI::C_ImageViewer& viewer) override
	{
		// UVInImage is normalized 0..1; particle positions live in the sim's pixel space (s_Dimensions).
		if (input.bLeftDown)
			m_WaterRendering.AddParticle(Physics::Phys2D::position{input.UVInImage.x * s_Dimensions.x, (1.f - input.UVInImage.y) * s_Dimensions.y});
	}

private:
	C_WaterRendering& m_WaterRendering;
};
//=================================================================================
class C_WaterForceTool final : public GUI::I_ImageViewerTool {
public:
	C_WaterForceTool(C_WaterRendering& rendering)
		: m_WaterRendering(rendering)
		, m_Force(1.f)
	{
	}
	const char* GetName() const override { return "WaterForceTool"; }
	const char* GetIcon() const override { return ICON_FA_JEDI; }

	void OnUpdate(const GUI::S_ToolInput& input, GUI::C_ImageViewer& viewer) override
	{
		// UVInImage is normalized 0..1; particle positions live in the sim's pixel space (s_Dimensions).
		if (input.bLeftDown)
			m_WaterRendering.ApplyLocalForce(Physics::Phys2D::position{input.UVInImage.x * s_Dimensions.x, (1.f - input.UVInImage.y) * s_Dimensions.y}, m_Force);

		if (input.WheelDelta != 0.f)
			m_Radius = std::clamp(m_Radius + input.WheelDelta, 1.f, 200.f);
	}
	void OnDrawOverlay(ImDrawList* drawList, const ImRect& canvasScreenRect, const GUI::S_ToolInput& input) override
	{
		if (!input.bHovered)
			return;

		const ImVec2 screenCenter = GUI::Detail::ToScreen(input.UVInDrawArea, canvasScreenRect);
		drawList->AddCircle(screenCenter, m_Radius, IM_COL32(255, 255, 0, 255));
	}

	void DrawControls()
	{
		rttr::instance obj(*this);
		GUI::DrawAllPropertyGUI(obj);
	}

	RTTR_REGISTRATION_FRIEND
private:
	C_WaterRendering& m_WaterRendering;
	float			  m_Force;
	float			  m_Radius = 20.f;
};
} // namespace GLEngine::GLRenderer

// clang-format off
RTTR_REGISTRATION
{
	using namespace GLEngine::GLRenderer;
	using namespace Utils::Reflection;

	rttr::registration::class_<C_WaterRendering>("C_WaterRendering")
		.property("NumParticles", &C_WaterRendering::m_NumParticles)(
			rttr::policy::prop::as_reference_wrapper,
			RegisterMetaclass<MetaGUI::SliderInt>(),
			RegisterMetamember<UI::SliderInt::Name>("Num particles:"),
			RegisterMetamember<UI::SliderInt::Min>(1),
			RegisterMetamember<UI::SliderInt::Max>(s_MaxParticles))
		.property("SmoothingDistance", &C_WaterRendering::m_DensityRadius)(
			rttr::policy::prop::as_reference_wrapper,
			RegisterMetaclass<MetaGUI::Slider>(),
			RegisterMetamember<UI::Slider::Name>("Smoothing distance[m]:"),
			RegisterMetamember<UI::Slider::Min>(.1f),
			RegisterMetamember<UI::Slider::Max>(10.f))
		.property("PressureMultiplier", &C_WaterRendering::m_PressureMultiplier)(
			rttr::policy::prop::as_reference_wrapper,
			RegisterMetaclass<MetaGUI::Slider>(),
			RegisterMetamember<UI::Slider::Name>("Pressure multiplier:"),
			RegisterMetamember<UI::Slider::Min>(1.f),
			RegisterMetamember<UI::Slider::Max>(500.f))
		.property("DensityDivisor", &C_WaterRendering::m_DensityDivisor)(
			rttr::policy::prop::as_reference_wrapper,
			RegisterMetaclass<MetaGUI::Slider>(),
			RegisterMetamember<UI::Slider::Name>("Density divisor:"),
			RegisterMetamember<UI::Slider::Min>(1.f),
			RegisterMetamember<UI::Slider::Max>(100.f))
		.property("ParticleMass", &C_WaterRendering::m_ParticleMass)(
			rttr::policy::prop::as_reference_wrapper,
			RegisterMetaclass<MetaGUI::Slider>(),
			RegisterMetamember<UI::Slider::Name>("Particle mass:"),
			RegisterMetamember<UI::Slider::Min>(1.f),
			RegisterMetamember<UI::Slider::Max>(100.f))
		.property("ParticleRadius", &C_WaterRendering::m_ParticleRadius)(
			rttr::policy::prop::as_reference_wrapper,
			RegisterMetaclass<MetaGUI::Slider>(),
			RegisterMetamember<UI::Slider::Name>("Particle radius:"),
			RegisterMetamember<UI::Slider::Min>(1.f),
			RegisterMetamember<UI::Slider::Max>(100.f))
		.property("DesiredPressure", &C_WaterRendering::m_DesiredPressure)(
			rttr::policy::prop::as_reference_wrapper,
			RegisterMetaclass<MetaGUI::Slider>(),
			RegisterMetamember<UI::Slider::Name>("Desired pressure:"),
			RegisterMetamember<UI::Slider::Min>(0.001f),
			RegisterMetamember<UI::Slider::Max>(0.01f))
		;

	
	rttr::registration::class_<C_WaterForceTool>("C_WaterForceTool")
		.property("PushForce", &C_WaterForceTool::m_Force)(
			rttr::policy::prop::as_reference_wrapper,
			RegisterMetaclass<MetaGUI::Slider>(),
			RegisterMetamember<UI::Slider::Name>("Push force:"),
			RegisterMetamember<UI::Slider::Min>(1.f),
			RegisterMetamember<UI::Slider::Max>(100.f))
	;
}
// clang-format on

namespace GLEngine::GLRenderer {
using Physics::Scalars::distanceLiterals::operator""_mm;

//=================================================================================
C_WaterRendering::C_WaterRendering(const GUID guid, GUI::C_GUIManager& guiMGR, C_GLDevice& device)
	: C_Window(guid, "Water rendering")
	, m_Image({})
	, m_DrawCmd()
	, m_OverlayStorage(s_Dimensions.x, s_Dimensions.y, 4)
	, m_WaterContainer(20, 20, s_Dimensions.x - 40, s_Dimensions.y - 40)
	, m_NumParticles(500)
	, m_DensityRadius(100.0_mm)
	, m_PressureMultiplier(500.f)
	, m_DensityDivisor(6.25f)
	, m_ParticleRadius(5.f)
	, m_DesiredPressure(0.01f)
	, m_ParticleMass(1.f)
	, m_bRunSimulation(false)
	, m_bGravitation(false)
	, m_bScheduledSetup(true)
	, m_bScheduledOverlayRedraw(false)
	, m_bScheduledIndirectCmdUpdate(false)
{
	auto&					   renderer = Core::C_Application::Get().GetActiveRenderer();
	Renderer::ResourceManager& rrm		= renderer.GetRM();

	// Texture
	{
		using namespace Renderer;
		const auto gpuSamplerHandle = rrm.createSampler(SamplerDescriptor2D{
			.m_FilterMin = E_TextureFilter::Linear,
			.m_FilterMag = E_TextureFilter::Linear,
			.m_WrapS	 = E_WrapFunction::Repeat,
			.m_WrapT	 = E_WrapFunction::Repeat,
			.m_WrapU	 = E_WrapFunction::Repeat,
		});

		const TextureDescriptor waterRenderingDef{.name			 = "WaterRendering",
												  .width		 = s_Dimensions.x,
												  .height		 = s_Dimensions.y,
												  .type			 = E_TextureType::TEXTURE_2D,
												  .format		 = E_TextureFormat::RGBA16f,
												  .m_bStreamable = false};
		m_DeviceImage = rrm.createTexture(waterRenderingDef);
		renderer.SetTextureSampler(m_DeviceImage, gpuSamplerHandle);

		const TextureDescriptor hdrDepthTextureDef{.name		  = "WaterRenderingDepth",
												   .width		  = s_Dimensions.x,
												   .height		  = s_Dimensions.y,
												   .type		  = E_TextureType::TEXTURE_2D,
												   .format		  = E_TextureFormat::D16,
												   .m_bStreamable = false};
		m_DeviceDepthImage = rrm.createTexture(hdrDepthTextureDef);
		renderer.SetTextureSampler(m_DeviceDepthImage, gpuSamplerHandle);
	}

	// overlay
	{
		using namespace Renderer;
		const TextureDescriptor waterOverlayDef{.name		   = "WaterRenderingOverlay",
												.width		   = s_Dimensions.x,
												.height		   = s_Dimensions.y,
												.type		   = E_TextureType::TEXTURE_2D,
												.format		   = E_TextureFormat::RGBA32f,
												.m_bStreamable = false};

		m_WorldOverlay = rrm.createTexture(waterOverlayDef);
		// renderer.SetTextureSampler(m_WorldOverlay, gpuSamplerHandle);

		RedrawOverlay(renderer);
	}

	// FBO
	{
		m_FBO = std::unique_ptr<C_Framebuffer>(device.AllocateFramebuffer("WaterRenderingFBO"));
		m_FBO->AttachTexture(GL_COLOR_ATTACHMENT0, m_DeviceImage);
		m_FBO->AttachTexture(GL_DEPTH_ATTACHMENT, m_DeviceDepthImage);
	}

	// pipeline
	{
		using namespace Renderer;
		m_Pipeline = rrm.createPipeline(PipelineDescriptor{.primitiveType = E_RenderPrimitives::TriangleList,
														   .blending	  = {BlendingDescriptor{.enable				= true,
																							.blendColorFunction = E_BlendFunction::Add,
																							.srcColorFactor		= E_BlendFactor::SourceAlpha,
																							.dstColorFactor		= E_BlendFactor::InvSourceAlpha,
																							.blendAlphaFunction = E_BlendFunction::Add, // todo
																							.srcAlphaFactor		= E_BlendFactor::One,
																							.dstAlphaFactor		= E_BlendFactor::Zero}},
														   .bindingCount  = 1,
														   .vertexInput	  = {{.binding = 0, .type = T_TypeShaderDataType_v<glm::vec3>}},
														   .shader		  = "2D"});
	}
	m_2DRenderInterfaceHandles = std::make_unique<C_GLRendererInterface2D>(s_Dimensions);


	m_Image = GUI::C_ImageViewer(m_DeviceImage);
	m_Image.SetSize(s_Dimensions);
	m_Image.AddOverlay(m_WorldOverlay, true);
	m_Image.ShowLayers(true);
	m_Image.ShowToolbar(true);
	m_Image.SetActiveTool(m_Image.AddTool(std::make_unique<C_WaterTool>(*this))); // the image dies with this window so reference will be cleared as well
	m_Image.AddToolbarButton(std::make_unique<GUI::C_LambdaToolbarButton>(
		"Simulate", [this] { return m_bRunSimulation ? ICON_FA_CIRCLE_PAUSE : ICON_FA_CIRCLE_PLAY; }, [this] { ToggleSimulation(); }, [this] { return m_bRunSimulation; }));
	m_Image.AddToolbarButton(std::make_unique<GUI::C_LambdaToolbarButton>(
		"Reset", [] { return ICON_FA_ROTATE_LEFT; },
		[this] {
			m_bRunSimulation = false;
			m_bScheduledSetup = true;
		},
		[this] { return false; }));
	m_Image.AddToolbarButton(std::make_unique<GUI::C_LambdaToolbarButton>(
		"Apply gravitation", [] { return ICON_FA_EARTH_EUROPE; }, [this] { m_bGravitation = !m_bGravitation; }, [this] { return m_bGravitation; }));
	m_Image.AddTool(std::make_unique<GUI::C_RectTool>([&](const GUI::S_ToolRect& rect) {
		// UVInImage is normalized 0..1, Y-down; m_WaterContainer lives in the same Y-up pixel space as particle.Position, so flip Y like C_WaterTool::OnUpdate does.
		const float left   = rect.Min.x * s_Dimensions.x;
		const float right  = rect.Max.x * s_Dimensions.x;
		const float top	   = (1.f - rect.Max.y) * s_Dimensions.y;
		const float bottom = (1.f - rect.Min.y) * s_Dimensions.y;

		m_WaterContainer		  = Core::S_Rect{static_cast<int>(left), static_cast<int>(top), static_cast<unsigned int>(right - left), static_cast<unsigned int>(bottom - top)};
		m_bScheduledOverlayRedraw = true;
	})); // the image dies with this window so reference will be cleared as well
	m_ForceTool = dynamic_cast<C_WaterForceTool*>(m_Image.AddTool(std::make_unique<C_WaterForceTool>(*this)));

	m_RenderInterface
		= std::make_unique<C_RenderInterface>(Shaders::C_ShaderManager::Instance(), Textures::C_TextureUnitManger::Instance(), dynamic_cast<C_OGLRenderer&>(renderer));
}

//=================================================================================
void C_WaterRendering::DrawComponents() const
{
	m_Image.Draw();
	if (m_Image.GetActiveTool() == m_ForceTool)
	{
		ImGui::SameLine();
		ImGui::BeginChild("ForceToolControls", ImVec2(100.0f, 0.0f), ImGuiChildFlags_AutoResizeY);
		m_ForceTool->DrawControls();
		ImGui::EndChild();
	}
	ImGui::Text("For the need of this simulation 10px == 1cm");
	rttr::instance obj(*this);
	auto		   changed = GUI::DrawAllPropertyGUI(obj);
	if (changed.empty() == false)
	{
		if (::Utils::contains(changed, rttr::type::get<C_WaterRendering>().get_property("NumParticles"))
			|| ::Utils::contains(changed, rttr::type::get<C_WaterRendering>().get_property("ParticleRadius")))
		{
			m_bScheduledSetup = true;
		}
		if (::Utils::contains(changed, rttr::type::get<C_WaterRendering>().get_property("RunSimulation")))
		{
			m_Timer.reset();
		}
	}
}

//=================================================================================
void C_WaterRendering::AddParticle(Physics::Phys2D::position position)
{
	if (m_NumParticles <= s_MaxParticles)
	{
		m_NumParticles++;
		m_Particles.emplace_back(Particle{position, Physics::Phys2D::velocity{0.f}, Physics::Scalars::density{0}, {}});
		m_bScheduledIndirectCmdUpdate = true;
	}
}

//=================================================================================
void C_WaterRendering::ApplyLocalForce(Physics::Phys2D::position position, float force)
{
}

//=================================================================================
void C_WaterRendering::Simulate()
{
	using Physics::Scalars::time_typeLiterals::operator""_s;
	const auto t = Physics::Scalars::time_type{static_cast<float>(m_Timer.getElapsedTimeFromLastQueryMilliseconds()) / 1000.f};

	if (t > 0.5_s)
	{
		return; // ignore long frames
	}

	GL_PROFILE_SCOPE_N("Water simulation");

	if constexpr (s_SimulateOnGPU)
	{
		Shaders::C_ShaderManager& shm	  = Shaders::C_ShaderManager::Instance();
		auto					  program = shm.GetProgram("waterSimulation");
		if (program)
		{
			shm.ActivateShader(program);
			auto& renderer = dynamic_cast<C_OGLRenderer&>(Core::C_Application::Get().GetActiveRenderer());
			renderer.AddCommand(std::make_unique<Commands::HACK::C_LambdaCommand>([&, program, t]() {
				auto& renderer = dynamic_cast<C_OGLRenderer&>(Core::C_Application::Get().GetActiveRenderer());
				auto& glRM	   = renderer.GetRMGR();
				program->SetUniform("deltaTime", t);
				program->SetUniform("numParticles", m_NumParticles);
				program->SetUniform("particleRadius", m_ParticleRadius);
				program->SetUniform("DensityRadius", m_DensityRadius.get() * 1000); // shader expects it in mm
				program->SetUniform("PressureMultiplier", m_PressureMultiplier);

				auto*	   buffer			= glRM.GetBuffer(m_ParticlesHandle);
				const auto uboBlockLocation = program->FindUniformBlockLocation("particlesUBO");
				buffer->BindBase(5);

				glDispatchCompute(m_NumParticles, 1, 1);
				glMemoryBarrier(GL_UNIFORM_BARRIER_BIT);
			}));
		}
	}
	else
	{
		if constexpr (s_UseGrid)
			m_Grid.Update(m_Particles, GetDensityRadius_mm());

		for (auto& particle : m_Particles)
		{
			particle.LocalDensity = GetLocalDensity(particle.Position);
		}

		Physics::Phys2D::force netPressureForce{0.f, 0.f};
		float				   totalPressureForceMagnitude = 0.f;
		for (auto& particle : m_Particles)
		{
			if (m_bGravitation)
				// g is in m/s^2; scale to mm
				particle.Velocity += Physics::Constants::Phys2D::g * t;
			if (particle.LocalDensity != Physics::Scalars::density{0.f})
			{
				const Physics::Phys2D::force pressureForce = CalculatePressureForce(particle);
				netPressureForce += pressureForce;
				totalPressureForceMagnitude += glm::length(pressureForce.get());
				particle.Velocity += Physics::Phys2D::velocity{pressureForce.get() * t.get()};
			}
		}

		// pair forces are symmetric (p_i/rho_i^2 + p_j/rho_j^2) and masses equal, so only float rounding should remain
		constexpr float momentumResidualTolerance = 1e-3f;
		GLE_ASSERT(glm::length(netPressureForce.get()) <= momentumResidualTolerance * totalPressureForceMagnitude,
				   "Pressure forces don't sum close to zero (net {} vs total magnitude {}) - check Simulate() pass ordering", glm::length(netPressureForce.get()),
				   totalPressureForceMagnitude);

		for (auto& particle : m_Particles)
		{
			particle.Move(t);
		}

		for (auto& particle : m_Particles)
		{
			particle.Velocity = Physics::Phys2D::velocity{particle.Velocity.get() * 0.97f};
		}

		for (auto& particle : m_Particles)
		{
			Collision(particle, t);
		}
	}

	// m_bRunSimulation = false;
}

//=================================================================================
void C_WaterRendering::Collision(Particle& particle, const Physics::Scalars::time_type t)
{
	constexpr static float dampingFactor = .9f;

	const auto previousPos = particle.Position - t * particle.Velocity;
	// need to move position by -Normal * particle size
	// detect exact contact point
	// calculate resulting vector

	static const std::array Planes = {
		Physics::Primitives::Plane2D{.Normal = glm::normalize(glm::vec2{0.f, 1.f}), .Position = {0, m_WaterContainer.Top()}},
		Physics::Primitives::Plane2D{.Normal = glm::normalize(glm::vec2{0.f, -1.f}), .Position = {0, m_WaterContainer.Bottom()}},
		Physics::Primitives::Plane2D{.Normal = glm::normalize(glm::vec2{1.f, 0.f}), .Position = {m_WaterContainer.Left(), 0}},
		Physics::Primitives::Plane2D{.Normal = glm::normalize(glm::vec2{-1.f, 0.f}), .Position = {m_WaterContainer.Right(), 0}},
	};

	bool collisionInLastIteration = true;
	while (collisionInLastIteration)
	{
		collisionInLastIteration = false;
		struct {
			float								Sc = std::numeric_limits<float>::max();
			float								Se;
			const Physics::Primitives::Plane2D* plane;
		} closest;
		for (const auto& plane : Planes)
		{
			// Real-time rendering 4th edition - 25.9 Collision Response
			const float Sc = plane.DistanceToLineSigned(previousPos.get());
			const float Se = plane.DistanceToLineSigned(particle.Position.get());
			if (Sc * Se <= 0 || Se <= m_ParticleRadius)
			{
				if (Sc < closest.Sc)
				{
					closest					 = {.Sc = Sc, .Se = Se, .plane = &plane};
					collisionInLastIteration = true;
				}
			}
		}

		if (collisionInLastIteration)
		{
			const float tFreeMove = (closest.Sc - m_ParticleRadius) / (closest.Sc - closest.Se);
			particle.Position	  = previousPos;
			particle.Move(t * tFreeMove);
			particle.Velocity = Physics::Phys2D::velocity{glm::reflect(particle.Velocity.get(), closest.plane->Normal) * dampingFactor};

			particle.Move(t * (1.f - tFreeMove));
		}
	}
}

//=================================================================================
Physics::Scalars::density C_WaterRendering::GetLocalDensity(const Physics::Phys2D::position& position) const
{
	// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
	// eq. 3
	using Physics::Scalars::distanceLiterals::operator""_m;

	Physics::Scalars::density density{0.f};


	if constexpr (s_UseGrid)
	{
		m_Grid.ForEachInRadius(position.get(), m_Particles, [&](const Particle& particle, float distance) {
			density += Physics::Scalars::density{m_ParticleMass.get() * SmoothingKernel(GetDensityRadius_mm(), Physics::Scalars::distance{distance})};
		});
	}
	else
	{
		for (int i = 0; i < m_NumParticles; ++i)
		{
			const auto distance = Physics::Phys2D::getDistance(m_Particles[i].Position, position); // kept in pixels/mm scale to match the kernel's normalization
			density += Physics::Scalars::density{m_ParticleMass.get() * SmoothingKernel(GetDensityRadius_mm(), distance)};
		}
	}


	return density;
}

//=================================================================================
void C_WaterRendering::Setup()
{
	m_bRunSimulation = false;
	m_Particles.clear();
	m_Particles.reserve(m_NumParticles);

	// randomly spread particles inside the rect
	std::mt19937					   rng(5);
	std::uniform_int_distribution<int> distWidth(static_cast<int>(m_ParticleRadius), m_WaterContainer.GetWidth() - static_cast<int>(m_ParticleRadius));
	std::uniform_int_distribution<int> distHeight(static_cast<int>(m_ParticleRadius), m_WaterContainer.GetHeight() - static_cast<int>(m_ParticleRadius));
	for (int i = 0; i < m_NumParticles; ++i)
	{
		m_Particles.emplace_back(Physics::Phys2D::position{m_WaterContainer.TopLeft()} + Physics::Phys2D::d_position{distWidth(rng), distHeight(rng)});
	}

	if constexpr (s_UseGrid)
		m_Grid.Update(m_Particles, GetDensityRadius_mm());

	for (int i = 0; i < m_NumParticles; ++i)
	{
		m_Particles[i].LocalDensity = GetLocalDensity(m_Particles[i].Position);
	}

	auto&					   renderer = Core::C_Application::Get().GetActiveRenderer();
	Renderer::ResourceManager& rrm		= renderer.GetRM();
	{
		UpdateIndirectHandle(renderer);
	}

	{
		if (m_ParticlesHandle)
		{
			rrm.destroyBuffer(m_ParticlesHandle);
		}

		const auto particlesBuffer = static_cast<unsigned int>(sizeof(Particle) * s_MaxParticles);
		m_ParticlesHandle		   = rrm.createBuffer(Renderer::BufferDescriptor{
			.size  = particlesBuffer,
			.type  = Renderer::E_BufferType::ShaderStorage,
			.usage = Renderer::E_ResourceUsage::Dynamic,
		});
		renderer.SetBufferData(m_ParticlesHandle, particlesBuffer, m_Particles.data());
	}
}

//=================================================================================
void C_WaterRendering::UpdateIndirectHandle(Renderer::I_Renderer& renderer)
{
	Renderer::ResourceManager& rrm = renderer.GetRM();
		if (m_IndirectHandle)
		{
			rrm.destroyBuffer(m_IndirectHandle);
		}

		m_DrawCmd = {
			.vertexCount   = 6,
			.instanceCount = static_cast<std::uint32_t>(m_NumParticles),
			.firstVertex   = 0,
			.firstInstance = 0,
		};

		constexpr auto indirectBufferSize = static_cast<unsigned int>(sizeof(Renderer::IndirectDraw));
	m_IndirectHandle				  = rrm.createBuffer(Renderer::BufferDescriptor{
		.size  = indirectBufferSize,
		.type  = Renderer::E_BufferType::DrawIndirect,
		.usage = Renderer::E_ResourceUsage::Immutable,
	});
	renderer.SetBufferData(m_IndirectHandle, indirectBufferSize, &m_DrawCmd);
}

//=================================================================================
void C_WaterRendering::RedrawOverlay(Renderer::I_Renderer& renderer)
{
	using namespace Renderer;
	C_TextureView view(&m_OverlayStorage);
	view.ClearColor({0.f, 0.f, 0.f, 0.f});
	view.EnableBlending(true);

	// for (const auto& plane : s_Planes)
	// {
	// 	C_PhysicsRenderer::Render(view, plane, Colours::white);
	// }
	C_PhysicsRenderer::Render(view, m_WaterContainer, Colours::white);
	// C_CPURasterizer rasterizer(view);
	// rasterizer.DrawLine(Colours::white, glm::ivec2{400, 0}, glm::ivec2{0, 400}, true);
	// rasterizer.DrawLine(Colours::white, glm::ivec2{400, 0}, glm::ivec2{s_Dimensions.x-1, 400}, true);
	// rasterizer.DrawLine(Colours::white, glm::ivec2{0, 400}, glm::ivec2{ s_Dimensions.x-1, 400}, true);
	renderer.SetTextureData(m_WorldOverlay, m_OverlayStorage);
}

//=================================================================================
Physics::Scalars::density C_WaterRendering::GetLocalDensity(const Particle& samplingParticle) const
{
	using namespace Physics;
	Scalars::density density{0.f};
	for (const auto& particle : m_Particles)
	{
		const auto distance = Phys2D::getDistance(particle.Position, samplingParticle.Position); // kept in pixels/mm scale to match the kernel's normalization
		density += Scalars::density{m_ParticleMass.get() * SharpSmoothingKernel(GetDensityRadius_mm(), distance)};
	}
	return density;
}

//=================================================================================
float C_WaterRendering::SmoothingKernel(const float radius, const Physics::Scalars::distance distance)
{
	// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
	// W_poly6, eq. 20 (2D normalization)
	const auto	volume = (glm::pi<float>() * std::pow(radius, 8.f)) / 4.f;
	const float val	   = std::max(0.f, radius * radius - distance.get() * distance.get());
	return val * val * val / volume;
}

//=================================================================================
float C_WaterRendering::SmoothingKernelDerivative(const float radius, const Physics::Scalars::distance distance)
{
	// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
	// derivative of W_poly6, eq. 20
	if (distance.get() >= radius)
		return 0;
	const float val	  = std::max(0.f, radius * radius - distance.get() * distance.get());
	const float scale = -24.f / (glm::pi<float>() * pow(radius, 8.f));
	return scale * distance.get() * val * val; // minus to keep derivation positive
}

//=================================================================================
float C_WaterRendering::SharpSmoothingKernel(const float radius, const Physics::Scalars::distance distance)
{
	// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
	// W_spiky, eq. 21 but 2D with (h-r)^2 instead of the paper's (h-r)^3
	const float volume = (glm::pi<float>() * std::pow(radius, 4.f)) / 6.f;
	const float value  = std::max(0.f, radius - distance.get());
	return value * value / volume;
}

//=================================================================================
float C_WaterRendering::SharpSmoothingKernelDerivative(const float radius, const Physics::Scalars::distance distance)
{
	// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
	// derivative of W_spiky, eq. 21 (see SharpSmoothingKernel)
	if (distance.get() >= radius)
		return 0;

	const float scale = 12.f / (std::pow(radius, 4.f) * glm::pi<float>());
	return (distance.get() - radius) * scale;
}

//=================================================================================
float C_WaterRendering::ConvertDensityToPressure(const Physics::Scalars::density density) const
{
	// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
	// eq. 12
	const float delta = density.get() - m_DesiredPressure;
	return std::max(0.f, delta) * m_PressureMultiplier;
}

//=================================================================================
void C_WaterRendering::SetDensityRadius_mm(float mm)
{
	m_DensityRadius = Physics::Scalars::distance(mm / 1000.f);
}

//=================================================================================
float C_WaterRendering::GetDensityRadius_mm() const
{
	return m_DensityRadius.get() * 1000.f;
}

//=================================================================================
Physics::Phys2D::force C_WaterRendering::CalculatePressureForce(const Particle& particle) const
{
	// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
	// sec. 3.1, eq. 9-10, symmetrized with Monaghan's p_i/rho_i^2 + p_j/rho_j^2 instead of eq. 10, so it returns acceleration (eq. 8)
	using Physics::Scalars::distanceLiterals::operator""_m;
	Physics::Phys2D::force pressureForce{0, 0};
	if constexpr (s_UseGrid)
	{
		m_Grid.ForEachInRadius(particle.Position.get(), m_Particles, [&](const Particle& otherParticle, float distance) {
			const auto localDensity = otherParticle.LocalDensity;
			if (localDensity < Physics::Scalars::density{1e-4f})
			{
				return;
			}
			if (distance == 0.0)
				return;
			const glm::vec2 dir	  = (otherParticle.Position.get() - particle.Position.get()) / distance;
			const float		slope = SharpSmoothingKernelDerivative(GetDensityRadius_mm(), Physics::Scalars::distance{distance});

			// Monaghan
			const auto MonaghanNormalization = ConvertDensityToPressure(localDensity) / std::pow(localDensity.get(), 2.0f)
											   + ConvertDensityToPressure(particle.LocalDensity) / std::pow(particle.LocalDensity.get(), 2.0f);
			pressureForce += Physics::Phys2D::force{dir * slope * m_ParticleMass.get() * MonaghanNormalization};
		});
	}
	else
	{
		for (int i = 0; i < m_NumParticles; ++i)
		{
			const auto localDensity = m_Particles[i].LocalDensity;
			if (localDensity < Physics::Scalars::density{1e-4f})
			{
				continue;
			}
			const auto distance = Physics::Phys2D::getDistance(m_Particles[i].Position, particle.Position); // kept in pixels/mm scale to match the kernel's normalization
			if (distance == 0.0_m)
				continue;
			const glm::vec2 dir	  = (m_Particles[i].Position.get() - particle.Position.get()) / distance.get();
			const float		slope = SharpSmoothingKernelDerivative(GetDensityRadius_mm(), distance);

			// Monaghan
			const auto MonaghanNormalization = ConvertDensityToPressure(localDensity) / std::pow(localDensity.get(), 2.0f)
											   + ConvertDensityToPressure(particle.LocalDensity) / std::pow(particle.LocalDensity.get(), 2.0f);
			pressureForce += Physics::Phys2D::force{dir * slope * m_ParticleMass.get() * MonaghanNormalization};
		}
	}
	return pressureForce;
}

//=================================================================================
float C_WaterRendering::CalculateSharedPressure(Physics::Scalars::density density1, Physics::Scalars::density density2) const
{
	// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
	// eq. 10, mean pressure of the pair
	return (ConvertDensityToPressure(density1) + ConvertDensityToPressure(density2)) / 2.f;
}

//=================================================================================
void C_WaterRendering::RequestDestroy()
{
	C_Window::RequestDestroy();
}

//=================================================================================
bool C_WaterRendering::CanDestroy() const
{
	return C_Window::CanDestroy();
}

//=================================================================================
void C_WaterRendering::Update()
{
	auto& renderer = Core::C_Application::Get().GetActiveRenderer();

	if (m_bScheduledSetup)
	{
		Setup();
		m_bScheduledSetup = false;
	}

	if (m_bScheduledIndirectCmdUpdate)
	{
		UpdateIndirectHandle(renderer);
	}

	if (m_bScheduledOverlayRedraw)
	{
		RedrawOverlay(renderer);
	}

	if (m_bRunSimulation)
		Simulate();

	RenderDoc::C_DebugScope s("Water draw");
	if constexpr (s_indexed)
	{
		for (const auto& particle : m_Particles)
		{
			const auto density = GetLocalDensity(particle) / m_DensityDivisor;
			m_2DRenderer.Draw(Renderer::RenderCall2D{
				.Position		= {particle.Position.get()},
				.Size			= {m_ParticleRadius * 2.f, m_ParticleRadius * 2.f},
				.Rotation		= 0.f,
				.PipelineHandle = m_Pipeline,
				.Colour			= glm::mix(Colours::blue, Colours::red, density.get()),
			});
		}
	}
	else
	{
		m_2DRenderer.Draw(Renderer::RenderCall2D{
			.Position		= {200, 200},
			.Size			= {m_ParticleRadius * 2.f, m_ParticleRadius * 2.f},
			.Rotation		= 0.f,
			.PipelineHandle = m_Pipeline,
			.Colour			= Colours::red,
			.IndirectBuff	= m_IndirectHandle,
			.HackedArray	= m_ParticlesHandle,
		});
		if (!s_SimulateOnGPU)
		{
			const auto particlesBuffer = static_cast<unsigned int>(sizeof(Particle) * m_NumParticles);
			renderer.SetBufferData(m_ParticlesHandle, particlesBuffer, m_Particles.data());
		}
	}

	auto& GLRenderer = dynamic_cast<C_OGLRenderer&>(renderer);
	m_FBO->Bind<E_FramebufferTarget::Draw>();
	renderer.AddCommand(std::make_unique<Commands::C_GLClear>(Commands::C_GLClear::E_ClearBits::Color | Commands::C_GLClear::E_ClearBits::Depth));
	renderer.AddCommand(std::make_unique<Commands::C_GLViewport>(Renderer::C_Viewport(0, 0, s_Dimensions)));

	const FullScreenSetup fsSetup{
		.shaderName = "fluidDensity",
		.shaderSetup =
			[&](Shaders::C_ShaderProgram& shader) {
				auto& glRM	 = GLRenderer.GetRMGR();
				auto* buffer = glRM.GetBuffer(m_ParticlesHandle);
				buffer->BindBase(5);
				shader.SetUniform("numParticles", m_NumParticles);
				shader.SetUniform("DensityRadius", m_DensityRadius.get() * 1000.f); // shader expects it in mm
				shader.SetUniform("Dimensions", s_Dimensions);
				shader.SetUniform("PressureMultiplier", m_PressureMultiplier);
				shader.SetUniform("ParticleMass", m_ParticleMass.get());
				shader.SetUniform("TargetDensity", m_DesiredPressure);
			},
		.inputTextures = {},
		.renderTarget  = *m_FBO,
	};
	m_RenderInterface->RenderFullScreen(fsSetup);
	m_FBO->Bind<E_FramebufferTarget::Draw>();
	m_2DRenderer.Commit(*m_2DRenderInterfaceHandles.get());
	m_2DRenderer.Clear();
	m_FBO->Unbind<E_FramebufferTarget::Draw>();
}
} // namespace GLEngine::GLRenderer