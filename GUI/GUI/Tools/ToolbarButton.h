#pragma once

#include <GUI/GUIApi.h>

namespace GLEngine::GUI {

// A toolbar action independent of I_ImageViewerTool's active-tool selection - clicking it never changes which
// mouse tool is active. Covers both a persistent toggle (Play/Pause, via IsToggled) and a one-shot trigger
// (Reset, default IsToggled) with the same shape.
class GUI_API_EXPORT I_ToolbarButton {
public:
	virtual ~I_ToolbarButton();

	virtual const char* GetIcon() const = 0; // may depend on state, e.g. Play vs Pause glyph
	virtual const char* GetName() const = 0; // tooltip
	virtual bool		 IsToggled() const { return false; } // drives the "pressed" highlight
	virtual void		 OnClick()		  = 0;
};

} // namespace GLEngine::GUI
