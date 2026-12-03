#pragma once

#include <GUI/Tools/ImageViewerTool.h>

#include <functional>

namespace GLEngine::GUI {

// Circle in the same normalized UV space as S_ToolInput::UVInImage (0..1, accounts for zoom/pan); Radius is in that same unit.
struct S_ToolCircle {
	ImVec2 Center;
	float  Radius;
};

// Lets the user left-drag a circle over the image (press = center, drag distance = radius), drawing a live preview; fires once per completed drag with the circle in UV space.
class GUI_API_EXPORT C_CircleTool final : public I_ImageViewerTool {
public:
	using CircleCallback = std::function<void(const S_ToolCircle&)>;

	explicit C_CircleTool(CircleCallback onCircleDrawn);

	const char* GetName() const override { return "Circle"; }
	const char* GetIcon() const override;

	void OnUpdate(const S_ToolInput& input, C_ImageViewer& viewer) override;
	void OnDrawOverlay(ImDrawList* drawList, const ImRect& canvasScreenRect) override;
	void OnActivated(C_ImageViewer& viewer) override;
	void OnDeactivated(C_ImageViewer& viewer) override;

private:
	CircleCallback m_OnCircleDrawn;
	bool		   m_bDragging			 = false;
	ImVec2		   m_DragStartInDrawArea = ImVec2(0.f, 0.f);
	ImVec2		   m_DragStartInImage	 = ImVec2(0.f, 0.f);
	ImVec2		   m_CurrentUVInDrawArea = ImVec2(0.f, 0.f);
};

} // namespace GLEngine::GUI
