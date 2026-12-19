#pragma once

#include <imgui.h>
#include <imgui_internal.h>

namespace GLEngine::GUI::Detail {

// Implementation detail shared by the drag-to-draw tools (Rect/Line/Circle) - not part of the public tool API.
// Maps a point in S_ToolInput::UVInDrawArea space (0..1, ignores zoom) to screen pixels for live-preview drawing.
inline ImVec2 ToScreen(const ImVec2& uvInDrawArea, const ImRect& canvasScreenRect)
{
	const ImVec2 size = canvasScreenRect.Max - canvasScreenRect.Min;
	return ImVec2(canvasScreenRect.Min.x + uvInDrawArea.x * size.x, canvasScreenRect.Min.y + uvInDrawArea.y * size.y);
}

} // namespace GLEngine::GUI::Detail
