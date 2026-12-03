#include <GUIStdafx.h>

#include <GUI/Tools/DragPoint.h>
#include <GUI/Tools/RectTool.h>

#include <IconsFontAwesome6.h>
#include <algorithm>

namespace GLEngine::GUI {
//=================================================================================
C_RectTool::C_RectTool(RectCallback onRectDrawn)
	: m_OnRectDrawn(std::move(onRectDrawn))
{
}

//=================================================================================
const char* C_RectTool::GetIcon() const
{
	return ICON_FA_VECTOR_SQUARE;
}

//=================================================================================
void C_RectTool::OnUpdate(const S_ToolInput& input, C_ImageViewer& /*viewer*/)
{
	m_CurrentUVInDrawArea = input.UVInDrawArea;

	if (input.bLeftPressed)
	{
		m_bDragging			  = true;
		m_DragStartInDrawArea = input.UVInDrawArea;
		m_DragStartInImage	  = input.UVInImage;
	}

	if (!m_bDragging || !input.bLeftReleased)
		return;

	m_bDragging = false;

	if (!input.bHovered) // release landed outside the canvas; UVInImage would be stale/zeroed there
		return;

	const ImVec2 min(std::min(m_DragStartInImage.x, input.UVInImage.x), std::min(m_DragStartInImage.y, input.UVInImage.y));
	const ImVec2 max(std::max(m_DragStartInImage.x, input.UVInImage.x), std::max(m_DragStartInImage.y, input.UVInImage.y));
	if (m_OnRectDrawn && max.x > min.x && max.y > min.y)
		m_OnRectDrawn(S_ToolRect{min, max});
}

//=================================================================================
void C_RectTool::OnDrawOverlay(ImDrawList* drawList, const ImRect& canvasScreenRect)
{
	if (!m_bDragging)
		return;

	const ImVec2 screenStart = Detail::ToScreen(m_DragStartInDrawArea, canvasScreenRect);
	const ImVec2 screenEnd	 = Detail::ToScreen(m_CurrentUVInDrawArea, canvasScreenRect);
	drawList->AddRect(screenStart, screenEnd, IM_COL32(255, 255, 0, 255));
}

//=================================================================================
void C_RectTool::OnActivated(C_ImageViewer& /*viewer*/)
{
	m_bDragging = false;
}

//=================================================================================
void C_RectTool::OnDeactivated(C_ImageViewer& /*viewer*/)
{
	m_bDragging = false;
}
} // namespace GLEngine::GUI
