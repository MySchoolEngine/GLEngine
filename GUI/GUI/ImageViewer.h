#pragma once

#include <GUI/GUIPart.h>
#include <GUI/Tools/ImageViewerTool.h>
#include <GUI/Tools/ToolbarButton.h>

#include <Renderer/Resources/RenderResourceHandle.h>

#include <imgui.h>
#include <memory>
#include <vector>

namespace GLEngine::Renderer {
class I_Renderer;
class ResourceManager;
} // namespace GLEngine::Renderer
struct ImRect;
namespace GLEngine::GUI {
class C_MagnifierTool;

class GUI_API_EXPORT C_ImageViewer : public I_GUIPart {
public:
	explicit C_ImageViewer(Renderer::Handle<Renderer::Texture> texture);
	// Explicitly move-only: m_Tools' unique_ptrs delete the implicit copy ops, and GUI_API_EXPORT's dllexport would otherwise force-instantiate them (C2280).
	C_ImageViewer(C_ImageViewer&&)				   = default;
	C_ImageViewer& operator=(C_ImageViewer&&)	   = default;
	C_ImageViewer(const C_ImageViewer&)			   = delete;
	C_ImageViewer& operator=(const C_ImageViewer&) = delete;

	bool Draw() const override;

	void SetSize(const glm::vec2 dim);
	void SetBackground(Renderer::Handle<Renderer::Texture> texture, const glm::vec2& scale = glm::vec2{1.f, 1.f});
	void AddOverlay(Renderer::Handle<Renderer::Texture> texture, bool flipVertically = false);
	void PopOverlay();
	void ShowLayers(bool show = true);

	// --- Tools & toolbar ---
	I_ImageViewerTool* AddTool(std::unique_ptr<I_ImageViewerTool> tool); // appends; viewer owns it; returns the raw pointer to keep
	void			   SetActiveTool(I_ImageViewerTool* tool);			 // no-op if tool isn't registered on this viewer
	I_ImageViewerTool* GetActiveTool() const;
	I_ImageViewerTool* GetMagnifierTool() const; // the built-in default tool, so code can switch back to it
	void			   ShowToolbar(bool show = true);

	// Action buttons: independent of active-tool selection, never steal it. Clicking just calls OnClick().
	I_ToolbarButton* AddToolbarButton(std::unique_ptr<I_ToolbarButton> button); // appends; viewer owns it; returns the raw pointer to keep

	// Zoom level (the built-in Magnifier tool drives this via wheel; exposed for status/UI purposes)
	float GetZoom() const;
	void  SetZoom(float zoom);

private:
	friend class C_MagnifierTool; // only Magnifier may mutate m_ZoomAreaMin/m_ZoomAreaMax; kept private so other tools can't break the "frozen view" invariant

	struct RenderSettings {
		Renderer::Handle<Renderer::Texture> Handle;
		glm::vec2							Scale;
		bool								bFlipVertically = false;
		bool								bShow			= true;
	};
	RenderSettings						m_Background;
	Renderer::Handle<Renderer::Texture> m_Texture;
	glm::vec2							m_Size; //< Size of GUI, not the image
	mutable float						m_Zoom;
	mutable ImVec2						m_ZoomAreaMin; //< persists across frames and tool switches
	mutable ImVec2						m_ZoomAreaMax;
	mutable void*						m_GUIHandle;
	mutable std::vector<RenderSettings> m_Overlays;
	bool								m_bShowLayers = false;
	mutable bool						m_bShowImage  = true;

	std::vector<std::unique_ptr<I_ImageViewerTool>> m_Tools;				   //< owns the tools
	I_ImageViewerTool*								m_ActiveTool	= nullptr; //< non-owning, points into m_Tools
	I_ImageViewerTool*								m_MagnifierTool = nullptr; //< non-owning, points into m_Tools
	bool											m_bShowToolbar	= false;

	std::vector<std::unique_ptr<I_ToolbarButton>> m_ToolbarButtons; //< owns the action buttons

	// Tracks the last frame's UV so any active tool's DragDeltaUV works regardless of which tool is active.
	mutable ImVec2 m_PrevUVInImage		 = ImVec2(0.f, 0.f);
	mutable bool   m_bPrevDragButtonDown = false;

	bool DrawToolbarIcon(const char* icon, const char* tooltip, bool bHighlighted) const; // returns true if clicked this frame; shared by both tool and button toolbar rows

	static void DrawLayerBox(Renderer::Handle<Renderer::Texture> handle, bool& show, Renderer::I_Renderer& activeRenderer);

	static void DrawImageWithCorrectAxis(void* const imageGPUHandle, const ImVec2& drawArea, const ImRect& rect, bool flipVertically);
};
} // namespace GLEngine::GUI
