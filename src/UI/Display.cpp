/*
 * Display.cpp
 *
 * Created: 04/11/2014 09:42:47
 *  Author: David
*/

#include <UI/Display.hpp>
#include "Icons/Icons.hpp"
#include "General/SimpleMath.h"

#undef min
#undef max
#undef array
#undef result
#include <algorithm>

#define DEBUG 0
#include "Debug.hpp"

extern UTFT lcd;

const int maxXerror = 8, maxYerror = 8;		// how close (in pixels) the X and Y coordinates of a touch event need to be to the outline of the button for us to allow it


namespace
{
void FillRoundedBox(int x1, int y1, int x2, int y2, int radius, Colour colour)
{
	if (x2 < x1 || y2 < y1)
	{
		return;
	}
	const int maxRadiusX = (x2 - x1) / 2;
	const int maxRadiusY = (y2 - y1) / 2;
	if (radius > maxRadiusX) radius = maxRadiusX;
	if (radius > maxRadiusY) radius = maxRadiusY;
	if (radius < 2)
	{
		lcd.setColor(colour);
		lcd.fillRect(x1, y1, x2, y2);
		return;
	}
	lcd.setColor(colour);
	lcd.fillRect(x1 + radius, y1, x2 - radius, y2);
	lcd.fillRect(x1, y1 + radius, x2, y2 - radius);
	lcd.fillCircle(x1 + radius, y1 + radius, radius);
	lcd.fillCircle(x2 - radius, y1 + radius, radius);
	lcd.fillCircle(x1 + radius, y2 - radius, radius);
	lcd.fillCircle(x2 - radius, y2 - radius, radius);
}

void DrawModernBox(int x1, int y1, int x2, int y2, int radius, Colour fill, Colour border)
{
	FillRoundedBox(x1, y1, x2, y2, radius, border);
	if (x2 - x1 > 2 && y2 - y1 > 2)
	{
		FillRoundedBox(x1 + 1, y1 + 1, x2 - 1, y2 - 1, radius > 2 ? radius - 1 : radius, fill);
	}
}
}

// Static fields of class DisplayField
LcdFont DisplayField::defaultFont = nullptr;
Colour DisplayField::defaultFcolour = white;
Colour DisplayField::defaultBcolour = black;
Colour DisplayField::defaultButtonBorderColour = black;
Colour DisplayField::defaultGradColour = 0;
Colour DisplayField::defaultPressedBackColour = black;
Colour DisplayField::defaultPressedGradColour = 0;
Palette DisplayField::defaultIconPalette = IconPaletteLight;

DisplayField::DisplayField(PixelNumber py, PixelNumber px, PixelNumber pw)
	: y(py), x(px), width(pw), fcolour(defaultFcolour), bcolour(defaultBcolour),
		changed(true), visible(true), underlined(false), border(false), textRows(1), align(TextAlignment::Left), next(nullptr)
{
}

void DisplayField::SetTextRows(const char * _ecv_array null t)
{
	unsigned int rows = 1;
	if (t != nullptr)
	{
		while (*t != 0)
		{
			if (*t == '\n')
			{
				++rows;
			}
			++t;
		}
	}
	textRows = rows;
}

void DisplayField::SetPositionAndWidth(PixelNumber newX, PixelNumber newWidth)
{
	if (x == newX && width == newWidth)
	{
		return;
	}
	x = newX;
	width = newWidth;
	changed = true;
}

void DisplayField::SetPosition(PixelNumber x, PixelNumber y)
{
	if (this->x == x && this->y == y)
	{
		return;
	}
	this->x = x;
	this->y = y;
	changed = true;
}

ModernPanelField::ModernPanelField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph,
		Colour fill, Colour border, uint8_t pradius)
	: DisplayField(py, px, pw), height(ph), borderColour(border), radius(pradius)
{
	bcolour = fill;
}

void ModernPanelField::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (full || changed)
	{
		const int x1 = (int)x + (int)xOffset;
		const int y1 = (int)y + (int)yOffset;
		const int x2 = x1 + (int)width - 1;
		const int y2 = y1 + (int)height - 1;
#if DISPLAY_X == 800
		DrawModernBox(x1, y1, x2, y2, radius, bcolour, borderColour);
		if (!full)
		{
			// The panel was repainted on its own (e.g. outline colour changed). Fields drawn on
			// top of it come later in the list, so mark them for redraw in this same pass.
			for (DisplayField * null f = next; f != nullptr; f = f->next)
			{
				if (f->GetMinX() >= x && f->GetMaxX() <= x + width - 1 && f->GetMinY() >= y && f->GetMaxY() <= y + height - 1)
				{
					f->SetChanged();
				}
			}
		}
#else
		lcd.setColor(bcolour);
		lcd.fillRoundRect(x1, y1, x2, y2);
		lcd.setColor(borderColour);
		lcd.drawRoundRect(x1, y1, x2, y2);
#endif
		changed = false;
	}
}

/*static*/ void DisplayField::SetDefaultColours(Colour pf, Colour pb, Colour pbb, Colour pg, Colour pbp, Colour pgp, Palette pal)
{
	defaultFcolour = pf;
	defaultBcolour = pb;
	defaultButtonBorderColour = pbb;
	defaultGradColour = pg;
	defaultPressedBackColour = pbp;
	defaultPressedGradColour = pgp;
	defaultIconPalette = pal;
}

/*static*/ PixelNumber DisplayField::GetTextWidth(const char* _ecv_array s, PixelNumber maxWidth)
{
	lcd.setFont(DisplayField::defaultFont);
	lcd.setTextPos(0, 9999, maxWidth);
	lcd.printf("%s", s);						// dummy print to get text width
	return lcd.getTextX();
}

/*static*/ PixelNumber DisplayField::GetTextWidth(const char* _ecv_array s, PixelNumber maxWidth, size_t maxChars)
{
	lcd.setTextPos(0, 9999, maxWidth);
	lcd.printf("%.*s", maxChars, s);				// dummy print to get text width
	return lcd.getTextX();
}

// Number of bytes of s that fit in maxWidth pixels in the current font. When the whole string
// does not fit, 'truncated' is set and room is left for a trailing "..", so a long name ends in
// dots instead of a glyph cut in half at the clip margin. UTF-8 sequences are never split.
/*static*/ size_t DisplayField::FitChars(const char* _ecv_array s, PixelNumber maxWidth, bool& truncated)
{
	size_t len = strlen(s);
	truncated = false;
	if (GetTextWidth(s, 9999, len) <= maxWidth)
	{
		return len;
	}
	truncated = true;
	const PixelNumber dots = GetTextWidth("..", 9999, 2) + 2;		// +2: inter-character gap
	const PixelNumber room = (maxWidth > dots) ? maxWidth - dots : 0;
	while (len != 0)
	{
		--len;
		while (len != 0 && ((uint8_t)s[len] & 0xC0) == 0x80)
		{
			--len;
		}
		if (GetTextWidth(s, 9999, len) <= room)
		{
			break;
		}
	}
	while (len != 0 && s[len - 1] == ' ')
	{
		--len;
	}
	return len;
}

void DisplayField::Show(bool v)
{
	if (visible != v)
	{
		visible = changed = v;
	}
}

// Find the best match to a touch event in a list of fields
ButtonPress DisplayField::FindEvent(PixelNumber x, PixelNumber y, DisplayField * null p)
{
	int bestError = maxXerror + maxYerror;
	ButtonPress best;
	while (p != nullptr)
	{
		p->CheckEvent(x, y, bestError, best);
		p = p->next;
	}
	return best;
}

void DisplayField::SetColours(Colour pf, Colour pb)
{
	if (fcolour != pf || bcolour != pb)
	{
		fcolour = pf;
		bcolour = pb;
		changed = true;
	}
}

// ButtonPress class methods
ButtonPress::ButtonPress() : button(nullptr), index(0) { }

ButtonPress::ButtonPress(ButtonBase *b, unsigned int pi) : button(b), index(pi) { }

void ButtonPress::Set(ButtonBase *b, unsigned int pi)
{
	button = b;
	index = pi;
}

void ButtonPress::Clear()
{
	button = nullptr;
	index = 0;
}

event_t ButtonPress::GetEvent() const
{
	return button->GetEvent();
}

int ButtonPress::GetIParam() const
{
	return button->GetIParam(index);
}

const char* _ecv_array ButtonPress::GetSParam() const
{
	return button->GetSParam(index);
}

bool ButtonPress::operator==(const ButtonPress& other) const { return button == other.button && index == other.index; }

// Window class methods
Window::Window(Colour pb)
	: root(nullptr), next(nullptr), backgroundColour(pb)
{
}

// Prepend a field to the linked list of displayed fields
void Window::AddField(DisplayField *d)
{
	d->next = root;
	root = d;
}

bool Window::ObscuredByPopup(const DisplayField *p) const
{
	return next != nullptr
			&& (  (   p->GetMaxY() >= next->Ypos() && p->GetMinY() < next->Ypos() + next->GetHeight()
				   && p->GetMaxX() >= next->Xpos() && p->GetMinX() < next->Xpos() + next->GetWidth()
				  )
				|| next->ObscuredByPopup(p)
			   );
}

bool Window::Visible(const DisplayField *p) const
{
	return p->IsVisible() && !ObscuredByPopup(p);
}

// Get the field that has been touched, or nullptr if we can't find one
ButtonPress Window::FindEvent(PixelNumber x, PixelNumber y)
{
	return (next != nullptr) ? next->FindEvent(x, y)
			: (x < Xpos() || y < Ypos()) ? ButtonPress()
				: DisplayField::FindEvent(x - Xpos(), y - Ypos(), root);
}

// Get the field that has been touched, but search only outside the popup
ButtonPress Window::FindEventOutsidePopup(PixelNumber x, PixelNumber y)
{
	if (next == nullptr) return ButtonPress();

	ButtonPress f = DisplayField::FindEvent(x, y, root);
	return (f.IsValid() && Visible(f.GetButton())) ? f : ButtonPress();
}

void Window::SetPopup(PopupWindow * p, PixelNumber px, PixelNumber py, bool redraw, const PixelNumber displayX, const PixelNumber displayY)
{
	if (px == AutoPlace)
	{
		px = (displayX - p->GetWidth())/2;
	}
	if (py == AutoPlace)
	{
		py = (displayY - p->GetHeight())/2;
	}
	p->SetPos(px, py);
	Window *pw = this;
	while (pw->next != nullptr)
	{
		if (pw->next == p)
		{
			if (redraw)
			{
				p->Refresh(true);
			}
			return;				// popup is already displayed
		}
		pw = pw->next;
	}
	p->next = nullptr;			// ensure no nested popup
	pw->next = p;
	if (redraw)
	{
		p->Refresh(true);
	}
}

void Window::ClearPopup(bool redraw, PopupWindow *whichOne)
{
	if (next != nullptr)
	{
		// Find the penultimate window
		Window *pw = this;
		while (pw->next->next != nullptr)
		{
			pw = pw->next;
		}

		if (whichOne == nullptr || whichOne == pw->next)
		{
			const PixelNumber xmin = pw->next->Xpos(), xmax = xmin + pw->next->GetWidth() - 1, ymin = pw->next->Ypos(), ymax = ymin + pw->next->GetHeight() - 1;
			bool popupWasContained = pw->Contains(xmin, ymin, xmax, ymax);
			if (popupWasContained)
			{
				// Clear the area that was occupied by the last window to the background colour of the penultimate window
				lcd.setColor(pw->backgroundColour);
				lcd.fillRoundRect(xmin, ymin, xmax, ymax);
			}

			// Detach the last window
			pw->next = nullptr;

			if (redraw)
			{
				if (popupWasContained)
				{
					// Re-display the fields of the penultimate window that were obscured
					for (DisplayField * null pp = pw->root; pp != nullptr; pp = pp->next)
					{
						if (pp->IsVisible())
						{
							pp->Refresh(true, pw->Xpos(), pw->Ypos());
						}
					}
				}
				else
				{
					Refresh(true);		// redraw everything
				}
			}
		}
	}
}

bool Window::IsPopupActive(const PopupWindow *popup)
{
	for (PopupWindow *pw = next; pw; pw = pw->next)
	{
		if (pw == popup)
		{
			return true;
		}
	}
	return false;
}


// Redraw the specified field
void Window::Redraw(DisplayField *f)
{
	for (DisplayField * null p = root; p != nullptr; p = p->next)
	{
		if (p == f)
		{
			// The field belongs to this window
			if (!ObscuredByPopup(p))
			{
				if (p->IsVisible())
				{
					p->Refresh(true, Xpos(), Ypos());
				}
				else
				{
					lcd.setColor(backgroundColour);
					lcd.fillRect(p->GetMinX() + Xpos(), p->GetMinY() + Ypos(), p->GetMaxX() + Xpos(), p->GetMaxY() + Ypos());
				}
			}
			return;
		}
	}

	// Else we didn't find the field in our window, so look in nested windows
	if (next != nullptr)
	{
		next->Redraw(f);
	}
}

void Window::Show(DisplayField * null f, bool v)
{
	if (f != nullptr && (f->IsVisible() != v || f->HasChanged()))
	{
		f->Show(v);

		// Check whether the field is currently in the display list, if so then show or hide it
		for (DisplayField *p = root; p != nullptr; p = p->next)
		{
			if (p == f)
			{
				if (ObscuredByPopup(f))
				{
					// nothing to do
				}
				else if (v)
				{
					f->Refresh(true, Xpos(), Ypos());
				}
				else
				{
					lcd.setColor(backgroundColour);
					lcd.fillRect(f->GetMinX(), f->GetMinY(), f->GetMaxX(), f->GetMaxY());
				}
				return;
			}
		}

		// Else we didn't find it, so maybe it is in a popup field
		if (next != nullptr)
		{
			next->Redraw(f);
		}
	}
}

// Show the button as pressed or not
void Window::Press(ButtonPress bp, bool v)
{
	if (bp.IsValid())
	{
		bp.GetButton()->Press(v, bp.GetIndex());
		if (bp.GetButton()->IsVisible() && bp.GetButton()->RedrawOnPress())		// need to check this in case we are releasing the button and it has gone invisible since we pressed it
		{
			Redraw(bp.GetButton());
		}
	}
}

MainWindow::MainWindow() : Window(black), staticLeftMargin(0)
{
}

void MainWindow::Init(Colour bc)
{
	backgroundColour = bc;
}

// Refresh all fields. If 'full' is true then we rewrite them all, else we just rewrite those that have changed.
void MainWindow::Refresh(bool full)
{
	if (full)
	{
		lcd.fillScr(backgroundColour, staticLeftMargin);
	}

	for (DisplayField * null pp = root; pp != nullptr; pp = pp->next)
	{
		if (Visible(pp))
		{
			pp->Refresh(full, 0, 0);
		}
	}
	if (next != nullptr)
	{
		next->Refresh(full);
	}
}

bool MainWindow::Contains(PixelNumber xmin, PixelNumber ymin, PixelNumber xmax, PixelNumber ymax) const
{
	UNUSED(xmin); UNUSED(ymin); UNUSED(xmax); UNUSED(ymax);
	return true;
}

void MainWindow::ClearAllPopups()
{
	while (next != nullptr)
	{
		ClearPopup(true);
	}
}

PopupWindow::PopupWindow(PixelNumber ph, PixelNumber pw, Colour pb, Colour pBorder, bool roundCorners)
	: Window(pb), height(ph), width(pw), borderColour(pBorder), roundedCorners(roundCorners)
{
}

void PopupWindow::Refresh(bool full)
{
	if (full)
	{
		// Draw a rectangle inside the border
		lcd.setColor(backgroundColour);
		if (roundedCorners)
		{
			lcd.fillRoundRect(xPos + 1, yPos + 2, xPos + width - 2, yPos + height - 3);
		}
		else
		{
			lcd.fillRect(xPos, yPos, xPos + width, yPos + height);
		}

		// Flat single-pixel popup border.
		lcd.setColor(borderColour);
		if (roundedCorners)
		{
			lcd.drawRoundRect(xPos, yPos, xPos + width - 1, yPos + height - 1);
		}
		else
		{
			lcd.drawRect(xPos, yPos, xPos + width - 1, yPos + height - 1);
		}
	}

	for (DisplayField * null p = root; p != nullptr; p = p->next)
	{
		if (p->IsVisible() && (full || !ObscuredByPopup(p)))
		{
			p->Refresh(full, xPos, yPos);
		}
	}

	if (next != nullptr)
	{
		next->Refresh(full);
	}
}

bool PopupWindow::Contains(PixelNumber xmin, PixelNumber ymin, PixelNumber xmax, PixelNumber ymax) const
{
	return xPos + 2 <= xmin && yPos + 2 <= ymin && xPos + width >= xmax + 3 && yPos + height >= ymax + 3;
}

void ColourGradientField::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (full)
	{
		PixelNumber px = x + xOffset;
		const PixelNumber py = y + yOffset;
		const PixelNumber lineRepeat = width/128;
		for (PixelNumber i = 0; i < 32; ++i)
		{
			lcd.setColor(i << 11);
			for (PixelNumber j = 0; j < lineRepeat; ++j)
			{
				lcd.drawLine(px, py, px, py + height - 1);
				++px;
			}
		}
		for (PixelNumber i = 0; i < 64; ++i)
		{
			lcd.setColor(i << 5);
			for (PixelNumber j = 0; j < lineRepeat; ++j)
			{
				lcd.drawLine(px, py, px, py + height - 1);
				++px;
			}
		}
		for (PixelNumber i = 0; i < 32; ++i)
		{
			lcd.setColor(i);
			for (PixelNumber j = 0; j < lineRepeat; ++j)
			{
				lcd.drawLine(px, py, px, py + height - 1);
				++px;
			}
		}
	}
}

PixelNumber FieldWithText::GetHeight() const
{
	PixelNumber height = UTFT::GetFontHeight(font) * textRows;
	height += (textRows - 1) * 2;		// 2px space between lines
	if (underlined)
	{
		height += 2;					// one space and the underline
	}
	if (border)
	{
		height += 4;					// one space abd border top and bottom
	}
	return height;
}

void FieldWithText::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (full || changed)
	{
		xOffset += x;
		yOffset += y;
		PixelNumber textWidth = width;
		if (border)
		{
			if (full)
			{
				lcd.setColor(fcolour);
				lcd.drawRect(xOffset, yOffset, xOffset + width - 1, yOffset + GetHeight() - 1);
			}
			xOffset += 2;
			yOffset += 2;
			textWidth -= 4;
		}

		lcd.setFont(font);
		lcd.setColor(fcolour);
		lcd.setBackColor(bcolour);

		// Do a dummy print to get the text width. Needed for underlining and for centre- or right-aligned text.
		lcd.setTextPos(0, 9999, textWidth);
		PrintText();
		const PixelNumber actualWidth = lcd.getTextX();
		const PixelNumber underlineY = yOffset + UTFT::GetFontHeight(font) + 1;
		if (underlined)
		{
			// Remove previous underlining
			lcd.setColor(bcolour);
			lcd.drawLine(xOffset, underlineY, xOffset + textWidth - 1, underlineY);
			lcd.setColor(fcolour);
		}

		lcd.setTextPos(xOffset, yOffset, xOffset + textWidth);
		if (align == TextAlignment::Left)
		{
			PrintText();
			lcd.clearToMargin();
			if (underlined)
			{
				lcd.drawLine(xOffset, underlineY, xOffset + actualWidth, underlineY);
			}
		}
		else
		{
			lcd.clearToMargin();
			PixelNumber spare = textWidth - actualWidth;
			if (align == TextAlignment::Centre)
			{
				const PixelNumber textX = xOffset + spare/2;
				lcd.setTextPos(textX, yOffset, xOffset + textWidth);
				PrintText();
				if (underlined)
				{
					lcd.drawLine(textX, underlineY, textX + actualWidth - 1, underlineY);
				}
			}
			else
			{
				// Must be right aligned. Try to add a right margin of up to 3 pixels for better appearance.
				if (spare <= 3)
				{
					spare = 0;
				}
				else
				{
					spare -= 3;
				}
				const PixelNumber textX = xOffset + spare;
				lcd.setTextPos(textX, yOffset, xOffset + textWidth);
				PrintText();
				if (underlined)
				{
					lcd.drawLine(textX, underlineY, textX + actualWidth, underlineY);
				}
			}
		}
		changed = false;
	}
}

void TextField::PrintText() const
{
	if (label != nullptr)
	{
		lcd.printf("%s", label);
	}
	if (text != nullptr)
	{
		lcd.printf("%s", text);
	}
}

void FloatField::PrintText() const
{
	if (label != nullptr)
	{
		lcd.printf("%s", label);
	}
	lcd.printf("%.*f", numDecimals, static_cast<double>(val));
	if (units != nullptr)
	{
		lcd.printf("%s", units);
	}
}

void IntegerField::PrintText() const
{
	if (label != nullptr)
	{
		lcd.printf("%s", label);
	}
	lcd.printf("%d", val);
	if (units != nullptr)
	{
		lcd.printf("%s", units);
	}
}

void StaticTextField::PrintText() const
{
	if (text != nullptr)
	{
		lcd.printf("%s", text);
	}
}

ButtonBase::ButtonBase(PixelNumber py, PixelNumber px, PixelNumber pw)
	: DisplayField(py, px, pw),
	  borderColour(defaultButtonBorderColour), gradColour(defaultGradColour),
	  pressedBackColour(defaultPressedBackColour), pressedGradColour(defaultPressedGradColour), evt(nullEvent), pressed(false), customHeight(0)
{
}

PixelNumber ButtonBase::textMargin = 1;
PixelNumber ButtonBase::iconMargin = 1;

void ButtonBase::DrawOutline(PixelNumber xOffset, PixelNumber yOffset, bool isPressed) const
{
	// Modern flat button: no bevel/gradient, just a solid rounded surface and a
	// restrained one-pixel outline. Pressed state is indicated by the accent fill.
	const PixelNumber x1 = x + xOffset;
	const PixelNumber y1 = y + yOffset;
	const PixelNumber x2 = x1 + width - 1;
	const PixelNumber y2 = y1 + GetHeight() - 1;

#if DISPLAY_X == 800
	const int h = (int)GetHeight();
	const int w = (int)width;
	int radius = 12;
	if (h < 38) radius = 8;
	if (w < 48) radius = 7;
	DrawModernBox((int)x1, (int)y1, (int)x2, (int)y2, radius,
			isPressed ? pressedBackColour : bcolour, borderColour);
#else
	lcd.setColor(isPressed ? pressedBackColour : bcolour);
	lcd.fillRoundRect(x1, y1, x2, y2);
	lcd.setColor(borderColour);
	lcd.drawRoundRect(x1, y1, x2, y2);
#endif
}

void ButtonBase::CheckEvent(PixelNumber x, PixelNumber y, int& bestError, ButtonPress& best) /*override*/
{
	if (IsVisible() && GetEvent() != nullEvent)
	{
		const int xError = (x < GetMinX()) ? GetMinX() - x
								: (x > GetMaxX()) ? x - GetMaxX()
									: 0;
		if (xError < maxXerror)
		{
			const int yError = (y < GetMinY()) ? GetMinY() - y
									: (y > GetMaxY()) ? y - GetMaxY()
										: 0;
			if (yError < maxYerror && xError + yError < bestError)
			{
				bestError = xError + yError;
				best.Set(this, 0);
			}
		}
	}
}

SingleButton::SingleButton(PixelNumber py, PixelNumber px, PixelNumber pw)
	: ButtonBase(py, px, pw)
{
	param.sParam = nullptr;
}

void SingleButton::DrawOutline(PixelNumber xOffset, PixelNumber yOffset) const
{
	ButtonBase::DrawOutline(xOffset, yOffset, pressed);
}

void SingleButton::Press(bool p, int index) /*override*/
{
	UNUSED(index);
	if (p != pressed)
	{
		pressed = p;
		changed = true;
	}
}

namespace
{
// Icon set. Each VectorIcon is a short drawing program on a 48x48 grid, scaled to the button and
// drawn with one stroke weight so every icon has the same visual weight. The table is generated by
// Tools/IconSet/icons.py: edit the icons there and paste its output over the table. Opcodes and their arguments (grid units):
//   1 line n x0 y0 .. (open polyline)   2 loop n x0 y0 .. (closed)   3 fill n x0 y0 .. (convex polygon)
//   4 circle cx cy r   5 disc cx cy r   6 rect x1 y1 x2 y2 radius   7 filled rect   8 arc cx cy r k0 k1 (15 deg steps)
enum IconOp : uint8_t { OpEnd = 0, OpLine, OpLoop, OpFill, OpCircle, OpDisc, OpRect, OpFillRect, OpArc };

// BEGIN generated icon data (Tools/IconSet/icons.py cpp)
const uint8_t iconProgram[1073] =
{
	/* Logo         */ 6, 5, 5, 43, 43, 10, 1, 2, 14, 17, 34, 17, 1, 2, 14, 24, 28, 24, 1, 2, 14, 31, 34, 31, 0,
	/* Home         */ 1, 3, 5, 23, 24, 7, 43, 23, 1, 4, 11, 18, 11, 41, 37, 41, 37, 18, 1, 4, 20, 41, 20, 30, 28, 30, 28, 41, 0,
	/* Print        */ 6, 5, 4, 43, 44, 6, 1, 2, 5, 14, 43, 14, 3, 4, 19, 14, 29, 14, 26, 20, 22, 20, 7, 17, 27, 31, 37, 2, 1, 2, 11, 38, 37, 38, 0,
	/* Console      */ 6, 4, 7, 44, 41, 6, 1, 3, 12, 17, 19, 24, 12, 31, 1, 2, 23, 31, 35, 31, 0,
	/* Settings     */ 2, 32, 20, 11, 21, 4, 27, 4, 28, 11, 31, 12, 36, 8, 40, 12, 36, 17, 37, 20, 44, 21, 44, 27, 37, 28, 36, 31, 40, 36, 36, 40, 31, 36, 28, 37, 27, 44, 21, 44, 20, 37, 17, 36, 12, 40, 8, 36, 12, 31, 11, 28, 4, 27, 4, 21, 11, 20, 12, 17, 8, 12, 12, 8, 17, 12, 4, 24, 24, 6, 0,
	/* Files        */ 2, 6, 5, 41, 5, 8, 18, 8, 22, 13, 43, 13, 43, 41, 1, 2, 5, 19, 43, 19, 0,
	/* Move         */ 1, 2, 24, 5, 24, 43, 1, 2, 5, 24, 43, 24, 1, 3, 18, 11, 24, 5, 30, 11, 1, 3, 18, 37, 24, 43, 30, 37, 1, 3, 11, 18, 5, 24, 11, 30, 1, 3, 37, 18, 43, 24, 37, 30, 0,
	/* Extrude      */ 6, 14, 3, 34, 13, 2, 3, 4, 17, 13, 31, 13, 27, 21, 21, 21, 1, 2, 24, 26, 24, 44, 1, 3, 16, 36, 24, 44, 32, 36, 0,
	/* Retract      */ 6, 14, 3, 34, 13, 2, 3, 4, 17, 13, 31, 13, 27, 21, 21, 21, 1, 2, 24, 44, 24, 26, 1, 3, 16, 34, 24, 26, 32, 34, 0,
	/* Macro        */ 6, 9, 4, 39, 44, 5, 3, 3, 19, 15, 19, 33, 32, 24, 0,
	/* HomeAll      */ 1, 3, 5, 23, 24, 7, 43, 23, 1, 4, 11, 18, 11, 41, 37, 41, 37, 18, 5, 24, 30, 5, 0,
	/* BedMesh      */ 2, 4, 14, 11, 43, 11, 34, 37, 5, 37, 1, 2, 24, 11, 15, 37, 1, 2, 33, 11, 25, 37, 1, 2, 11, 20, 40, 20, 1, 2, 8, 28, 37, 28, 0,
	/* Nozzle       */ 6, 12, 5, 36, 18, 3, 3, 5, 16, 18, 32, 18, 27, 29, 24, 33, 21, 29, 1, 2, 14, 40, 34, 40, 0,
	/* Bed          */ 7, 5, 33, 43, 39, 2, 1, 4, 15, 27, 12, 21, 15, 15, 12, 9, 1, 4, 25, 27, 22, 21, 25, 15, 22, 9, 1, 4, 35, 27, 32, 21, 35, 15, 32, 9, 0,
	/* Chamber      */ 6, 5, 5, 43, 43, 6, 1, 2, 24, 13, 24, 28, 5, 24, 32, 5, 1, 2, 28, 15, 31, 15, 1, 2, 28, 21, 31, 21, 0,
	/* Spindle      */ 6, 13, 3, 35, 19, 3, 3, 4, 18, 19, 30, 19, 27, 25, 21, 25, 1, 2, 24, 25, 24, 45, 1, 2, 20, 31, 28, 35, 1, 2, 20, 38, 28, 42, 0,
	/* Cnc          */ 6, 18, 3, 30, 19, 2, 1, 5, 24, 19, 18, 25, 30, 31, 18, 37, 24, 44, 0,
	/* Laser        */ 6, 13, 3, 35, 17, 3, 3, 4, 18, 17, 30, 17, 27, 23, 21, 23, 1, 2, 24, 23, 24, 33, 1, 2, 17, 40, 31, 40, 1, 2, 24, 33, 24, 46, 1, 2, 19, 35, 29, 45, 1, 2, 29, 35, 19, 45, 0,
	/* Fan          */ 4, 24, 24, 22, 3, 6, 23, 20, 17, 15, 16, 8, 21, 4, 27, 6, 27, 15, 3, 6, 28, 23, 33, 17, 40, 16, 44, 21, 42, 27, 33, 27, 3, 6, 25, 28, 31, 33, 32, 40, 27, 44, 21, 42, 21, 33, 3, 6, 20, 25, 15, 31, 8, 32, 4, 27, 6, 21, 15, 21, 5, 24, 24, 4, 0,
	/* Output       */ 3, 3, 29, 3, 12, 28, 27, 28, 3, 3, 21, 20, 37, 20, 19, 45, 0,
	/* Plus         */ 1, 2, 24, 8, 24, 40, 1, 2, 8, 24, 40, 24, 0,
	/* ArrowUp      */ 1, 3, 9, 31, 24, 16, 39, 31, 0,
	/* ArrowDown    */ 1, 3, 9, 17, 24, 32, 39, 17, 0,
	/* ArrowLeft    */ 1, 3, 31, 9, 16, 24, 31, 39, 0,
	/* ArrowRight   */ 1, 3, 17, 9, 32, 24, 17, 39, 0,
	/* Stop         */ 7, 9, 9, 39, 39, 7, 0,
	/* Pause        */ 7, 11, 8, 20, 40, 3, 7, 28, 8, 37, 40, 3, 0,
	/* Play         */ 3, 3, 13, 6, 13, 42, 41, 24, 0,
	/* Close        */ 1, 2, 10, 10, 38, 38, 1, 2, 38, 10, 10, 38, 0,
	/* Backspace    */ 2, 5, 3, 24, 15, 9, 45, 9, 45, 39, 15, 39, 1, 2, 24, 18, 36, 30, 1, 2, 36, 18, 24, 30, 0,
	/* Enter        */ 1, 3, 40, 8, 40, 29, 9, 29, 1, 3, 18, 20, 9, 29, 18, 38, 0,
	/* Shift        */ 2, 7, 24, 5, 43, 24, 32, 24, 32, 42, 16, 42, 16, 24, 5, 24, 0,
	/* Keyboard     */ 6, 3, 10, 45, 38, 5, 7, 9, 16, 13, 20, 0, 7, 16, 16, 20, 20, 0, 7, 23, 16, 27, 20, 0, 7, 30, 16, 34, 20, 0, 7, 36, 16, 40, 20, 0, 7, 9, 23, 13, 27, 0, 7, 16, 23, 20, 27, 0, 7, 23, 23, 27, 27, 0, 7, 30, 23, 34, 27, 0, 7, 36, 23, 40, 27, 0, 1, 2, 15, 31, 33, 31, 0,
	/* KeyboardHide */ 6, 4, 3, 44, 29, 5, 7, 9, 8, 13, 12, 0, 7, 16, 8, 20, 12, 0, 7, 23, 8, 27, 12, 0, 7, 30, 8, 34, 12, 0, 7, 36, 8, 40, 12, 0, 7, 9, 14, 13, 18, 0, 7, 16, 14, 20, 18, 0, 7, 23, 14, 27, 18, 0, 7, 30, 14, 34, 18, 0, 7, 36, 14, 40, 18, 0, 1, 2, 16, 22, 32, 22, 1, 3, 16, 36, 24, 44, 32, 36, 0,
	/* Objects      */ 6, 3, 7, 45, 41, 6, 7, 10, 15, 22, 33, 2, 7, 27, 13, 38, 21, 2, 6, 27, 26, 38, 35, 1, 1, 2, 27, 26, 38, 35, 0,
	/* Quick        */ 6, 5, 5, 21, 21, 4, 6, 27, 5, 43, 21, 4, 6, 5, 27, 21, 43, 4, 7, 27, 27, 43, 43, 4, 0,
	/* MotorOff     */ 6, 7, 7, 41, 41, 6, 4, 24, 24, 9, 5, 24, 24, 3, 1, 2, 5, 43, 43, 5, 0,
	/* Edit         */ 2, 5, 31, 6, 42, 17, 18, 41, 7, 41, 7, 30, 1, 2, 26, 11, 37, 22, 0,
	/* Filament     */ 4, 20, 26, 16, 4, 20, 26, 5, 1, 3, 20, 10, 42, 10, 42, 44, 0,
};
const uint16_t iconStart[39] = { 0, 25, 54, 89, 110, 181, 202, 247, 278, 309, 324, 347, 382, 407, 444, 473, 508, 527, 574, 639, 656, 669, 678, 687, 696, 705, 712, 725, 734, 747, 772, 789, 806, 879, 960, 991, 1016, 1037, 1056 };
// END generated icon data

static_assert(ARRAY_SIZE(iconStart) == (size_t)VectorIcon::Filament + 1, "icon table does not match VectorIcon");

const int16_t sin15[7] = { 0, 259, 500, 707, 866, 966, 1000 };		// sin(k * 15 deg) * 1000

int Sin15(int k)
{
	k %= 24;
	return (k <= 6) ? sin15[k] : (k <= 12) ? sin15[12 - k] : (k <= 18) ? -sin15[k - 12] : -sin15[24 - k];
}

// Division rounded half away from zero; b must be positive
int RoundDiv(int a, int b)
{
	return (a >= 0) ? (a + b/2) / b : -((-a + b/2) / b);
}

int ISqrt(int n)
{
	int r = 0;
	while ((r + 1) * (r + 1) <= n)
	{
		++r;
	}
	return r;
}

const size_t MaxIconPoints = 32;

class IconPen
{
public:
	IconPen(int pcx, int pcy, int psize)
		: cx(pcx), cy(pcy), size(psize), t(constrain<int>((psize + 20) / 22, 1, 3)), lo(-((t - 1) / 2)), n(0) { }

	int X(int v) const { return cx + Scale(v - 24); }
	int Y(int v) const { return cy + Scale(v - 24); }
	int Scale(int d) const { return RoundDiv(d * size, 48); }
	int Radius(int r) const { return max<int>(1, Scale(r)); }

	void Clear() { n = 0; }
	void Add(int x, int y) { if (n < MaxIconPoints) { xs[n] = (int16_t)x; ys[n] = (int16_t)y; ++n; } }
	void AddArc(int x, int y, int r, int k0, int k1)
	{
		for (int k = k0; k <= k1; ++k)
		{
			Add(x + RoundDiv(r * Sin15(k + 6), 1000), y + RoundDiv(r * Sin15(k), 1000));
		}
	}

	void Stroke(bool closed) const
	{
		for (size_t i = 0; i + 1 < n; ++i)
		{
			Segment(xs[i], ys[i], xs[i + 1], ys[i + 1]);
		}
		if (closed && n > 2)
		{
			Segment(xs[n - 1], ys[n - 1], xs[0], ys[0]);
		}
		if (t > 1)
		{
			// Square joints fill the notches between the offset lines of adjacent segments
			for (size_t i = 0; i < n; ++i)
			{
				lcd.fillRect(xs[i] + lo, ys[i] + lo, xs[i] + lo + t - 1, ys[i] + lo + t - 1);
			}
		}
	}

	// Scan-line fill of a convex polygon
	void Fill() const
	{
		int yMin = ys[0], yMax = ys[0];
		for (size_t i = 1; i < n; ++i)
		{
			yMin = min<int>(yMin, ys[i]);
			yMax = max<int>(yMax, ys[i]);
		}
		for (int y = yMin; y <= yMax; ++y)
		{
			int xl = 32767, xr = -32768;
			for (size_t i = 0; i < n; ++i)
			{
				const size_t j = (i + 1 == n) ? 0 : i + 1;
				int x1 = xs[i], y1 = ys[i], x2 = xs[j], y2 = ys[j];
				if (y < min(y1, y2) || y > max(y1, y2))
				{
					continue;
				}
				if (y1 == y2)
				{
					xl = min(xl, min(x1, x2));
					xr = max(xr, max(x1, x2));
					continue;
				}
				if (y2 < y1)
				{
					std::swap(x1, x2);
					std::swap(y1, y2);
				}
				const int x = x1 + RoundDiv((y - y1) * (x2 - x1), y2 - y1);
				xl = min(xl, x);
				xr = max(xr, x);
			}
			if (xl <= xr)
			{
				lcd.fillRect(xl, y, xr, y);
			}
		}
	}

	static void Disc(int x, int y, int r)
	{
		for (int dy = -r; dy <= r; ++dy)
		{
			const int w = ISqrt(r * r + r - dy * dy);
			lcd.fillRect(x - w, y + dy, x + w, y + dy);
		}
	}

private:
	void Segment(int x1, int y1, int x2, int y2) const
	{
		const bool flat = std::abs(x2 - x1) >= std::abs(y2 - y1);
		for (int k = lo; k < lo + t; ++k)
		{
			if (flat)
			{
				lcd.drawLine(x1, y1 + k, x2, y2 + k);
			}
			else
			{
				lcd.drawLine(x1 + k, y1, x2 + k, y2);
			}
		}
	}

	int cx, cy, size, t, lo;
	size_t n;
	int16_t xs[MaxIconPoints], ys[MaxIconPoints];
};

void DrawVectorGlyph(VectorIcon icon, int cx, int cy, int size, Colour colour)
{
	if ((size_t)icon >= ARRAY_SIZE(iconStart))
	{
		return;
	}
	lcd.setColor(colour);
	IconPen pen(cx, cy, size);
	const uint8_t *p = iconProgram + iconStart[(size_t)icon];
	for (;;)
	{
		const uint8_t op = *p++;
		switch (op)
		{
		case OpLine:
		case OpLoop:
		case OpFill:
			{
				const uint8_t count = *p++;
				pen.Clear();
				for (uint8_t i = 0; i < count; ++i, p += 2)
				{
					pen.Add(pen.X(p[0]), pen.Y(p[1]));
				}
				if (op == OpFill)
				{
					pen.Fill();
				}
				else
				{
					pen.Stroke(op == OpLoop);
				}
			}
			break;

		case OpCircle:
			pen.Clear();
			pen.AddArc(pen.X(p[0]), pen.Y(p[1]), pen.Radius(p[2]), 0, 23);
			pen.Stroke(true);
			p += 3;
			break;

		case OpDisc:
			IconPen::Disc(pen.X(p[0]), pen.Y(p[1]), pen.Radius(p[2]));
			p += 3;
			break;

		case OpRect:
		case OpFillRect:
			{
				const int x1 = pen.X(p[0]), y1 = pen.Y(p[1]), x2 = pen.X(p[2]), y2 = pen.Y(p[3]);
				const int r = min(pen.Scale(p[4]), min((x2 - x1) / 2, (y2 - y1) / 2));
				p += 5;
				if (op == OpFillRect)
				{
					if (r < 1)
					{
						lcd.fillRect(x1, y1, x2, y2);
					}
					else
					{
						lcd.fillRect(x1 + r, y1, x2 - r, y2);
						lcd.fillRect(x1, y1 + r, x2, y2 - r);
						IconPen::Disc(x1 + r, y1 + r, r);
						IconPen::Disc(x2 - r, y1 + r, r);
						IconPen::Disc(x1 + r, y2 - r, r);
						IconPen::Disc(x2 - r, y2 - r, r);
					}
				}
				else
				{
					pen.Clear();
					if (r < 2)
					{
						pen.Add(x1, y1); pen.Add(x2, y1); pen.Add(x2, y2); pen.Add(x1, y2);
					}
					else
					{
						pen.AddArc(x2 - r, y1 + r, r, 18, 24);
						pen.AddArc(x2 - r, y2 - r, r, 0, 6);
						pen.AddArc(x1 + r, y2 - r, r, 6, 12);
						pen.AddArc(x1 + r, y1 + r, r, 12, 18);
					}
					pen.Stroke(true);
				}
			}
			break;

		case OpArc:
			pen.Clear();
			pen.AddArc(pen.X(p[0]), pen.Y(p[1]), pen.Radius(p[2]), p[3], p[4]);
			pen.Stroke(false);
			p += 5;
			break;

		default:
			return;			// OpEnd
		}
	}
}
}


VectorIconButton::VectorIconButton(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, VectorIcon pi,
					 event_t e, const char * _ecv_array null pt, LcdFont pf, int param)
	: SingleButton(py, px, pw), text(pt), intPrefix(nullptr), font(pf), val(0), height(ph), iconColour(0), chipColour(0), icon(pi), printText(pt != nullptr), showIcon(true), useIntValue(false), iconChip(false), iconLeft(false)
{
	SetEvent(e, param);
}

VectorIconButton::VectorIconButton(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, VectorIcon pi,
					 event_t e, int textVal, LcdFont pf, int param)
	: SingleButton(py, px, pw), text(nullptr), intPrefix(nullptr), font(pf), val(textVal), height(ph), iconColour(0), chipColour(0), icon(pi), printText(true), showIcon(true), useIntValue(true), iconChip(false), iconLeft(false)
{
	SetEvent(e, param);
}

VectorIconButton::VectorIconButton(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, VectorIcon pi,
					 event_t e, const char * _ecv_array null pt, LcdFont pf, const char * _ecv_array param)
	: SingleButton(py, px, pw), text(pt), intPrefix(nullptr), font(pf), val(0), height(ph), iconColour(0), chipColour(0), icon(pi), printText(pt != nullptr), showIcon(true), useIntValue(false), iconChip(false), iconLeft(false)
{
	SetEvent(e, param);
}

void VectorIconButton::SetText(const char * _ecv_array null newText)
{
	if (text == newText || (text != nullptr && newText != nullptr && strcmp(text, newText) == 0))
	{
		return;
	}
	text = newText;
	useIntValue = false;
	changed = true;
}

void VectorIconButton::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (!(full || changed))
	{
		return;
	}
	DrawOutline(xOffset, yOffset);

	const bool hasText = printText && (text != nullptr || useIntValue);
	const PixelNumber textHeight = hasText ? UTFT::GetFontHeight(font) : 0;
	const int left = (int)xOffset + (int)x;
	const int top = (int)yOffset + (int)y;
	const int w = (int)width;
	const int h = (int)height;
	size_t fitLen = 0;
	bool truncated = false;
	const auto printLabel = [this, &fitLen, &truncated]() {
		if (useIntValue) lcd.printf("%s%d", (intPrefix != nullptr) ? intPrefix : "", val);
		else if (truncated) lcd.printf("%.*s..", (int)fitLen, text);
		else lcd.printf("%s", text);
	};
	// Text labels (user fan/output/macro names) longer than 'avail' are shortened with "..".
	const auto fitLabel = [this, &fitLen, &truncated](int avail) {
		lcd.setFont(font);
		if (!useIntValue && text != nullptr) { fitLen = DisplayField::FitChars(text, (PixelNumber)max(0, avail), truncated); }
	};

#if DISPLAY_X == 800
	if (iconChip && showIcon)
	{
		// Home card title: tinted state chip on the left, label left-aligned after it
		const int chipH = min(h, 24);
		const int chipW = chipH + 4;
		const int chipTop = top + (h - chipH) / 2;
		DrawModernBox(left, chipTop, left + chipW - 1, chipTop + chipH - 1, 6, chipColour, chipColour);
		DrawVectorGlyph(icon, left + chipW / 2, chipTop + chipH / 2, chipH - 8, iconColour);
		if (hasText)
		{
			lcd.setTransparentBackground(true);
			lcd.setColor(fcolour);
			fitLabel(w - chipW - 11);
			lcd.setTextPos((uint16_t)(left + chipW + 8), (uint16_t)(top + max(0, (h - (int)textHeight) / 2)), (uint16_t)(left + w - 3));
			printLabel();
			lcd.setTransparentBackground(false);
		}
		changed = false;
		return;
	}
#endif

	if (iconLeft && showIcon && hasText)
	{
		// Glyph and label side by side, centred together in the button
		const int iconSize = max(16, min(34, h - 16));
		const int gap = 12;
		fitLabel(w - iconSize - gap - 16);
		lcd.setTextPos(0, 9999, width > 6 ? width - 6 : width);
		printLabel();
		const int tw = (int)lcd.getTextX();
		const int gx = left + max(8, (w - (iconSize + gap + tw)) / 2);
		DrawVectorGlyph(icon, gx + iconSize / 2, top + h / 2, iconSize, fcolour);
		lcd.setTransparentBackground(true);
		lcd.setColor(fcolour);
		lcd.setTextPos((uint16_t)(gx + iconSize + gap), (uint16_t)(top + max(0, (h - (int)textHeight) / 2)), (uint16_t)(left + w - 3));
		printLabel();
		lcd.setTransparentBackground(false);
		changed = false;
		return;
	}

	// Use signed layout arithmetic because PixelNumber is uint16_t.
	if (showIcon && hasText && h < (int)textHeight + 34)
	{
		// Compact horizontal layout for short controls (heater/tool and home rows).
		const int iconBox = min(w / 3, h - 10);
		int iconSize = max(16, min(34, iconBox));
		if (icon == VectorIcon::ArrowUp || icon == VectorIcon::ArrowDown ||
			icon == VectorIcon::ArrowLeft || icon == VectorIcon::ArrowRight)
		{
			iconSize = min(iconSize, 24);
		}
		DrawVectorGlyph(icon, left + max(14, w / 4), top + h / 2, iconSize, fcolour);
	}
	else if (showIcon)
	{
		// Tall cards use a vertical icon + label layout. Icon-only navigation gets
		// the whole button, producing a much larger modern sidebar glyph.
		const int textReserve = hasText ? ((int)textHeight + 12) : 0;
		const int iconAreaHeight = max(18, h - textReserve);
		int iconCy = top + iconAreaHeight / 2;
		int iconSize = max(18, min(58, min(w - 16, iconAreaHeight - 10)));
		if (hasText && (icon == VectorIcon::Extrude || icon == VectorIcon::Retract))
		{
			// Motion extrusion actions get a larger but still strictly bounded glyph.
			// Keep a clear 4px gap above the label to prevent colour/font bleeding.
			const int iconBottom = h - (int)textHeight - 10;
			iconCy = top + max(12, iconBottom/2);
			iconSize = min(30, max(24, iconBottom - 2));
		}
		DrawVectorGlyph(icon, left + w / 2, iconCy, iconSize, fcolour);
	}

	if (hasText)
	{
		const bool compact = showIcon && h < (int)textHeight + 34;
		// Compact horizontal layout reserves the left 40% for the glyph; the text runs to w-3.
		const int compactTextLeft = left + (w * 40) / 100;
		fitLabel(compact ? (left + w - 3 - compactTextLeft) : (w - 5));
		lcd.setTransparentBackground(true);
		lcd.setColor(fcolour);
		lcd.setTextPos(0, 9999, width > 6 ? width - 6 : width);
		printLabel();
		const int tw = (int)lcd.getTextX();

		int tx;
		int ty;
		int rightMargin;
		if (compact)
		{
			const int textLeft = compactTextLeft;
			const int textW = max(8, left + w - 4 - textLeft);
			tx = textLeft + max(0, (textW - tw) / 2);
			ty = top + max(0, (h - (int)textHeight) / 2);
			rightMargin = left + w - 3;
		}
		else
		{
			tx = left + max(2, (w - tw) / 2);
			ty = showIcon ? (top + h - (int)textHeight - 6)
						 : (top + max(0, (h - (int)textHeight) / 2));
			rightMargin = left + w - 3;
		}
		lcd.setTextPos((uint16_t)max(0, tx), (uint16_t)max(0, ty), (uint16_t)max(0, rightMargin));
		printLabel();
		lcd.setTransparentBackground(false);
	}
	changed = false;
}

BedMapField::BedMapField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, event_t e, Colour grid, Colour dot)
	: ButtonBase(py, px, pw), height(ph), minX(0.0f), maxX(300.0f), minY(0.0f), maxY(300.0f),
	  posX(0.0f), posY(0.0f), circular(false), gridColour(grid), dotColour(dot)
{
	evt = e;
}

void BedMapField::SetBounds(float pminX, float pmaxX, float pminY, float pmaxY)
{
	if (pmaxX <= pminX + 0.01f || pmaxY <= pminY + 0.01f)
	{
		return;
	}
	if (minX != pminX || maxX != pmaxX || minY != pminY || maxY != pmaxY)
	{
		minX = pminX; maxX = pmaxX; minY = pminY; maxY = pmaxY; changed = true;
	}
}

void BedMapField::SetFrame(PixelNumber px, PixelNumber py, PixelNumber pw, PixelNumber ph, bool isCircular)
{
	if (x != px || y != py || width != pw || height != ph || circular != isCircular)
	{
		x = px;
		y = py;
		width = pw;
		height = ph;
		circular = isCircular;
		changed = true;
	}
}

void BedMapField::SetPosition(float px, float py)
{
	if (fabsf(px - posX) > 0.01f || fabsf(py - posY) > 0.01f)
	{
		posX = px; posY = py; changed = true;
	}
}

void BedMapField::CheckEvent(PixelNumber tx, PixelNumber ty, int& bestError, ButtonPress& best)
{
	if (!visible || evt == nullEvent || tx < x || tx > GetMaxX() || ty < y || ty > GetMaxY())
	{
		return;
	}
	if (circular)
	{
		const int cx = (int)x + (int)width/2;
		const int cy = (int)y + (int)height/2;
		const int dx = (int)tx - cx;
		const int dy = (int)ty - cy;
		const int r = min((int)width, (int)height)/2;
		if (dx*dx + dy*dy > r*r) { return; }
	}
	bestError = 0;
	const unsigned int lx = min<unsigned int>(65535u, (unsigned int)(tx - x));
	const unsigned int ly = min<unsigned int>(65535u, (unsigned int)(ty - y));
	best.Set(this, (lx << 16) | ly);
}

bool BedMapField::TouchToMachine(unsigned int packedTouch, float& px, float& py) const
{
	const unsigned int lx = packedTouch >> 16;
	const unsigned int ly = packedTouch & 0xFFFFu;
	if (width < 8 || height < 8 || maxX <= minX || maxY <= minY)
	{
		return false;
	}
	const float nx = constrain<float>((float)lx / (float)(width - 1), 0.0f, 1.0f);
	const float ny = constrain<float>((float)ly / (float)(height - 1), 0.0f, 1.0f);
	if (circular)
	{
		const float dx = nx - 0.5f;
		const float dy = ny - 0.5f;
		if (dx*dx + dy*dy > 0.25f) { return false; }
	}
	px = minX + nx * (maxX - minX);
	py = maxY - ny * (maxY - minY); // screen Y grows down; machine Y grows up
	return true;
}

void BedMapField::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (!(full || changed))
	{
		return;
	}
	const int x1 = xOffset + x;
	const int y1 = yOffset + y;
	const int x2 = x1 + width - 1;
	const int y2 = y1 + height - 1;
	lcd.setColor(bcolour);
	if (circular)
	{
		const int cx = (x1 + x2)/2;
		const int cy = (y1 + y2)/2;
		const int r = min(x2 - x1, y2 - y1)/2;
		lcd.fillCircle(cx, cy, r);
		lcd.setColor(borderColour);
		lcd.drawCircle(cx, cy, r);
		lcd.setColor(gridColour);
		lcd.drawLine(cx - r + 5, cy, cx + r - 5, cy);
		lcd.drawLine(cx, cy - r + 5, cx, cy + r - 5);
		const int r1 = r/3, r2 = (2*r)/3;
		if (r1 > 2) lcd.drawCircle(cx, cy, r1);
		if (r2 > r1) lcd.drawCircle(cx, cy, r2);
	}
	else
	{
		lcd.fillRoundRect(x1, y1, x2, y2);
		lcd.setColor(borderColour);
		lcd.drawRoundRect(x1, y1, x2, y2);
		lcd.setColor(gridColour);
		for (int i = 1; i < 5; ++i)
		{
			const int gx = x1 + (i * (width - 1))/5;
			const int gy = y1 + (i * (height - 1))/5;
			lcd.drawLine(gx, y1 + 6, gx, y2 - 6);
			lcd.drawLine(x1 + 6, gy, x2 - 6, gy);
		}
	}
	const float nx = constrain<float>((posX - minX)/(maxX - minX), 0.0f, 1.0f);
	const float ny = constrain<float>((posY - minY)/(maxY - minY), 0.0f, 1.0f);
	const int dotX = x1 + (int)(nx * (width - 1));
	const int dotY = y2 - (int)(ny * (height - 1));
	lcd.setColor(dotColour);
	lcd.fillCircle(dotX, dotY, 6);
	lcd.setColor(white);
	lcd.fillCircle(dotX, dotY, 2);
	changed = false;
}

ObjectMapField::ObjectMapField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, event_t e,
		Colour plate, Colour object, Colour sel, Colour selFill, Colour cur, Colour cancelled, Colour cancelledBg)
	: ButtonBase(py, px, pw), height(ph), boxes(nullptr), numBoxes(0),
	  plateMinX(0.0f), plateMaxX(300.0f), plateMinY(0.0f), plateMaxY(300.0f),
	  viewMinX(0.0f), viewMaxX(300.0f), viewMinY(0.0f), viewMaxY(300.0f),
	  selected(-1), current(-1), plateColour(plate), objectColour(object), selectedColour(sel), selectedFill(selFill),
	  currentColour(cur), cancelledColour(cancelled), cancelledFill(cancelledBg)
{
	evt = e;
}

void ObjectMapField::SetPlate(float minX, float maxX, float minY, float maxY)
{
	if (maxX > minX + 0.01f && maxY > minY + 0.01f
		&& (plateMinX != minX || plateMaxX != maxX || plateMinY != minY || plateMaxY != maxY))
	{
		plateMinX = minX; plateMaxX = maxX; plateMinY = minY; plateMaxY = maxY;
		changed = true;
	}
}

void ObjectMapField::SetView(float minX, float maxX, float minY, float maxY)
{
	if (maxX > minX + 0.01f && maxY > minY + 0.01f
		&& (viewMinX != minX || viewMaxX != maxX || viewMinY != minY || viewMaxY != maxY))
	{
		viewMinX = minX; viewMaxX = maxX; viewMinY = minY; viewMaxY = maxY;
		changed = true;
	}
}

void ObjectMapField::GetMapping(float& scale, int& ox, int& oy) const
{
	const int w = (int)width - 8, h = (int)height - 8;			// 4px inner margin
	const float vw = viewMaxX - viewMinX, vh = viewMaxY - viewMinY;
	scale = min((float)w / vw, (float)h / vh);
	ox = 4 + (int)(((float)w - vw * scale) / 2);
	oy = 4 + (int)(((float)h - vh * scale) / 2);
}

void ObjectMapField::CheckEvent(PixelNumber tx, PixelNumber ty, int& bestError, ButtonPress& best)
{
	if (!visible || evt == nullEvent || boxes == nullptr || tx < x || tx > GetMaxX() || ty < y || ty > GetMaxY())
	{
		return;
	}
	float scale;
	int ox, oy;
	GetMapping(scale, ox, oy);
	const float mx = viewMinX + (float)((int)tx - (int)x - ox) / scale;
	const float my = viewMaxY - (float)((int)ty - (int)y - oy) / scale;
	const float reach = 14.0f / scale;							// finger tolerance in mm

	// An object under the finger beats a nearby one; among those the smaller one wins,
	// so a small part next to or inside a large one can still be picked.
	int found = -1;
	float bestScore = 0.0f;
	for (size_t i = 0; i < numBoxes; ++i)
	{
		const ObjectBox& b = boxes[i];
		if (!b.valid)
		{
			continue;
		}
		const float dx = (mx < b.xMin) ? b.xMin - mx : (mx > b.xMax) ? mx - b.xMax : 0.0f;
		const float dy = (my < b.yMin) ? b.yMin - my : (my > b.yMax) ? my - b.yMax : 0.0f;
		const float dist = max(dx, dy);
		if (dist > reach)
		{
			continue;
		}
		const float score = dist * 1.0e7f + (b.xMax - b.xMin) * (b.yMax - b.yMin);
		if (found < 0 || score < bestScore)
		{
			found = (int)i;
			bestScore = score;
		}
	}
	if (found >= 0)
	{
		bestError = 0;
		best.Set(this, (unsigned int)found);
	}
}

void ObjectMapField::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (!(full || changed))
	{
		return;
	}
	const int fx1 = (int)xOffset + (int)x, fy1 = (int)yOffset + (int)y;
	const int fx2 = fx1 + (int)width - 1, fy2 = fy1 + (int)height - 1;
	lcd.setColor(bcolour);
	lcd.fillRect(fx1, fy1, fx2, fy2);

	float scale;
	int ox, oy;
	GetMapping(scale, ox, oy);
	const auto toX = [&](float v) { return fx1 + ox + (int)((v - viewMinX) * scale); };
	const auto toY = [&](float v) { return fy1 + oy + (int)((viewMaxY - v) * scale); };
	const auto clip = [&](int& x1, int& y1, int& x2, int& y2) -> bool
	{
		if (x2 < fx1 || x1 > fx2 || y2 < fy1 || y1 > fy2)
		{
			return false;
		}
		x1 = max(x1, fx1); y1 = max(y1, fy1); x2 = min(x2, fx2); y2 = min(y2, fy2);
		return true;
	};

	// Plate with a grid; the grid step grows with the view so lines stay at least ~30px apart
	int px1 = toX(plateMinX), py1 = toY(plateMaxY), px2 = toX(plateMaxX), py2 = toY(plateMinY);
	if (clip(px1, py1, px2, py2))
	{
		lcd.setColor(plateColour);
		lcd.fillRect(px1, py1, px2, py2);
		lcd.setColor(borderColour);
		const float step = (scale * 10.0f >= 30.0f) ? 10.0f : (scale * 50.0f >= 30.0f) ? 50.0f : 100.0f;
		for (float g = ceilf(plateMinX / step) * step; g < plateMaxX; g += step)
		{
			const int sx = toX(g);
			if (sx > px1 && sx < px2) { lcd.drawLine(sx, py1 + 1, sx, py2 - 1); }
		}
		for (float g = ceilf(plateMinY / step) * step; g < plateMaxY; g += step)
		{
			const int sy = toY(g);
			if (sy > py1 && sy < py2) { lcd.drawLine(px1 + 1, sy, px2 - 1, sy); }
		}
		lcd.drawRect(px1, py1, px2, py2);
	}

	// Plain objects first, then the printing and selected ones so their outlines stay on top
	for (int pass = 0; pass < 2 && boxes != nullptr; ++pass)
	{
		for (size_t i = 0; i < numBoxes; ++i)
		{
			const ObjectBox& b = boxes[i];
			const bool isSelected = ((int)i == selected), isCurrent = ((int)i == current);
			if (!b.valid || (isSelected || isCurrent) != (pass == 1))
			{
				continue;
			}
			int x1 = toX(b.xMin), y1 = toY(b.yMax), x2 = toX(b.xMax), y2 = toY(b.yMin);
			if (x2 - x1 < 5) { const int c = (x1 + x2)/2; x1 = c - 2; x2 = c + 2; }		// keep tiny parts visible
			if (y2 - y1 < 5) { const int c = (y1 + y2)/2; y1 = c - 2; y2 = c + 2; }
			if (!clip(x1, y1, x2, y2))
			{
				continue;
			}
			const Colour fill = b.cancelled ? cancelledFill : isSelected ? selectedFill : objectColour;
			const Colour edge = isSelected ? selectedColour : b.cancelled ? cancelledColour : isCurrent ? currentColour : fcolour;
			lcd.setColor(fill);
			lcd.fillRect(x1, y1, x2, y2);
			lcd.setColor(edge);
			lcd.drawRect(x1, y1, x2, y2);
			if ((isSelected || isCurrent) && x2 - x1 > 6 && y2 - y1 > 6)
			{
				lcd.drawRect(x1 + 1, y1 + 1, x2 - 1, y2 - 1);
			}
			if (b.cancelled)
			{
				lcd.setColor(cancelledColour);
				lcd.drawLine(x1, y1, x2, y2);
				lcd.drawLine(x2, y1, x1, y2);
			}
			else if (x2 - x1 >= 30 && y2 - y1 >= 25)
			{
				// Object number (the M486 P index) when there is room for it
				lcd.setTransparentBackground(true);
				lcd.setFont(defaultFont);
				lcd.setColor(fcolour);
				lcd.setTextPos(0, 9999, (uint16_t)(x2 - x1));
				lcd.printf("%u", (unsigned int)i);
				const int tw = (int)lcd.getTextX();
				lcd.setTextPos((uint16_t)((x1 + x2 - tw)/2), (uint16_t)((y1 + y2)/2 - 10), (uint16_t)x2);
				lcd.printf("%u", (unsigned int)i);
				lcd.setTransparentBackground(false);
			}
		}
	}
	changed = false;
}

/*static*/ LcdFont ButtonWithText::font;

PixelNumber ButtonWithText::GetHeight() const
{
	PixelNumber ret = (UTFT::GetFontHeight(font) + 2) * textRows - 2;	// height of the text
	ret += 2 * textMargin + 2;											// add the border height
	return customHeight != 0 ? customHeight : ret;
}

void ButtonWithText::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (full || changed)
	{
		DrawOutline(xOffset, yOffset);
		lcd.setTransparentBackground(true);
		lcd.setColor(fcolour);
		lcd.setFont(font);
		unsigned int rowsLeft = textRows;
		size_t offset = 0;
		const PixelNumber naturalHeight = ((UTFT::GetFontHeight(font) + 2) * textRows - 2) + 2 * textMargin + 2;
		const PixelNumber extraY = (GetHeight() > naturalHeight) ? (GetHeight() - naturalHeight)/2 : 0;
		PixelNumber rowY = y + yOffset + textMargin + 1 + extraY;
		do
		{
			lcd.setTextPos(0, 9999, width - 6);
			PrintText(offset);							// dummy print to get text width
			PixelNumber spare = width - 6 - lcd.getTextX();
			lcd.setTextPos(x + xOffset + 3 + spare/2, rowY, x + xOffset + width - 3);	// text is always centre-aligned
			offset += PrintText(offset) + 1;
			rowY += UTFT::GetFontHeight(font) + 2;
		} while (--rowsLeft != 0);
		lcd.setTransparentBackground(false);
		changed = false;
	}
}

CharButton::CharButton(PixelNumber py, PixelNumber px, PixelNumber pw, char pc, event_t e)
	: ButtonWithText(py, px, pw)
{
	SetEvent(e, (int)pc);
}

size_t CharButton::PrintText(size_t offset) const
{
	UNUSED(offset);
	return lcd.write((char)GetIParam(0));
}

TextButton::TextButton(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array null pt, event_t e, int param)
	: ButtonWithText(py, px, pw), text(pt)
{
	SetTextRows(pt);
	SetEvent(e, param);
}

TextButton::TextButton(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array null pt, event_t e, const char * _ecv_array param)
	: ButtonWithText(py, px, pw), text(pt)
{
	SetEvent(e, param);
}

size_t TextButton::PrintText(size_t offset) const
{
	if (text != nullptr)
	{
		return lcd.printf("%s", text + offset);
	}
	return 0;
}

TextButtonWithLabel::TextButtonWithLabel(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array null pt, event_t e, int param, const char* _ecv_array null label)
	: TextButton(py - 2, px, pw, pt, e, param), label(label)
{
}

TextButtonWithLabel::TextButtonWithLabel(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array null pt, event_t e, const char * _ecv_array param, const char* _ecv_array null label)
	: TextButton(py - 2, px, pw, pt, e, param), label(label)
{
}

size_t TextButtonWithLabel::PrintText(size_t offset) const
{
	size_t w = 0;
	if (label != nullptr)
	{
		w += lcd.printf("%s", label);
	}
	w += TextButton::PrintText(offset);
	return w;
}

IconButton::IconButton(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, int param)
	: SingleButton(py, px, pw), icon(ic)
{
	SetEvent(e, param);
}

IconButton::IconButton(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, const char * _ecv_array param)
: SingleButton(py, px, pw), icon(ic)
{
	SetEvent(e, param);
}

void IconButton::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (full || changed)
	{
		DrawOutline(xOffset, yOffset);
		const uint16_t sx = GetIconWidth(icon), sy = GetIconHeight(icon);
		lcd.setTransparentBackground(true);
		const PixelNumber iconY = yOffset + y + ((GetHeight() > sy) ? (GetHeight() - sy)/2 : 0);
		lcd.drawBitmap4(xOffset + x + (width - sx)/2, iconY, sx, sy, GetIconData(icon), defaultIconPalette);
		lcd.setTransparentBackground(false);
		changed = false;
	}
}

IconButtonWithText::IconButtonWithText(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, const char * text, int param)
	: IconButton(py, px, pw, ic, e, param), font(DisplayField::defaultFont), text(text), val(0), printText(true), drawIcon(true)
{
}

IconButtonWithText::IconButtonWithText(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, const char * text, const char * _ecv_array param)
	: IconButton(py, px, pw, ic, e, param), font(DisplayField::defaultFont), text(text), val(0), printText(true), drawIcon(true)
{
}

IconButtonWithText::IconButtonWithText(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, int textVal, int param)
	: IconButton(py, px, pw, ic, e, param), font(DisplayField::defaultFont), text(nullptr), val(textVal), printText(true), drawIcon(true)
{
}

IconButtonWithText::IconButtonWithText(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, int textVal, const char * _ecv_array param)
	: IconButton(py, px, pw, ic, e, param), font(DisplayField::defaultFont), text(nullptr), val(textVal), printText(true), drawIcon(true)
{
}

size_t IconButtonWithText::PrintText() const
{
	size_t ret = 0;
	if (!printText)
	{
		return ret;
	}
	if (text != nullptr)
	{
		ret += lcd.printf("%s", text);
	}
	else {
		ret += lcd.printf("%d", val);
	}
	return ret;
}

void IconButtonWithText::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (full || changed)
	{
		DrawOutline(xOffset, yOffset);
		const uint16_t	sx = GetIconWidth(icon),
						sy = drawIcon ? GetIconHeight(icon) : 0;

		lcd.setFont(font);
		lcd.setTextPos(0, 9999, width - 6);
		PrintText();							// dummy print to get text width
		const PixelNumber textWidth = lcd.getTextX() + 6;	// add three pixels on each side

		// Print the icon
		lcd.setTransparentBackground(true);
		const PixelNumber iconXOffset = xOffset + x + (width - (sx+textWidth))/2;
		if (drawIcon)
		{
			lcd.drawBitmap4(iconXOffset, yOffset + y + iconMargin + 1, sx, sy, GetIconData(icon), defaultIconPalette);
		}

		// Print the text
		const PixelNumber textX = iconXOffset + sx + 3;
		const PixelNumber rowY = y + yOffset + textMargin + 1;
		lcd.setTextPos(textX, rowY, textX + textWidth);
		lcd.setColor(fcolour);
		PrintText();
		lcd.setTransparentBackground(false);

		changed = false;
	}
}

size_t IntegerButton::PrintText(size_t offset) const
{
	UNUSED(offset);
	size_t ret = 0;
	if (label != nullptr)
	{
		ret += lcd.printf("%s", label);
	}
	ret += lcd.printf("%d", val);
	if (units != nullptr)
	{
		ret += lcd.printf("%s", units);
	}
	return ret;
}

void CompactPercentButton::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (!(full || changed))
	{
		return;
	}
	DrawOutline(xOffset, yOffset);
	lcd.setTransparentBackground(true);
	lcd.setColor(fcolour);
	lcd.setFont(font);

	const PixelNumber left = xOffset + x;
	const PixelNumber top = yOffset + y + 2;
	const PixelNumber right = left + width - 1;

	lcd.setTextPos(0, 9999, width);
	lcd.printf("%d%%", val);
	const PixelNumber valueWidth = lcd.getTextX();
	const PixelNumber valueX = (valueWidth + 2 < width) ? right - valueWidth - 1 : left + 2;

	if (useIcon)
	{
		DrawVectorGlyph(icon, left + 14, top + (UTFT::GetFontHeight(font) / 2), 14, fcolour);
	}
	else if (prefix != nullptr && valueX > left + 8)
	{
		// The name must end 6 px before the value, else "Part cooling fan" runs into "100%".
		const PixelNumber nameRight = valueX - 6;
		bool truncated;
		const size_t n = DisplayField::FitChars(prefix, nameRight - (left + 2), truncated);
		lcd.setTextPos(left + 2, top, nameRight);
		if (truncated) { lcd.printf("%.*s..", (int)n, prefix); } else { lcd.printf("%s", prefix); }
	}

	lcd.setTextPos(valueX, top, right - 1);
	lcd.printf("%d%%", val);
	lcd.setTransparentBackground(false);
	changed = false;
}


// Print s between x1 and x2 (shortened with ".." if needed), optionally centred
static void PrintFittedText(const char * _ecv_array s, int x1, int x2, int y, bool centre)
{
	bool truncated;
	const size_t n = DisplayField::FitChars(s, (PixelNumber)max(0, x2 - x1), truncated);
	int tx = x1;
	if (centre)
	{
		lcd.setTextPos(0, 9999, (PixelNumber)max(1, x2 - x1));
		if (truncated) { lcd.printf("%.*s..", (int)n, s); } else { lcd.printf("%s", s); }
		tx = x1 + max(0, (x2 - x1 - (int)lcd.getTextX()) / 2);
	}
	lcd.setTextPos((PixelNumber)tx, (PixelNumber)y, (PixelNumber)x2);
	if (truncated) { lcd.printf("%.*s..", (int)n, s); } else { lcd.printf("%s", s); }
}

void QuickTileButton::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (!(full || changed))
	{
		return;
	}
	DrawOutline(xOffset, yOffset);
	const int left = (int)xOffset + (int)x;
	const int top = (int)yOffset + (int)y;
	const int w = (int)width;
	const int h = (int)height;
	lcd.setTransparentBackground(true);
	lcd.setColor(fcolour);
	lcd.setFont(labelFont);

	switch (mode)
	{
	case Percent:
		DrawVectorGlyph(icon, left + 20, top + 20, 22, fcolour);
		if (label != nullptr)
		{
			PrintFittedText(label, left + 38, left + w - 8, top + 10, false);
		}
		lcd.setFont(valueFont);
		lcd.setTextPos(0, 9999, (PixelNumber)w);
		lcd.printf("%d%%", val);
		{
			const int tw = (int)lcd.getTextX();
			lcd.setTextPos((PixelNumber)(left + max(4, (w - tw) / 2)), (PixelNumber)(top + h - (int)UTFT::GetFontHeight(valueFont) - 8), (PixelNumber)(left + w - 4));
		}
		lcd.printf("%d%%", val);
		break;

	case Action:
		DrawVectorGlyph(icon, left + w / 2, top + (h - (int)UTFT::GetFontHeight(labelFont) - 8) / 2, 30, fcolour);
		if (label != nullptr)
		{
			PrintFittedText(label, left + 6, left + w - 6, top + h - (int)UTFT::GetFontHeight(labelFont) - 8, true);
		}
		break;

	default:
		DrawVectorGlyph(VectorIcon::Plus, left + w / 2, top + h / 2, 28, fcolour);
		break;
	}
	lcd.setTransparentBackground(false);
	changed = false;
}

FilamentPageField::FilamentPageField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, PixelNumber pRowWidth,
									 event_t e, Colour pPageBack, Colour pAccent)
	: ButtonBase(py, px, pw), height(ph), rowWidth(pRowWidth), numRows(0), numNames(0), selected(0), loaded(-1),
	  pageBack(pPageBack), accent(pAccent)
{
	for (size_t i = 0; i < MaxRows; ++i) { rowLoaded[i] = ""; rowTool[i] = 0; }
	for (size_t i = 0; i < MaxNames; ++i) { names[i] = ""; }
	evt = e;
}

void FilamentPageField::RowBox(size_t i, int& bx, int& by, int& bw, int& bh) const
{
	bx = 0;
	by = (int)i * Pitch();
	bw = (int)rowWidth;
	bh = Pitch() - 5;
}

// Two columns of names to the right of the tool rows
void FilamentPageField::NameBox(size_t i, int& bx, int& by, int& bw, int& bh) const
{
	const int left = (int)rowWidth + 16;
	const int colWidth = ((int)width - left - 8) / 2;
	bx = left + (int)(i % 2) * (colWidth + 8);
	by = (int)(i / 2) * Pitch();
	bw = colWidth;
	bh = Pitch() - 5;
}

void FilamentPageField::CheckEvent(PixelNumber tx, PixelNumber ty, int& bestError, ButtonPress& best)
{
	if (!visible || evt == nullEvent || tx < x || tx > GetMaxX() || ty < y || ty > GetMaxY())
	{
		return;
	}
	const int lx = (int)tx - (int)x;
	const int ly = (int)ty - (int)y;
	int bx, by, bw, bh;
	for (size_t i = 0; i < numRows; ++i)
	{
		RowBox(i, bx, by, bw, bh);
		if (lx >= bx && lx < bx + bw && ly >= by && ly < by + bh)
		{
			bestError = 0;
			best.Set(this, (int)i);
			return;
		}
	}
	for (size_t i = 0; i < numNames; ++i)
	{
		NameBox(i, bx, by, bw, bh);
		if (lx >= bx && lx < bx + bw && ly >= by && ly < by + bh)
		{
			bestError = 0;
			best.Set(this, FilamentBase + (int)i);
			return;
		}
	}
}

void FilamentPageField::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (!(full || changed))
	{
		return;
	}
	const int left = (int)xOffset + (int)x;
	const int top = (int)yOffset + (int)y;
	lcd.setColor(pageBack);
	lcd.fillRect(left, top, left + (int)width - 1, top + (int)height - 1);
	lcd.setFont(defaultFont);
	lcd.setTransparentBackground(true);
	const int textY = (Pitch() - 5 - (int)UTFT::GetFontHeight(defaultFont)) / 2;
	int bx, by, bw, bh;

	for (size_t i = 0; i < numRows; ++i)
	{
		RowBox(i, bx, by, bw, bh);
		const bool isSelected = (i == selected);
		DrawModernBox(left + bx, top + by, left + bx + bw - 1, top + by + bh - 1, 8,
					  isSelected ? pressedBackColour : bcolour, isSelected ? accent : bcolour);
		DrawVectorGlyph(VectorIcon::Filament, left + bx + 22, top + by + bh / 2, 24, isSelected ? accent : fcolour);
		lcd.setColor(fcolour);
		lcd.setTextPos((PixelNumber)(left + bx + 44), (PixelNumber)(top + by + textY), (PixelNumber)(left + bx + 80));
		lcd.printf("T%d:", (int)rowTool[i]);
		PrintFittedText((rowLoaded[i][0] != 0) ? rowLoaded[i] : "no filament",
						left + bx + 84, left + bx + bw - 8, top + by + textY, false);
	}
	for (size_t i = 0; i < numNames; ++i)
	{
		NameBox(i, bx, by, bw, bh);
		const bool isLoaded = ((int)i == loaded);
		DrawModernBox(left + bx, top + by, left + bx + bw - 1, top + by + bh - 1, 8,
					  isLoaded ? pressedBackColour : bcolour, isLoaded ? accent : bcolour);
		lcd.setColor(fcolour);
		PrintFittedText(names[i], left + bx + 6, left + bx + bw - 6, top + by + textY, true);
	}
	lcd.setTransparentBackground(false);
	changed = false;
}

// ---------------------------------------------------------------- bed mesh view

// Five-stop scale: blue (low), cyan, green (zero), yellow, red (high)
Colour MeshViewField::HeightColour(float t, bool& dark)
{
	static const uint8_t stops[5][3] = { { 40, 90, 235 }, { 0, 185, 225 }, { 60, 200, 90 }, { 240, 205, 45 }, { 225, 55, 45 } };
	t = (t < -1.0f) ? -1.0f : (t > 1.0f) ? 1.0f : t;
	const float pos = (t + 1.0f) * 2.0f;
	const int i = min<int>((int)pos, 3);
	const float f = pos - (float)i;
	uint8_t rgb[3];
	for (size_t k = 0; k < 3; ++k)
	{
		rgb[k] = (uint8_t)((float)stops[i][k] + ((float)stops[i + 1][k] - (float)stops[i][k]) * f);
	}
	dark = (rgb[0] * 3 + rgb[1] * 6 + rgb[2]) < 1100;		// white text on these, black on the rest
	return UTFT::fromRGB(rgb[0], rgb[1], rgb[2]);
}

static Colour HalfBright(Colour c)
{
	return (Colour)((c >> 1) & 0x7BEF);					// halves each RGB565 channel
}

// Fill a quadrilateral one scan line at a time, clipped to a rectangle
static void FillQuad(const int xs[4], const int ys[4], int clipX1, int clipY1, int clipX2, int clipY2)
{
	int yMin = ys[0], yMax = ys[0];
	for (size_t i = 1; i < 4; ++i) { yMin = min(yMin, ys[i]); yMax = max(yMax, ys[i]); }
	yMin = max(yMin, clipY1);
	yMax = min(yMax, clipY2);
	for (int yy = yMin; yy <= yMax; ++yy)
	{
		int xl = 32767, xr = -32768;
		for (size_t i = 0; i < 4; ++i)
		{
			const size_t j = (i + 1) & 3;
			const int y1 = ys[i], y2 = ys[j];
			if (yy < min(y1, y2) || yy > max(y1, y2)) { continue; }
			const int xx = (y1 == y2) ? xs[i] : xs[i] + ((xs[j] - xs[i]) * (yy - y1)) / (y2 - y1);
			xl = min(xl, (y1 == y2) ? min(xs[i], xs[j]) : xx);
			xr = max(xr, (y1 == y2) ? max(xs[i], xs[j]) : xx);
		}
		xl = max(xl, clipX1);
		xr = min(xr, clipX2);
		if (xl <= xr) { lcd.fillRect(xl, yy, xr, yy); }
	}
}

MeshViewField::MeshViewField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, event_t e, bool pCompact,
							 Colour pPageBack, Colour pMapBack, Colour pAccent)
	: ButtonBase(py, px, pw), height(ph), mesh(nullptr), status(""), selected(-1), drawnSelected(-1), drawnKey(0), rotation(0),
	  compact(pCompact), view3d(false), selectionOnly(false), pageBack(pPageBack), mapBack(pMapBack), accent(pAccent)
{
	evt = e;
}

// FNV-1a over everything the view shows of the mesh, so an unchanged reload causes no redraw
uint32_t MeshViewField::MeshKey() const
{
	uint32_t h = 2166136261u;
	auto add = [&h](const void *p, size_t n)
	{
		const uint8_t *b = (const uint8_t *)p;
		for (size_t i = 0; i < n; ++i) { h = (h ^ b[i]) * 16777619u; }
	};
	if (mesh != nullptr && mesh->valid)
	{
		add(&mesh->cols, sizeof(mesh->cols));
		add(&mesh->rows, sizeof(mesh->rows));
		add(mesh->z, (size_t)mesh->cols * mesh->rows);
		const float values[9] = { mesh->x0, mesh->y0, mesh->dx, mesh->dy, mesh->step, mesh->lowest, mesh->highest, mesh->mean, mesh->deviation };
		add(values, sizeof(values));
		add(&mesh->probed, sizeof(mesh->probed));
	}
	if (status != nullptr) { add(status, strlen(status)); }
	return h;
}

// Cell grid inside an mw x mh area, keeping the proportions of the probed area
void MeshViewField::MapScale(int mw, int mh, int& ox, int& oy, int& gw, int& gh) const
{
	const float w = (float)mesh->cols * mesh->dx, h = (float)mesh->rows * mesh->dy;
	const float scale = min((float)mw / w, (float)mh / h);
	gw = max((int)mesh->cols, (int)(w * scale));
	gh = max((int)mesh->rows, (int)(h * scale));
	ox = (mw - gw) / 2;
	oy = (mh - gh) / 2;
}

// Buttons in a 2 x 2 block at the bottom of the side panel
void MeshViewField::ButtonBox(unsigned int i, int& bx, int& by, int& bw, int& bh) const
{
	bw = (220 - 8) / 2;
	bh = 54;
	bx = MapWidth() + 12 + (int)(i % 2) * (bw + 8);
	by = (int)height - 2 * bh - 8 + (int)(i / 2) * (bh + 8);
}

// Quarter turns of a view from 45 degrees above a bed corner
static const int8_t meshRotSin[4] = { 1, 1, -1, -1 };
static const int8_t meshRotCos[4] = { 1, -1, -1, 1 };

void MeshViewField::Project(float u, float v, float h, int cx, int cy, float s, float zs, int& sx, int& sy) const
{
	const float k = 0.7071f;
	const float sn = meshRotSin[rotation] * k, cs = meshRotCos[rotation] * k;
	const float across = u * cs - v * sn;
	const float depth = u * sn + v * cs;					// far side is higher on the screen
	sx = cx + (int)(across * s);
	sy = cy - (int)(depth * s * 0.5f) - (int)(h * zs);
}

// Draws every cell, or with onlyA set just the cells onlyA and onlyB (to move the selection)
void MeshViewField::DrawTop(int left, int top, int mw, int mh, int onlyA, int onlyB) const
{
	int ox, oy, gw, gh;
	MapScale(mw, mh, ox, oy, gw, gh);
	const size_t cols = mesh->cols, rows = mesh->rows;
	const float range = max(max(-mesh->lowest, mesh->highest), 0.02f);
	const int fontHeight = (int)UTFT::GetFontHeight(defaultFont);
	const int gap = (gw / (int)cols >= 8) ? 1 : 0;
	for (size_t r = 0; r < rows; ++r)
	{
		for (size_t c = 0; c < cols; ++c)
		{
			const int index = (int)(r * cols + c);
			if (onlyA != -2 && index != onlyA && index != onlyB) { continue; }
			const int x1 = left + ox + ((int)c * gw) / (int)cols;
			const int x2 = left + ox + ((int)(c + 1) * gw) / (int)cols - 1 - gap;
			const int y1 = top + oy + ((int)(rows - 1 - r) * gh) / (int)rows;		// +Y is up
			const int y2 = top + oy + ((int)(rows - r) * gh) / (int)rows - 1 - gap;
			const bool probed = mesh->Probed(c, r);
			bool dark = true;
			lcd.setColor(probed ? HeightColour(mesh->Height(c, r) / range, dark) : pressedBackColour);
			lcd.fillRect(x1, y1, x2, y2);
			if (compact) { continue; }
			if (index == selected)
			{
				lcd.setColor(white);
				lcd.drawRect(x1, y1, x2, y2);
				lcd.drawRect(x1 + 1, y1 + 1, x2 - 1, y2 - 1);
			}
			if (probed && x2 - x1 >= 48 && y2 - y1 >= fontHeight + 2)
			{
				const bool threeDecimals = (x2 - x1 >= 66);
				const char * const fmt = threeDecimals ? "%.3f" : "%.2f";
				float z = mesh->Height(c, r);
				if (z < 0.0f && z > (threeDecimals ? -0.0005f : -0.005f)) { z = 0.0f; }		// no "-0.00"
				lcd.setColor(dark ? white : black);
				lcd.setTextPos(0, 9999, 999);
				lcd.printf(fmt, (double)z);
				const int textWidth = (int)lcd.getTextX();
				lcd.setTextPos((PixelNumber)(x1 + max(0, (x2 - x1 + 1 - textWidth) / 2)),
							   (PixelNumber)(y1 + (y2 - y1 + 1 - fontHeight) / 2), (PixelNumber)x2);
				lcd.printf(fmt, (double)z);
			}
		}
	}
}

void MeshViewField::Draw3D(int left, int top, int mw, int mh) const
{
	const size_t cols = mesh->cols, rows = mesh->rows;
	const float w = (float)(cols - 1) * mesh->dx, h = (float)(rows - 1) * mesh->dy;
	const float side = max(max(w, h), 1.0f);
	const float s = min((float)mw / 1.5f, (float)mh / 1.1f);
	const float range = max(max(-mesh->lowest, mesh->highest), 0.02f);
	const float zs = (float)mh * 0.17f / range;
	const int cx = left + mw / 2, cy = top + mh / 2 + mh / 20;
	const int clipX2 = left + mw - 1, clipY2 = top + mh - 1;

	auto point = [&](size_t c, size_t r, int& sx, int& sy)
	{
		const float z = mesh->Probed(c, r) ? mesh->Height(c, r) : 0.0f;
		Project(((float)c * mesh->dx - w * 0.5f) / side, ((float)r * mesh->dy - h * 0.5f) / side, z, cx, cy, s, zs, sx, sy);
	};
	auto inside = [&](int px, int py) { return px >= left && px <= clipX2 && py >= top && py <= clipY2; };

	// Far quads first, so nearer ones paint over them
	const int sc = meshRotSin[rotation], sr = meshRotCos[rotation];
	const int maxC = (int)cols - 2, maxR = (int)rows - 2;
	const int kMin = min(0, sc * maxC) + min(0, sr * maxR), kMax = max(0, sc * maxC) + max(0, sr * maxR);
	for (int k = kMax; k >= kMin; --k)
	{
		for (int c = 0; c <= maxC; ++c)
		{
			const int r = sr * (k - sc * c);
			if (r < 0 || r > maxR) { continue; }
			int xs[4], ys[4];
			point(c, r, xs[0], ys[0]);
			point(c + 1, r, xs[1], ys[1]);
			point(c + 1, r + 1, xs[2], ys[2]);
			point(c, r + 1, xs[3], ys[3]);
			float sum = 0.0f;
			unsigned int n = 0;
			for (size_t i = 0; i < 4; ++i)
			{
				const size_t pc = c + ((i == 1 || i == 2) ? 1 : 0), pr = r + ((i >= 2) ? 1 : 0);
				if (mesh->Probed(pc, pr)) { sum += mesh->Height(pc, pr); ++n; }
			}
			bool dark;
			const Colour fill = (n != 0) ? HeightColour(sum / (float)n / range, dark) : pressedBackColour;
			lcd.setColor(fill);
			FillQuad(xs, ys, left, top, clipX2, clipY2);
			lcd.setColor(HalfBright(fill));
			for (size_t i = 0; i < 4; ++i)
			{
				const size_t j = (i + 1) & 3;
				if (inside(xs[i], ys[i]) && inside(xs[j], ys[j])) { lcd.drawLine(xs[i], ys[i], xs[j], ys[j]); }
			}
		}
	}

	// Axis letters just beyond the +X and +Y corners, kept inside the map, and the selected point
	int px, py, ex, ey;
	lcd.setColor(fcolour);
	point(0, 0, px, py);
	for (unsigned int axis = 0; axis < 2; ++axis)
	{
		if (axis == 0) { point(cols - 1, 0, ex, ey); } else { point(0, rows - 1, ex, ey); }
		ex = constrain<int>(ex + (ex - px) / 10, left, clipX2 - 16);
		ey = constrain<int>(ey + (ey - py) / 10, top, clipY2 - 22);
		lcd.setTextPos((PixelNumber)ex, (PixelNumber)ey, (PixelNumber)(ex + 20));
		lcd.printf((axis == 0) ? "X" : "Y");
	}
	if (selected >= 0 && selected < (int)(cols * rows))
	{
		point((size_t)selected % cols, (size_t)selected / cols, px, py);
		if (inside(px, py))
		{
			lcd.setColor(white);
			lcd.fillCircle(px, py, 5);
			lcd.setColor(black);
			lcd.fillCircle(px, py, 2);
		}
	}
}

// Two text lines below the statistics: the selected point, or a hint
int MeshViewField::SelectionTop(int top) const
{
	return top + 4 + 6 * ((int)UTFT::GetFontHeight(defaultFont) + 6) + 4;
}

void MeshViewField::DrawSelection(int left, int top, bool clear) const
{
	const int sx = left + MapWidth() + 12;
	const int sw = 220;
	const int lineHeight = (int)UTFT::GetFontHeight(defaultFont) + 6;
	int ty = SelectionTop(top);
	if (clear)
	{
		lcd.setColor(pageBack);
		lcd.fillRect(sx, ty, sx + sw, ty + 2 * lineHeight - 1);
	}
	const bool have = mesh != nullptr && mesh->valid;
	lcd.setColor(fcolour);
	lcd.setTextPos((PixelNumber)sx, (PixelNumber)ty, (PixelNumber)(sx + sw));
	if (have && !view3d && selected >= 0 && selected < (int)(mesh->cols * mesh->rows))
	{
		const size_t c = (size_t)selected % mesh->cols, r = (size_t)selected / mesh->cols;
		lcd.printf("X %.1f  Y %.1f", (double)(mesh->x0 + (float)c * mesh->dx), (double)(mesh->y0 + (float)r * mesh->dy));
		ty += lineHeight;
		lcd.setTextPos((PixelNumber)sx, (PixelNumber)ty, (PixelNumber)(sx + sw));
		if (mesh->Probed(c, r)) { lcd.printf("Z %+.3f mm", (double)mesh->Height(c, r)); } else { lcd.printf("Not probed"); }
	}
	else if (have)
	{
		lcd.setColor(borderColour);
		lcd.printf(view3d ? "Tap to turn" : "Tap a cell");
	}
}

void MeshViewField::DrawSide(int left, int top) const
{
	const int sx = left + MapWidth() + 12;
	const int sw = 220;
	const int lineHeight = (int)UTFT::GetFontHeight(defaultFont) + 6;
	int ty = top + 4;

	auto row = [&](const char * _ecv_array label, const char * _ecv_array fmt, float value)
	{
		lcd.setColor(borderColour);
		lcd.setTextPos((PixelNumber)sx, (PixelNumber)ty, (PixelNumber)(sx + 100));
		lcd.printf("%s", label);
		lcd.setColor(fcolour);
		lcd.setTextPos(0, 9999, 999);
		lcd.printf(fmt, (double)value);
		const int textWidth = (int)lcd.getTextX();
		lcd.setTextPos((PixelNumber)(sx + sw - textWidth), (PixelNumber)ty, (PixelNumber)(sx + sw));
		lcd.printf(fmt, (double)value);
		ty += lineHeight;
	};

	const bool have = mesh != nullptr && mesh->valid;
	if (have)
	{
		row("Highest", "%+.3f mm", mesh->highest);
		row("Lowest", "%+.3f mm", mesh->lowest);
		row("Range", "%.3f mm", mesh->highest - mesh->lowest);
		row("Mean", "%+.3f mm", mesh->mean);
		row("Deviation", "%.3f mm", mesh->deviation);
		row("Points", "%.0f", (float)mesh->probed);
	}
	else
	{
		ty += 6 * lineHeight;
	}

	// Selected point, or a hint
	DrawSelection(left, top, false);
	ty = SelectionTop(top) + 2 * lineHeight + 6;

	// Colour scale, symmetric around zero
	if (have)
	{
		const float range = max(max(-mesh->lowest, mesh->highest), 0.02f);
		for (int i = 0; i < sw; ++i)
		{
			bool dark;
			lcd.setColor(HeightColour((float)(2 * i - sw) / (float)sw, dark));
			lcd.fillRect(sx + i, ty, sx + i, ty + 11);
		}
		ty += 16;
		lcd.setColor(fcolour);
		lcd.setTextPos((PixelNumber)sx, (PixelNumber)ty, (PixelNumber)(sx + 90));
		lcd.printf("%.2f", (double)-range);
		lcd.setTextPos((PixelNumber)(sx + sw / 2 - 4), (PixelNumber)ty, (PixelNumber)(sx + sw / 2 + 20));
		lcd.printf("0");
		lcd.setTextPos(0, 9999, 999);
		lcd.printf("+%.2f", (double)range);
		const int textWidth = (int)lcd.getTextX();
		lcd.setTextPos((PixelNumber)(sx + sw - textWidth), (PixelNumber)ty, (PixelNumber)(sx + sw));
		lcd.printf("+%.2f", (double)range);
	}

	static const char * const labels[NumButtons] = { nullptr, "Turn", "Probe", "Reload" };
	for (unsigned int i = 0; i < NumButtons; ++i)
	{
		int bx, by, bw, bh;
		ButtonBox(i, bx, by, bw, bh);
		const int x1 = left + bx, y1 = top + by;
		DrawModernBox(x1, y1, x1 + bw - 1, y1 + bh - 1, 10, bcolour, bcolour);
		lcd.setColor(fcolour);
		PrintFittedText((i == 0) ? (view3d ? "Top view" : "3D view") : labels[i], x1 + 6, x1 + bw - 6,
						y1 + (bh - (int)UTFT::GetFontHeight(defaultFont)) / 2, true);
	}
}

void MeshViewField::CheckEvent(PixelNumber tx, PixelNumber ty, int& bestError, ButtonPress& best)
{
	if (!visible || evt == nullEvent || tx < x || tx > GetMaxX() || ty < y || ty > GetMaxY())
	{
		return;
	}
	if (compact)
	{
		bestError = 0;
		best.Set(this, CmdOpen);
		return;
	}
	const int lx = (int)tx - (int)x, ly = (int)ty - (int)y;
	for (unsigned int i = 0; i < NumButtons; ++i)
	{
		int bx, by, bw, bh;
		ButtonBox(i, bx, by, bw, bh);
		if (lx >= bx && lx < bx + bw && ly >= by && ly < by + bh)
		{
			bestError = 0;
			best.Set(this, CmdView + (int)i);
			return;
		}
	}
	if (lx >= MapWidth() || mesh == nullptr || !mesh->valid)
	{
		return;
	}
	bestError = 0;
	if (view3d)
	{
		best.Set(this, CmdRotate);
		return;
	}
	int ox, oy, gw, gh;
	MapScale(MapWidth() - 20, (int)height - 20, ox, oy, gw, gh);
	const int gx = lx - 10 - ox, gy = ly - 10 - oy;
	if (gx >= 0 && gx < gw && gy >= 0 && gy < gh)
	{
		const int c = (gx * (int)mesh->cols) / gw;
		const int r = (int)mesh->rows - 1 - (gy * (int)mesh->rows) / gh;
		best.Set(this, r * (int)mesh->cols + c);
	}
}

void MeshViewField::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (!(full || changed))
	{
		return;
	}
	const int left = (int)xOffset + (int)x, top = (int)yOffset + (int)y;
	const int mw = MapWidth();
	const int fontHeight = (int)UTFT::GetFontHeight(defaultFont);
	const bool have = mesh != nullptr && mesh->valid && mesh->cols >= 2 && mesh->rows >= 2;
	lcd.setFont(defaultFont);
	lcd.setTransparentBackground(true);

	if (!full && selectionOnly && !compact && !view3d && have)
	{
		// Only the selection moved: redraw the old and new cell and the text below the statistics
		DrawTop(left + 10, top + 10, mw - 20, (int)height - 20, drawnSelected, selected);
		DrawSelection(left, top, true);
		lcd.setTransparentBackground(false);
		drawnSelected = selected;
		selectionOnly = false;
		changed = false;
		return;
	}

	if (compact)
	{
		// Small square map on the left, the range on the right
		lcd.setColor(mapBack);
		lcd.fillRect(left, top, left + (int)width - 1, top + (int)height - 1);
		const int tx = left + (int)height + 8, tx2 = left + (int)width - 2;
		if (have)
		{
			DrawTop(left, top, (int)height, (int)height);
			lcd.setColor(borderColour);
			lcd.setTextPos((PixelNumber)tx, (PixelNumber)(top + 1), (PixelNumber)tx2);
			lcd.printf("Range");
			lcd.setColor(fcolour);
			lcd.setTextPos((PixelNumber)tx, (PixelNumber)(top + (int)height - fontHeight - 1), (PixelNumber)tx2);
			lcd.printf("%.3f mm", (double)(mesh->highest - mesh->lowest));
		}
		else
		{
			DrawVectorGlyph(VectorIcon::BedMesh, left + (int)height / 2, top + (int)height / 2, min<int>(28, (int)height - 8), borderColour);
			lcd.setColor(fcolour);
			PrintFittedText((status != nullptr && status[0] != 0) ? status : "Tap to view", tx, tx2, top + ((int)height - fontHeight) / 2, false);
		}
	}
	else
	{
		lcd.setColor(pageBack);
		lcd.fillRect(left + mw, top, left + (int)width - 1, top + (int)height - 1);
		DrawModernBox(left, top, left + mw - 1, top + (int)height - 1, 12, mapBack, mapBack);
		if (have)
		{
			if (view3d) { Draw3D(left + 10, top + 10, mw - 20, (int)height - 20); }
			else { DrawTop(left + 10, top + 10, mw - 20, (int)height - 20); }
		}
		else
		{
			lcd.setColor(fcolour);
			PrintFittedText((status != nullptr && status[0] != 0) ? status : "No mesh loaded", left + 16, left + mw - 16,
							top + ((int)height - fontHeight) / 2, true);
		}
		DrawSide(left, top);
	}
	lcd.setTransparentBackground(false);
	drawnKey = MeshKey();
	drawnSelected = selected;
	selectionOnly = false;
	changed = false;
}

HomeSlotPickerField::HomeSlotPickerField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, event_t e)
	: ButtonBase(py, px, pw), height(ph), selected(0), fanMask(0), outputMask(0), macroMask(0), heaterDesc(nullptr), topLabels(nullptr), topCount(0), topBase(0x40), extraConfig(0), extraLabel(nullptr), browse(false)
{
	for (size_t i = 0; i < 8; ++i)
	{
		fanLabels[i] = nullptr;
		outputLabels[i] = nullptr;
		macroLabels[i] = nullptr;
	}
	evt = e;
}

unsigned int HomeSlotPickerField::CountBits(uint8_t mask) const
{
	unsigned int count = 0;
	while (mask != 0)
	{
		count += (mask & 1u);
		mask >>= 1;
	}
	return count;
}

unsigned int HomeSlotPickerField::GroupCount(unsigned int group) const
{
	return (group == 0) ? CountBits(fanMask) : (group == 1) ? CountBits(outputMask) : CountBits(macroMask) + (browse ? 1 : 0);
}

// Groups: 0 fans, 1 outputs, 2 root macros; index 8 of the macro group is the Browse button
bool HomeSlotPickerField::GroupHas(unsigned int group, unsigned int index) const
{
	if (index >= 8) { return browse && group == 2 && index == 8; }
	const uint8_t mask = (group == 0) ? fanMask : (group == 1) ? outputMask : macroMask;
	return (mask & (uint8_t)(1u << index)) != 0;
}

// Top row: one button per heater card (Home) or action (Quick page), the extra choice, then EMPTY
void HomeSlotPickerField::TopRowButton(unsigned int index, PixelNumber& bx, PixelNumber& bw) const
{
	const PixelNumber gap = 6;
	const unsigned int count = TopItems() + 1u;
	const PixelNumber baseWidth = (width - (count - 1) * gap) / count;
	bx = index * (baseWidth + gap);
	bw = (index + 1 == count) ? width - bx : baseWidth;
}

void HomeSlotPickerField::PrintTopLabel(unsigned int index) const
{
	if (topLabels != nullptr)
	{
		lcd.printf("%s", topLabels[index]);
		return;
	}
	const uint8_t desc = heaterDesc[index];
	if ((desc & 0x80) == 0)
	{
		lcd.printf("T%u", (unsigned int)desc);
	}
	else
	{
		const char* const name = ((desc & 0x40) != 0) ? "Chamber" : "Bed";
		if ((desc & 0x20) != 0)
		{
			lcd.printf("%s %u", name, (unsigned int)(desc & 0x1F));
		}
		else
		{
			lcd.printf("%s", name);
		}
	}
}

uint8_t HomeSlotPickerField::ConfigForChoice(unsigned int choice) const
{
	if (choice == 0) { return 0; }
	if (choice <= topCount) { return (uint8_t)(topBase + (choice - 1)); }
	if (choice <= TopItems()) { return extraConfig; }
	unsigned int ordinal = choice - 1 - TopItems();
	for (unsigned int group = 0; group < 3; ++group)
	{
		for (unsigned int i = 0; i < 9; ++i)
		{
			if (GroupHas(group, i))
			{
				if (ordinal == 0) { return (i == 8) ? BrowseMacros : (uint8_t)(((group + 1) << 4) + i); }
				--ordinal;
			}
		}
	}
	return 0;
}

int HomeSlotPickerField::GetIParam(unsigned int index) const
{
	return ConfigForChoice(index);
}

void HomeSlotPickerField::CheckEvent(PixelNumber tx, PixelNumber ty, int& bestError, ButtonPress& best)
{
	if (!visible || evt == nullEvent || tx < x || tx > GetMaxX() || ty < y || ty > GetMaxY())
	{
		return;
	}

	const PixelNumber localX = tx - x;
	const PixelNumber localY = ty - y;
	const PixelNumber buttonHeight = 30;
	const PixelNumber rowStep = 34;
	const PixelNumber gap = 6;
	const PixelNumber autoY = 0;
	const PixelNumber fanY = 64;
	const PixelNumber outputY = 158;
	const PixelNumber macroY = 252;

	if (localY >= autoY && localY < autoY + buttonHeight)
	{
		for (unsigned int i = 0; i <= TopItems(); ++i)
		{
			PixelNumber bx, bw;
			TopRowButton(i, bx, bw);
			if (localX >= bx && localX < bx + bw)
			{
				bestError = 0;
				best.Set(this, (i < TopItems()) ? i + 1 : 0);
				return;
			}
		}
		return;
	}

	const PixelNumber starts[3] = { fanY, outputY, macroY };
	unsigned int choiceBase = 1 + TopItems();

	for (unsigned int group = 0; group < 3; ++group)
	{
		const unsigned int count = GroupCount(group);
		unsigned int ordinal = 0;
		for (unsigned int index = 0; index < 9; ++index)
		{
			if (!GroupHas(group, index))
			{
				continue;
			}

			const unsigned int row = ordinal / 4;
			const unsigned int rowStart = row * 4;
			const unsigned int rowCount = min<unsigned int>(4, count - rowStart);
			const unsigned int column = ordinal - rowStart;
			const PixelNumber usableWidth = width - (rowCount - 1) * gap;
			const PixelNumber baseWidth = usableWidth / rowCount;
			const PixelNumber bx = column * (baseWidth + gap);
			const PixelNumber bw = (column + 1 == rowCount) ? width - bx : baseWidth;
			const PixelNumber by = starts[group] + row * rowStep;

			if (localX >= bx && localX < bx + bw && localY >= by && localY < by + buttonHeight)
			{
				bestError = 0;
				best.Set(this, choiceBase + ordinal);
				return;
			}
			++ordinal;
		}
		choiceBase += count;
	}
}

void HomeSlotPickerField::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (!(full || changed)) { return; }
	static const char* const defaultFanLabels[8] = { "F0", "F1", "F2", "F3", "F4", "F5", "F6", "F7" };
	static const char* const defaultOutputLabels[8] = { "Out0", "Out1", "Out2", "Out3", "Out4", "Out5", "Out6", "Out7" };
	const PixelNumber buttonHeight = 30;
	const PixelNumber rowStep = 34;
	const PixelNumber gap = 6;
	const PixelNumber left = xOffset + x;
	const PixelNumber top = yOffset + y;
	const PixelNumber autoY = 0;
	const PixelNumber fanTitleY = 40;
	const PixelNumber fanY = 64;
	const PixelNumber outputTitleY = 134;
	const PixelNumber outputY = 158;
	const PixelNumber macroTitleY = 228;
	const PixelNumber macroY = 252;
	const unsigned int fanCount = GroupCount(0);
	const unsigned int outputCount = GroupCount(1);

	lcd.setFont(defaultFont);
	lcd.setTransparentBackground(true);

	for (unsigned int i = 0; i <= TopItems(); ++i)
	{
		PixelNumber relativeX, bw;
		TopRowButton(i, relativeX, bw);
		const bool isHeater = i < topCount;
		const bool isExtra = !isHeater && i < TopItems();
		const uint8_t config = isHeater ? (uint8_t)(topBase + i) : isExtra ? extraConfig : 0;
		const PixelNumber x1 = left + relativeX + 2;
		const PixelNumber y1 = top + autoY + 1;
		const PixelNumber x2 = left + relativeX + bw - 3;
		const PixelNumber y2 = top + autoY + buttonHeight - 2;
		lcd.setColor(config == selected ? pressedBackColour : bcolour);
		lcd.fillRoundRect(x1, y1, x2, y2);
		lcd.setColor(borderColour);
		lcd.drawRoundRect(x1, y1, x2, y2);
		lcd.setColor(fcolour);
		lcd.setTextPos(0, 9999, bw - 8);
		if (isHeater) { PrintTopLabel(i); } else { lcd.printf("%s", isExtra ? extraLabel : "EMPTY"); }
		const PixelNumber textWidth = lcd.getTextX();
		lcd.setTextPos(x1 + max<int>(2, ((int)bw - (int)textWidth) / 2), y1 + 4, x2 - 2);
		if (isHeater) { PrintTopLabel(i); } else { lcd.printf("%s", isExtra ? extraLabel : "EMPTY"); }
	}

	lcd.setColor(fcolour);
	lcd.setTextPos(left + 2, top + fanTitleY, left + width - 2);
	lcd.printf("FANS");
	lcd.setTextPos(left + 2, top + outputTitleY, left + width - 2);
	lcd.printf("OUTS");
	lcd.setTextPos(left + 2, top + macroTitleY, left + width - 2);
	lcd.printf("MACROS");

	const unsigned int counts[3] = { fanCount, outputCount, GroupCount(2) };
	const PixelNumber starts[3] = { fanY, outputY, macroY };
	const char* const* labels[3] = { fanLabels, outputLabels, macroLabels };
	const char* const* defaults[3] = { defaultFanLabels, defaultOutputLabels, nullptr };

	for (unsigned int group = 0; group < 3; ++group)
	{
		unsigned int ordinal = 0;
		for (unsigned int index = 0; index < 9; ++index)
		{
			if (!GroupHas(group, index))
			{
				continue;
			}

			const unsigned int row = ordinal / 4;
			const unsigned int rowStart = row * 4;
			const unsigned int rowCount = min<unsigned int>(4, counts[group] - rowStart);
			const unsigned int column = ordinal - rowStart;
			const PixelNumber usableWidth = width - (rowCount - 1) * gap;
			const PixelNumber baseWidth = usableWidth / rowCount;
			const PixelNumber relativeX = column * (baseWidth + gap);
			const PixelNumber bw = (column + 1 == rowCount) ? width - relativeX : baseWidth;
			const PixelNumber bx = left + relativeX;
			const PixelNumber by = top + starts[group] + row * rowStep;
			const bool isBrowse = (index == 8);
			const uint8_t config = isBrowse ? BrowseMacros : (uint8_t)(((group + 1) << 4) | index);
			const char* label = isBrowse ? "Browse.." : (group == 2) ? "Macro" : defaults[group][index];
			if (!isBrowse && labels[group][index] != nullptr && labels[group][index][0] != 0)
			{
				label = labels[group][index];
			}

			const PixelNumber x1 = bx + 2;
			const PixelNumber y1 = by + 1;
			const PixelNumber x2 = bx + bw - 3;
			const PixelNumber y2 = by + buttonHeight - 2;
			const bool isSelected = isBrowse ? ((selected & 0xF0) == 0x50) : (config == selected);
			lcd.setColor(isSelected ? pressedBackColour : bcolour);
			lcd.fillRoundRect(x1, y1, x2, y2);
			lcd.setColor(borderColour);
			lcd.drawRoundRect(x1, y1, x2, y2);
			lcd.setColor(fcolour);
			lcd.setTextPos(0, 9999, bw - 8);
			lcd.printf("%s", label);
			const PixelNumber textWidth = lcd.getTextX();
			lcd.setTextPos(x1 + max<int>(2, ((int)bw - (int)textWidth) / 2), y1 + 4, x2 - 2);
			lcd.printf("%s", label);
			++ordinal;
		}
	}

	if (fanCount == 0)
	{
		lcd.setColor(fcolour);
		lcd.setTextPos(left + 8, top + fanY + 4, left + width - 8);
		lcd.printf("No fans reported by RRF");
	}
	if (outputCount == 0)
	{
		lcd.setColor(fcolour);
		lcd.setTextPos(left + 8, top + outputY + 4, left + width - 8);
		lcd.printf("No outputs reported by RRF");
	}
	lcd.setTransparentBackground(false);
	changed = false;
}

size_t FloatButton::PrintText(size_t offset) const
{
	UNUSED(offset);
	size_t ret = lcd.printf("%.*f", numDecimals, static_cast<double>(val));
	if (units != nullptr)
	{
		ret += lcd.printf("%s", units);
	}
	return ret;
}

ButtonRow::ButtonRow(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ps, unsigned int nb, event_t e)
	: ButtonBase(py, px, pw), numButtons(nb), whichPressed(-1), step(ps)
{
	evt = e;
}

/*static*/ LcdFont ButtonRowWithText::font;

ButtonRowWithText::ButtonRowWithText(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ps, unsigned int nb, event_t e)
	: ButtonRow(py, px, pw, ps, nb, e)
{
}

PixelNumber ButtonRowWithText::GetHeight() const
{
	PixelNumber ret = (UTFT::GetFontHeight(font) + 2) * textRows - 2;	// height of the text
	ret += 2 * textMargin + 2;											// add the border height
	return customHeight != 0 ? customHeight : ret;
}

void ButtonRowWithText::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (full || changed)
	{
		for (unsigned int i = 0; i < numButtons; ++i)
		{
			const PixelNumber buttonXoffset = xOffset + i * step;
			DrawOutline(buttonXoffset, yOffset, (int)i == whichPressed);
			lcd.setTransparentBackground(true);
			lcd.setColor(fcolour);
			lcd.setFont(font);
			lcd.setTextPos(0, 9999, width - 6);
			PrintText(i);							// dummy print to get text width
			PixelNumber spare = width - 6 - lcd.getTextX();
			const PixelNumber naturalHeight = ((UTFT::GetFontHeight(font) + 2) * textRows - 2) + 2 * textMargin + 2;
			const PixelNumber extraY = (GetHeight() > naturalHeight) ? (GetHeight() - naturalHeight)/2 : 0;
			lcd.setTextPos(x + buttonXoffset + 3 + spare/2, y + yOffset + textMargin + 1 + extraY, x + buttonXoffset + width - 3);	// text is always centre-aligned
			PrintText(i);
			lcd.setTransparentBackground(false);
		}
		changed = false;
	}
}

void CharButtonRow::PrintText(unsigned int n) const
{
	lcd.write(text[n]);
}

CharButtonRow::CharButtonRow(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ps, const char * _ecv_array s, event_t e)
	: ButtonRowWithText(py, px, pw, ps, strlen(s), e), text(s)
{
}

void CharButtonRow::CheckEvent(PixelNumber x, PixelNumber y, int& bestError, ButtonPress& best) /*override*/
{
	if (visible && GetEvent() != nullEvent)
	{
		const int yError = (y < GetMinY()) ? GetMinY() - y
								: (y > GetMaxY()) ? y - GetMaxY()
									: 0;
		if (yError < maxYerror && yError < bestError)
		{
			PixelNumber minX = GetMinX();
			PixelNumber maxX = GetMaxX();
			for (size_t i = 0; i < numButtons; ++i)
			{
				const int xError = (x < minX) ? minX - x
										: (x > maxX) ? x - maxX
											: 0;
				if (xError < maxXerror && xError + yError < bestError)
				{
					bestError = xError + yError;
					best.Set(this, i);
				}
				minX += step;
				maxX += step;
			}
		}
	}
}

void CharButtonRow::Press(bool p, int index) /*override*/
{
	whichPressed = (p) ? index : -1;
}

void CharButtonRow::ChangeText(const char* _ecv_array s)
{
	if (strcmp(text, s) == 0)
	{
		return;
	}
	text = s;
	changed = true;
}

void ProgressBar::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (full || changed)
	{
		const PixelNumber x1 = x + xOffset;
		const PixelNumber y1 = y + yOffset;
		const PixelNumber x2 = x1 + width - 1;
		const PixelNumber y2 = y1 + height - 1;
		const PixelNumber pixelsSet = (width * percent) / 100;

		// Redraw the complete bar with rounded indicator ends.
		lcd.setColor(bcolour);
		lcd.fillRoundRect(x1, y1, x2, y2);
		if (pixelsSet > 2)
		{
			lcd.setColor(fcolour);
			const PixelNumber requestedX2 = x1 + pixelsSet - 1;
			const PixelNumber progressX2 = (requestedX2 < x2) ? requestedX2 : x2;
			lcd.fillRoundRect(x1, y1, progressX2, y2);
		}

		changed = false;
		lastNumPixelsSet = pixelsSet;
	}
}

void StaticImageField::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	if (full || changed)
	{
		lcd.drawCompressedBitmap(x + xOffset, y + yOffset, width, height, data);
		changed = false;
	}
}

void DrawDirect::Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset)
{
	// nothing todo
	UNUSED(full); UNUSED(xOffset); UNUSED(yOffset);

	if (refreshNotify)
		refreshNotify(full, changed);

	changed = false;
}

void DrawDirect::DrawRect(PixelNumber widthRect, PixelNumber heightRect, unsigned int pixels_offset, const qoi_rgba_t *pixels, size_t pixels_count)
{
	if (!IsVisible())
	{
		dbg("not visible.\n");
		return;
	}

	if (widthRect > width || heightRect > height)
	{
		dbg("rect does not fit\n");
		return;
	}

	PixelNumber xabs = x;
	PixelNumber yabs = y;

	if (parent)
	{
		xabs += parent->Xpos();
		yabs += parent->Ypos();
	}

	if (widthRect < width)
	{
		xabs += (width - widthRect);
	}

	if (heightRect < height)
	{
		yabs += (height - heightRect) / 2;
	}

	lcd.drawBitmapRgbaStream(xabs, yabs, widthRect, heightRect, pixels_offset, reinterpret_cast<const uint32_t *>(pixels), pixels_count);
	changed = false;
}

// End
