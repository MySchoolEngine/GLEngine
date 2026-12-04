#pragma once

#include <GUI/Tools/ToolbarButton.h>

#include <functional>
#include <string>

namespace GLEngine::GUI {

// Generic I_ToolbarButton driven entirely by callables supplied at construction - owns no model state itself,
// just queries/dispatches into whatever it's given. Covers Play/Pause/Reset-style buttons with no new subclass.
class GUI_API_EXPORT C_LambdaToolbarButton final : public I_ToolbarButton {
public:
	using IconProvider	  = std::function<const char*()>;
	using TogglePredicate = std::function<bool()>;
	using ClickAction	  = std::function<void()>;

	C_LambdaToolbarButton(std::string name, IconProvider icon, ClickAction onClick, TogglePredicate isToggled = [] { return false; });

	const char* GetName() const override { return m_Name.c_str(); }
	const char* GetIcon() const override { return m_Icon(); }
	bool		IsToggled() const override { return m_IsToggled(); }
	void		OnClick() override { m_OnClick(); }

private:
	std::string		m_Name;
	IconProvider	m_Icon;
	ClickAction		m_OnClick;
	TogglePredicate m_IsToggled;
};

} // namespace GLEngine::GUI
