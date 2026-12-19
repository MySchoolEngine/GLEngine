#include <GUIStdafx.h>

#include <GUI/Tools/LambdaToolbarButton.h>

namespace GLEngine::GUI {
//=================================================================================
C_LambdaToolbarButton::C_LambdaToolbarButton(std::string name, IconProvider icon, ClickAction onClick, TogglePredicate isToggled)
	: m_Name(std::move(name))
	, m_Icon(std::move(icon))
	, m_OnClick(std::move(onClick))
	, m_IsToggled(std::move(isToggled))
{
}
} // namespace GLEngine::GUI
