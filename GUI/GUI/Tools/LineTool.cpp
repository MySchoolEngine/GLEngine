#include <GUIStdafx.h>

#include <GUI/Tools/DragPoint.h>
#include <GUI/Tools/LineTool.h>

#include <IconsFontAwesome6.h>

namespace GLEngine::GUI {
//=================================================================================
C_LineTool::C_LineTool(LineCallback onLineDrawn)
	: m_OnLineDrawn(std::move(onLineDrawn))
{
}

//=================================================================================
const char* C_LineTool::GetIcon() const
{
	return ICON_FA_RULER_HORIZONTAL;
}

//=================================================================================
void C_LineTool::OnUpdate(const S_ToolInput& input, C_ImageViewer& /*viewer*/)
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

	const bool bDegenerate = (m_DragStartInImage.x == input.UVInImage.x) && (m_DragStartInImage.y == input.UVInImage.y); // exact equality is intentional: a line has no "zero area" to test, this only filters a true no-movement click
	if (m_OnLineDrawn && !bDegenerate)
		m_OnLineDrawn(S_ToolLine{m_DragStartInImage, input.UVInImage});
}

//=================================================================================
void C_LineTool::OnDrawOverlay(ImDrawList* drawList, const ImRect& canvasScreenRect)
{
	if (!m_bDragging)
		return;

	const ImVec2 screenStart = Detail::ToScreen(m_DragStartInDrawArea, canvasScreenRect);
	const ImVec2 screenEnd	 = Detail::ToScreen(m_CurrentUVInDrawArea, canvasScreenRect);
	drawList->AddLine(screenStart, screenEnd, IM_COL32(255, 255, 0, 255));
}

//=================================================================================
void C_LineTool::OnActivated(C_ImageViewer& /*viewer*/)
{
	m_bDragging = false;
}

//=================================================================================
void C_LineTool::OnDeactivated(C_ImageViewer& /*viewer*/)
{
	m_bDragging = false;
}
} // namespace GLEngine::GUI
