#pragma once

#include <GUI/GUIApi.h>

#include <imgui.h>

struct ImRect;
namespace GLEngine::GUI {
class C_ImageViewer;

struct S_ToolInput {
	bool   bHovered		  = false;
	ImVec2 UVInDrawArea	  = ImVec2(0.f, 0.f); // 0..1 within the canvas, ignoring zoom
	ImVec2 UVInImage	  = ImVec2(0.f, 0.f); // 0..1 within the full image, accounts for current zoom/pan
	float  WheelDelta	  = 0.f;
	bool   bLeftDown	  = false;
	bool   bLeftPressed	  = false;
	bool   bLeftReleased  = false;
	bool   bRightDown	  = false;
	bool   bRightPressed  = false;
	bool   bRightReleased = false;
	ImVec2 DragDeltaUV	  = ImVec2(0.f, 0.f); // delta in UVInImage space since last frame, while a button is held
};

class GUI_API_EXPORT I_ImageViewerTool {
public:
	virtual ~I_ImageViewerTool();

	virtual const char* GetName() const = 0; // toolbar tooltip
	virtual const char* GetIcon() const = 0; // FontAwesome glyph, e.g. ICON_FA_MAGNIFYING_GLASS

	virtual void OnUpdate(const S_ToolInput& input, C_ImageViewer& viewer) = 0;
	virtual void OnActivated(C_ImageViewer& /*viewer*/) {}
	virtual void OnDeactivated(C_ImageViewer& /*viewer*/) {}
	virtual void OnDrawOverlay(ImDrawList* /*drawList*/, const ImRect& /*canvasScreenRect*/, const S_ToolInput& /*input*/) {} // optional live preview, in screen space; most tools draw nothing. input is this frame's, same as just passed to OnUpdate
};
} // namespace GLEngine::GUI
