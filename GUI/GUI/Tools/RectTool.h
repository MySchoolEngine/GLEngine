#pragma once

#include <GUI/Tools/ImageViewerTool.h>

#include <functional>

namespace GLEngine::GUI {

// Rect in the same normalized UV space as S_ToolInput::UVInImage (0..1, accounts for zoom/pan). Min.x <= Max.x, Min.y <= Max.y.
struct S_ToolRect {
	ImVec2 Min;
	ImVec2 Max;
};

// Lets the user left-drag a rect over the image, drawing a live preview; fires once per completed drag with the rect in UV space.
class GUI_API_EXPORT C_RectTool final : public I_ImageViewerTool {
public:
	using RectCallback = std::function<void(const S_ToolRect&)>;

	explicit C_RectTool(RectCallback onRectDrawn);

	const char* GetName() const override { return "Rect"; }
	const char* GetIcon() const override;

	void OnUpdate(const S_ToolInput& input, C_ImageViewer& viewer) override;
	void OnDrawOverlay(ImDrawList* drawList, const ImRect& canvasScreenRect) override;
	void OnActivated(C_ImageViewer& viewer) override;
	void OnDeactivated(C_ImageViewer& viewer) override;

private:
	RectCallback m_OnRectDrawn;
	bool		 m_bDragging		   = false;
	ImVec2		 m_DragStartInDrawArea = ImVec2(0.f, 0.f);
	ImVec2		 m_DragStartInImage	   = ImVec2(0.f, 0.f);
	ImVec2		 m_CurrentUVInDrawArea = ImVec2(0.f, 0.f);
};

} // namespace GLEngine::GUI
