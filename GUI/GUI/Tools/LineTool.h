#pragma once

#include <GUI/Tools/ImageViewerTool.h>

#include <functional>

namespace GLEngine::GUI {

// Line in the same normalized UV space as S_ToolInput::UVInImage (0..1, accounts for zoom/pan).
struct S_ToolLine {
	ImVec2 Start;
	ImVec2 End;
};

// Lets the user left-drag a line over the image, drawing a live preview; fires once per completed drag with the line in UV space.
class GUI_API_EXPORT C_LineTool final : public I_ImageViewerTool {
public:
	using LineCallback = std::function<void(const S_ToolLine&)>;

	explicit C_LineTool(LineCallback onLineDrawn);

	const char* GetName() const override { return "Line"; }
	const char* GetIcon() const override;

	void OnUpdate(const S_ToolInput& input, C_ImageViewer& viewer) override;
	void OnDrawOverlay(ImDrawList* drawList, const ImRect& canvasScreenRect) override;
	void OnActivated(C_ImageViewer& viewer) override;
	void OnDeactivated(C_ImageViewer& viewer) override;

private:
	LineCallback m_OnLineDrawn;
	bool		 m_bDragging		   = false;
	ImVec2		 m_DragStartInDrawArea = ImVec2(0.f, 0.f);
	ImVec2		 m_DragStartInImage	   = ImVec2(0.f, 0.f);
	ImVec2		 m_CurrentUVInDrawArea = ImVec2(0.f, 0.f);
};

} // namespace GLEngine::GUI
