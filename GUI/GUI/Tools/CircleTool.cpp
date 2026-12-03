#include <GUIStdafx.h>

#include <GUI/Tools/CircleTool.h>
#include <GUI/Tools/DragPoint.h>

#include <IconsFontAwesome6.h>
#include <cmath>

namespace GLEngine::GUI {
//=================================================================================
C_CircleTool::C_CircleTool(CircleCallback onCircleDrawn)
	: m_OnCircleDrawn(std::move(onCircleDrawn))
{
}

//=================================================================================
const char* C_CircleTool::GetIcon() const
{
	return ICON_FA_CIRCLE;
}

//=================================================================================
void C_CircleTool::OnUpdate(const S_ToolInput& input, C_ImageViewer& /*viewer*/)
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

	const float dx	   = input.UVInImage.x - m_DragStartInImage.x;
	const float dy	   = input.UVInImage.y - m_DragStartInImage.y;
	const float radius = std::sqrt(dx * dx + dy * dy);
	if (m_OnCircleDrawn && radius > 0.f)
		m_OnCircleDrawn(S_ToolCircle{m_DragStartInImage, radius});
}

//=================================================================================
void C_CircleTool::OnDrawOverlay(ImDrawList* drawList, const ImRect& canvasScreenRect)
{
	if (!m_bDragging)
		return;

	const ImVec2 screenCenter = Detail::ToScreen(m_DragStartInDrawArea, canvasScreenRect);
	const ImVec2 screenEdge	  = Detail::ToScreen(m_CurrentUVInDrawArea, canvasScreenRect);
	const float	 dx			  = screenEdge.x - screenCenter.x;
	const float	 dy			  = screenEdge.y - screenCenter.y;
	drawList->AddCircle(screenCenter, std::sqrt(dx * dx + dy * dy), IM_COL32(255, 255, 0, 255));
}

//=================================================================================
void C_CircleTool::OnActivated(C_ImageViewer& /*viewer*/)
{
	m_bDragging = false;
}

//=================================================================================
void C_CircleTool::OnDeactivated(C_ImageViewer& /*viewer*/)
{
	m_bDragging = false;
}
} // namespace GLEngine::GUI
