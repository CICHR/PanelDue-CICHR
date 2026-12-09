/*
 * Display.h
 *
 * Created: 04/11/2014 09:43:43
 *  Author: David
*/


#ifndef DISPLAY_H_
#define DISPLAY_H_

#include "ecv.h"
#undef array
#undef result
#undef value
#include <cstring>
#include <cmath>
#include <Hardware/UTFT.hpp>
#include <UI/DisplaySize.hpp>

#ifndef UNUSED
# define UNUSED(_x)	(void)(_x)
#endif

// Fonts are held as arrays of 8-bit data in flash.
typedef const uint8_t * _ecv_array LcdFont;

// An icon is stored an _ecv_array of uint16_t data normally held in flash memory. The first value is the width in pixels, the second is the height in pixels.
// After that comes the icon data, 16 bits per pixel, one row at a time.
typedef const uint8_t * _ecv_array Icon;

const uint8_t buttonGradStep = 12;
const PixelNumber AutoPlace = 0xFFFF;
constexpr float epsilon = 0.001f;

typedef uint8_t event_t;
const event_t nullEvent = 0;

enum class TextAlignment : uint8_t { Left, Centre, Right };

class ButtonBase;
class Window;

// Small by-value class to identify what button has been pressed
class ButtonPress
{
	ButtonBase * null button;
	unsigned int index;

public:
	ButtonPress();
	ButtonPress(ButtonBase *b, unsigned int pi);
	void Set(ButtonBase *b, unsigned int pi);
	void Clear();

	bool IsValid() const { return button != nullptr; }
	ButtonBase * GetButton() const { return button; }
	unsigned int GetIndex() const { return index; }

	event_t GetEvent() const;
	int GetIParam() const;
	const char* _ecv_array GetSParam() const;
	bool operator==(const ButtonPress& other) const;

	bool operator!=(const ButtonPress& other) const { return !operator==(other); }
};

// Base class for a displayable field
class DisplayField
{
protected:
	PixelNumber y, x;							// Coordinates of top left pixel, counting from the top left corner
	PixelNumber width;							// number of pixels wide
	Colour fcolour, bcolour;					// foreground and background colours
	uint8_t changed : 1,
			visible : 1,
			underlined : 1,						// really belongs in class FieldWithText, but stored here to save space
			border : 1,							// really belongs in class FieldWithText, but stored here to save space
			textRows : 2;						// really belongs in class FieldWithText, but stored here to save space
	TextAlignment align;						// FieldWithText only; stored here because the byte is free (saves 4 bytes per text field)

	static LcdFont defaultFont;
	static Colour defaultFcolour, defaultBcolour;
	static Colour defaultButtonBorderColour, defaultGradColour, defaultPressedBackColour, defaultPressedGradColour;
	static Palette defaultIconPalette;

protected:
	DisplayField(PixelNumber py, PixelNumber px, PixelNumber pw);

	void SetTextRows(const char * _ecv_array t);
	virtual PixelNumber GetHeight() const = 0;
	virtual void CheckEvent(PixelNumber x, PixelNumber y, int& bestError, ButtonPress& best) { UNUSED(x); UNUSED(y); UNUSED(bestError); UNUSED(best); }

public:
	DisplayField * null next;					// link to next field in list

	virtual bool IsButton() const { return false; }
	virtual bool IsVisible() const { return visible; }
	void Show(bool v);
	virtual void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) = 0;
	void SetColours(Colour pf, Colour pb);
	void SetChanged() { changed = true; }
	bool HasChanged() const { return changed; }
	PixelNumber GetMinX() const { return x; }
	PixelNumber GetMaxX() const { return x + width - 1; }
	PixelNumber GetMinY() const { return y; }
	PixelNumber GetMaxY() const { return y + GetHeight() - 1; }

	void SetPositionAndWidth(PixelNumber newX, PixelNumber newWidth);
	void SetPosition(PixelNumber x, PixelNumber y);

	virtual event_t GetEvent() const { return nullEvent; }

	static void SetDefaultColours(Colour pf, Colour pb) { defaultFcolour = pf; defaultBcolour = pb; }
	static void SetDefaultColours(Colour pf, Colour pb, Colour pbb, Colour pg, Colour pbp, Colour pgp, Palette pal);
	static void SetDefaultFont(LcdFont pf) { defaultFont = pf; }
	static ButtonPress FindEvent(PixelNumber x, PixelNumber y, DisplayField * null p);

	// Icon management
	static PixelNumber GetIconWidth(Icon ic) { return ic[0]; }
	static PixelNumber GetIconHeight(Icon ic) { return ic[1]; }
	static const uint8_t * _ecv_array GetIconData(Icon ic) { return ic + 2; }

	static PixelNumber GetTextWidth(const char* _ecv_array s, PixelNumber maxWidth);						// find out how much width we need to print this text
	static PixelNumber GetTextWidth(const char* _ecv_array s, PixelNumber maxWidth, size_t maxChars);	// find out how much width we need to print this text
	static size_t FitChars(const char* _ecv_array s, PixelNumber maxWidth, bool& truncated);			// bytes of s that fit, leaving room for ".." if cut
};

class PopupWindow;

class Window
{
protected:
	DisplayField * null root;
	PopupWindow * null next;
	Colour backgroundColour;

public:
	Window(Colour pb);
	virtual PixelNumber Xpos() const { return 0; }
	virtual PixelNumber Ypos() const { return 0; }
	void AddField(DisplayField *p);
	ButtonPress FindEvent(PixelNumber x, PixelNumber y);
	ButtonPress FindEventOutsidePopup(PixelNumber x, PixelNumber y);
	DisplayField * null GetRoot() const { return root; }
	virtual void Refresh(bool full) = 0;
	void Redraw(DisplayField *f);
	void Show(DisplayField * null f, bool v);
	void Press(ButtonPress bp, bool v);
	void SetPopup(PopupWindow * p, PixelNumber px = 0, PixelNumber py = 0, bool redraw = true, const PixelNumber displayX = DisplayX, const PixelNumber displayY = DisplayY);
	void SetPopupP(PopupWindow * p, PixelNumber px = 0, PixelNumber py = 0, bool redraw = true) { SetPopup(p, px, py, redraw, DisplayXP, DisplayYP); }
	PopupWindow * null GetPopup() const { return next; }
	void ClearPopup(bool redraw = true, PopupWindow *whichOne = nullptr);
	inline bool IsPopupActive() const { return GetPopup() == nullptr; }
	bool IsPopupActive(const PopupWindow *popup);
	bool ObscuredByPopup(const DisplayField *p) const;
	bool Visible(const DisplayField *p) const;
	virtual bool Contains(PixelNumber xmin, PixelNumber ymin, PixelNumber xmax, PixelNumber ymax) const = 0;
};

class MainWindow : public Window
{
	PixelNumber staticLeftMargin;

public:
	MainWindow();
	void Init(Colour pb);
	void Refresh(bool full) override;
	void SetRoot(DisplayField * null r) { root = r; }
	bool Contains(PixelNumber xmin, PixelNumber ymin, PixelNumber xmax, PixelNumber ymax) const override;
	void ClearAllPopups();
	void SetLeftMargin(PixelNumber m) { staticLeftMargin = m; }
};

class PopupWindow : public Window
{
private:
	PixelNumber height, width, xPos, yPos;
	Colour borderColour;
	bool roundedCorners;

public:
	PopupWindow(PixelNumber ph, PixelNumber pw, Colour pb, Colour pBorder, bool roundCorners = true);

	PixelNumber GetHeight() const { return height; }
	PixelNumber GetWidth() const { return width; }
	PixelNumber Xpos() const override { return xPos; }
	PixelNumber Ypos() const override { return yPos; }
	void Refresh(bool full) override;
	void SetPos(PixelNumber px, PixelNumber py) { xPos = px; yPos = py; }
	bool Contains(PixelNumber xmin, PixelNumber ymin, PixelNumber xmax, PixelNumber ymax) const override;
};


// Lightweight decorative panel used by the 800x480 UI. It has no
// event handling and is intentionally cheap in RAM; all geometry is stored in
// the object and drawing happens directly into the framebuffer.
class ModernPanelField : public DisplayField
{
	PixelNumber height;
	Colour borderColour;
	uint8_t radius;

protected:
	PixelNumber GetHeight() const override { return height; }

public:
	ModernPanelField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph,
			Colour fill, Colour border, uint8_t pradius = 12);
	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
	void SetBorderColour(Colour c) { if (borderColour != c) { borderColour = c; changed = true; } }
};

class ColourGradientField : public DisplayField
{
	PixelNumber height;

protected:
	PixelNumber GetHeight() const override { return height; }

public:
	ColourGradientField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph)
		: DisplayField(py, px, pw), height(ph)
	{
	}

	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
};

// Base class for fields displaying text
class FieldWithText : public DisplayField
{
	LcdFont font;

protected:
	PixelNumber GetHeight() const override;

	virtual void PrintText() const = 0;

	FieldWithText(PixelNumber py, PixelNumber px, PixelNumber pw, TextAlignment pa, bool withBorder, bool isUnderlined = false)
		: DisplayField(py, px, pw), font(DisplayField::defaultFont)
	{
		align = pa;
		underlined = isUnderlined;
		border = withBorder;
		textRows = 1;
	}

public:
	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override final;
};

// Class to display a fixed label and some variable text
class TextField : public FieldWithText
{
	const char* _ecv_array null label;
	const char* _ecv_array null text;

protected:
	void PrintText() const override;

public:
	TextField(PixelNumber py, PixelNumber px, PixelNumber pw, TextAlignment pa,
				const char * _ecv_array null pl, const char* _ecv_array null pt = nullptr, bool withBorder = false)
		: FieldWithText(py, px, pw, pa, withBorder), label(pl), text(pt)
	{
	}

	void SetValue(const char* _ecv_array s)
	{
		text = s;
		changed = true;
	}

	void SetLabel(const char* _ecv_array s)
	{
		label = s;
		changed = true;
	}
};

// Class to display an optional label, a floating point value, and an optional units string
class FloatField : public FieldWithText
{
	const char* _ecv_array null label;
	const char* _ecv_array null units;
	float val;
	uint8_t numDecimals;

protected:
	void PrintText() const override;

public:
	FloatField(PixelNumber py, PixelNumber px, PixelNumber pw, TextAlignment pa, uint8_t pd,
			const char * _ecv_array pl = nullptr, const char * _ecv_array null pu = nullptr, bool withBorder = false)
		: FieldWithText(py, px, pw, pa, withBorder), label(pl), units(pu), val(0.0), numDecimals(pd)
	{
	}

	float GetValue() const noexcept { return val; }

	void SetValue(float v)
	{
		if (fabsf(val - v) < epsilon)
		{
			return;
		}
		val = v;
		changed = true;
	}

	void SetNumDecimals(uint8_t decimals)
	{
		if (numDecimals == decimals)
		{
			return;
		}
		numDecimals = decimals;
		changed = true;
	}

	void SetLabel(const char* _ecv_array s)
	{
		if (strcmp(label, s) == 0)
		{
			return;
		}
		label = s;
		changed = true;
	}
};

// Class to display an optional label, an integer value, and an optional units string
class IntegerField : public FieldWithText
{
	const char* _ecv_array null label;
	const char* _ecv_array null units;
	int val;

protected:
	void PrintText() const override;

public:
	IntegerField(PixelNumber py, PixelNumber px, PixelNumber pw, TextAlignment pa,
					const char *pl = nullptr, const char *pu = nullptr, bool withBorder = false)
		: FieldWithText(py, px, pw, pa, withBorder), label(pl), units(pu), val(0)
	{
	}

	void SetValue(int v)
	{
		if (val == v)
		{
			return;
		}
		val = v;
		changed = true;
	}
};

// Class to display a text string only
class StaticTextField : public FieldWithText
{
	const char * _ecv_array null text;

protected:
	void PrintText() const override;

public:
	StaticTextField(PixelNumber py, PixelNumber px, PixelNumber pw, TextAlignment pa, const char * _ecv_array null pt, bool isUnderlined = false)
		: FieldWithText(py, px, pw, pa, false, isUnderlined), text(pt)
	{
		SetTextRows(pt);
	}

	// Change the value
	void SetValue(const char* _ecv_array null pt, bool forceUpdate = false)
	{
		if (!forceUpdate && strcmp(text, pt) == 0)
		{
			return;
		}
		text = pt;
		SetTextRows(pt);
		changed = true;
	}
};

class ButtonBase : public DisplayField
{
protected:
	Colour borderColour, gradColour, pressedBackColour, pressedGradColour;
	event_t evt;								// event number that is triggered by touching this field
	bool pressed;								// putting this here instead of in SingleButton saves 4 byes per button
	PixelNumber customHeight;					// for text, icon and row buttons; 0 = automatic. Fills the padding here (saves 4 bytes per button)

	ButtonBase(PixelNumber py, PixelNumber px, PixelNumber pw);
	void DrawOutline(PixelNumber xOffset, PixelNumber yOffset, bool isPressed) const;
	void CheckEvent(PixelNumber x, PixelNumber y, int& bestError, ButtonPress& best) override;

	static PixelNumber textMargin;
	static PixelNumber iconMargin;

public:
	event_t GetEvent() const override { return evt; }
	virtual const char* null GetSParam(unsigned int index) const { UNUSED(index); return nullptr; }
	virtual int GetIParam(unsigned int index) const { UNUSED(index); return 0; }
	virtual void Press(bool p, int index) { UNUSED(p); UNUSED(index); }
	virtual bool RedrawOnPress() const { return true; }		// false when a touch changes the field only through its event
};

class SingleButton : public ButtonBase
{
	union EventParameter
	{
		const char* null sParam;
		int iParam;
		//float fParam;
	};
	EventParameter param;

protected:
	SingleButton(PixelNumber py, PixelNumber px, PixelNumber pw);

	void DrawOutline(PixelNumber xOffset, PixelNumber yOffset) const;

public:
	bool IsButton() const override final { return true; }

	void SetEvent(event_t e, EventParameter p) { evt = e; param = p; }
	void SetEvent(event_t e, const char* null sp) { evt = e; param.sParam = sp; }
	void SetEvent(event_t e, int ip) { evt = e; param.iParam = ip; }
	//void SetEvent(event_t e, float fp) { evt = e; param.fParam = fp; }

	EventParameter GetUParam() const { return param; }
	const char* null GetSParam(unsigned int index) const override { UNUSED(index); return param.sParam; }
	int GetIParam(unsigned int index) const override { UNUSED(index); return param.iParam; }
	//float GetFParam() const { return param.fParam; }

	void Press(bool p, int index) override;

	static void SetTextMargin(PixelNumber p) { textMargin = p; }
	static void SetIconMargin(PixelNumber p) { iconMargin = p; }
};


// Lightweight vector glyphs used by the modern 800x480 UI. They are rendered
// from lines/circles at runtime instead of using the legacy bitmap icon set.
enum class VectorIcon : uint8_t
{
	Logo,
	Home,
	Print,
	Console,
	Settings,
	Files,
	Move,
	Extrude,
	Retract,
	Macro,
	HomeAll,
	BedMesh,
	Nozzle,
	Bed,
	Chamber,
	Spindle,
	Cnc,
	Laser,
	Fan,
	Output,
	Plus,
	ArrowUp,
	ArrowDown,
	ArrowLeft,
	ArrowRight,
	Stop,
	Pause,
	Play,
	Close,
	Backspace,
	Enter,
	Shift,
	Keyboard,
	KeyboardHide,
	Objects,
	Quick,
	MotorOff,
	Edit,
	Filament
};

class VectorIconButton : public SingleButton
{
	const char * _ecv_array null text;
	const char * _ecv_array null intPrefix;		// printed before the integer value, e.g. "T"
	LcdFont font;
	int val;
	PixelNumber height;
	Colour iconColour, chipColour;				// used when iconChip is set
	VectorIcon icon;							// members ordered by size: no padding holes
	bool printText;
	bool showIcon;
	bool useIntValue;
	bool iconChip;								// title style: tinted icon chip on the left, text left-aligned
	bool iconLeft;								// wide action button: glyph on the left, label to its right

protected:
	PixelNumber GetHeight() const override { return height; }

public:
	VectorIconButton(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, VectorIcon pi,
				 event_t e, const char * _ecv_array null pt, LcdFont pf, int param = 0);
	VectorIconButton(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, VectorIcon pi,
				 event_t e, int textVal, LcdFont pf, int param = 0);
	VectorIconButton(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, VectorIcon pi,
				 event_t e, const char * _ecv_array null pt, LcdFont pf, const char * _ecv_array param);

	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
	void SetIcon(VectorIcon newIcon) { if (icon != newIcon) { icon = newIcon; changed = true; } }
	void SetText(const char * _ecv_array null newText);
	void SetIntVal(int newVal) { if (val != newVal || !useIntValue) { val = newVal; useIntValue = true; changed = true; } }
	void SetPrintText(bool enabled) { if (printText != enabled) { printText = enabled; changed = true; } }
	void SetShowIcon(bool enabled) { if (showIcon != enabled) { showIcon = enabled; changed = true; } }
	void SetHeight(PixelNumber newHeight) { if (height != newHeight) { height = newHeight; changed = true; } }
	void SetIntPrefix(const char * _ecv_array null p) { if (intPrefix != p) { intPrefix = p; changed = true; } }
	void SetIconChip(bool enabled) { if (iconChip != enabled) { iconChip = enabled; changed = true; } }
	void SetIconLeft(bool enabled) { if (iconLeft != enabled) { iconLeft = enabled; changed = true; } }
	void SetIconColours(Colour icon, Colour chip) { if (iconColour != icon || chipColour != chip) { iconColour = icon; chipColour = chip; changed = true; } }
};

// Interactive top-down XY work area used by the modern Move page. A touch is
// encoded in ButtonPress::index, allowing the UI event handler to map it to an
// absolute RRF X/Y move without changing the generic touch pipeline.
class BedMapField : public ButtonBase
{
	PixelNumber height;
	float minX, maxX, minY, maxY;
	float posX, posY;
	bool circular;
	Colour gridColour;
	Colour dotColour;

protected:
	PixelNumber GetHeight() const override { return height; }
	void CheckEvent(PixelNumber tx, PixelNumber ty, int& bestError, ButtonPress& best) override;

public:
	BedMapField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, event_t e, Colour grid, Colour dot);
	bool IsButton() const override { return true; }
	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
	void SetBounds(float pminX, float pmaxX, float pminY, float pmaxY);
	void SetFrame(PixelNumber px, PixelNumber py, PixelNumber pw, PixelNumber ph, bool isCircular);
	void SetPosition(float px, float py);
	bool TouchToMachine(unsigned int packedTouch, float& px, float& py) const;
};

// Bounding box of one object in job.build.objects (machine coordinates, mm)
struct ObjectBox
{
	float xMin, xMax, yMin, yMax;
	bool valid;					// all four bounds known
	bool cancelled;
};

// Cancel-objects map: the plate outline and every object's bounding box, seen from
// above. The same field type shows the whole plate and a zoomed view around one object.
// A touch selects the smallest object under the finger, or the nearest one within reach,
// and reports its index in ButtonPress::index.
class ObjectMapField : public ButtonBase
{
	PixelNumber height;
	const ObjectBox *boxes;
	size_t numBoxes;
	float plateMinX, plateMaxX, plateMinY, plateMaxY;
	float viewMinX, viewMaxX, viewMinY, viewMaxY;
	int selected, current;
	Colour plateColour, objectColour, selectedColour, selectedFill, currentColour, cancelledColour, cancelledFill;

	// Map the view into the field, keeping the aspect ratio
	void GetMapping(float& scale, int& ox, int& oy) const;

protected:
	PixelNumber GetHeight() const override { return height; }
	void CheckEvent(PixelNumber tx, PixelNumber ty, int& bestError, ButtonPress& best) override;

public:
	ObjectMapField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, event_t e,
			Colour plate, Colour object, Colour sel, Colour selFill, Colour cur, Colour cancelled, Colour cancelledBg);
	bool IsButton() const override { return true; }
	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
	void SetObjects(const ObjectBox *b, size_t n) { boxes = b; numBoxes = n; changed = true; }
	void SetPlate(float minX, float maxX, float minY, float maxY);
	void SetView(float minX, float maxX, float minY, float maxY);
	void SetSelected(int n) { if (selected != n) { selected = n; changed = true; } }
	void SetCurrent(int n) { if (current != n) { current = n; changed = true; } }
};

class ButtonWithText : public SingleButton
{
	static LcdFont font;

protected:
	PixelNumber GetHeight() const override;

	virtual size_t PrintText(size_t offset) const = 0;

public:
	ButtonWithText(PixelNumber py, PixelNumber px, PixelNumber pw)
		: SingleButton(py, px, pw) {}

	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override final;

	static void SetFont(LcdFont f) { font = f; }
	void SetHeight(PixelNumber h) { if (customHeight != h) { customHeight = h; changed = true; } }
};

// Character button. The character on the button is the same as the integer event parameter.
class CharButton : public ButtonWithText
{
protected:
	size_t PrintText(size_t offset) const override;

public:
	CharButton(PixelNumber py, PixelNumber px, PixelNumber pw, char pc, event_t e);
};

// Base class for a row of related buttons with the same event
class ButtonRow : public ButtonBase
{
protected:
	unsigned int numButtons;
	int whichPressed;
	PixelNumber step;

public:
	ButtonRow(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ps, unsigned int nb, event_t e);
};

class ButtonRowWithText : public ButtonRow
{
	static LcdFont font;

protected:
	PixelNumber GetHeight() const override;
	virtual void PrintText(unsigned int n) const = 0;

public:
	ButtonRowWithText(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ps, unsigned int nb, event_t e);

	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override final;

	static void SetFont(LcdFont f) { font = f; }
	void SetHeight(PixelNumber h) { if (customHeight != h) { customHeight = h; changed = true; } }
};

// Row of character buttons, used to build a keyboard
class CharButtonRow : public ButtonRowWithText
{
	const char * _ecv_array text;

protected:
	void PrintText(unsigned int n) const override;
	void CheckEvent(PixelNumber x, PixelNumber y, int& bestError, ButtonPress& best) override;

public:
	CharButtonRow(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ps, const char * _ecv_array s, event_t e);
	int GetIParam(unsigned int index) const override { return (int)text[index]; }
	void Press(bool p, int index) override;
	void ChangeText(const char* _ecv_array s);
};

// Standard button with text
class TextButton : public ButtonWithText
{
	friend class ShadowTextButton;

	const char * _ecv_array null text;

protected:
	size_t PrintText(size_t offset) const override;

public:
	TextButton(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array null pt, event_t e, int param = 0);
	TextButton(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array null pt, event_t e, const char * _ecv_array param);

	// Hide any text buttons with null text
	bool IsVisible() const override { return text != nullptr && DisplayField::IsVisible(); }

	void SetText(const char* _ecv_array null pt)
	{
		if (text == nullptr)
		{
			if (pt != nullptr)
			{
				changed = true;
			}
		}
		else if (pt == nullptr || strcmp(text, pt) != 0)
		{
			changed = true;
		}
		text = pt;
	}
};

class TextButtonWithLabel : public TextButton
{
	const char * _ecv_array null label;
protected:
	size_t PrintText(size_t offset) const override;
public:
	TextButtonWithLabel(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array null pt, event_t e, int param = 0, const char* _ecv_array null label = nullptr);
	TextButtonWithLabel(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array null pt, event_t e, const char * _ecv_array param, const char* _ecv_array null label = nullptr);

	// Hide any text buttons with null text and null label
	bool IsVisible() const override { return (label != nullptr && DisplayField::IsVisible()) || TextButton::IsVisible(); }

	void SetLabel(const char* _ecv_array null newLabel)
	{
		if (label == nullptr)
		{
			if (newLabel != nullptr)
			{
				changed = true;
			}
		}
		else if (newLabel == nullptr || strcmp(label, newLabel) != 0)
		{
			changed = true;
		}
		label = newLabel;
	}
};

class TextButtonForAxis : public TextButton
{
private:
	char axisLetter;
public:
	TextButtonForAxis(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array null pt, event_t e, int param = 0)
		: TextButton(py, px, pw, pt, e, param), axisLetter('\0') {}
	TextButtonForAxis(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array null pt, event_t e, const char * _ecv_array param)
		: TextButton(py, px, pw, pt, e, param), axisLetter('\0') {}

	char GetAxisLetter() const { return this->axisLetter; }
	void SetAxisLetter(char axisLetter) { this->axisLetter = axisLetter; }
};

// Standard button with an icon
class IconButton : public SingleButton
{

protected:
	Icon icon;
	PixelNumber GetHeight() const override { return customHeight != 0 ? customHeight : GetIconHeight(icon) + 2 * iconMargin + 2; }

public:
	IconButton(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, int param = 0);
	IconButton(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, const char * _ecv_array param);

	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
	void SetHeight(PixelNumber h) { if (customHeight != h) { customHeight = h; changed = true; } }
};

// Standard button with an icon
class IconButtonWithText : public IconButton
{
	LcdFont font;
	const char * _ecv_array null text;
	int val;
	bool printText;
	bool drawIcon;

protected:
	size_t PrintText() const;

public:
	IconButtonWithText(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, const char * text, int param = 0);
	IconButtonWithText(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, const char * text, const char * _ecv_array param);
	IconButtonWithText(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, int textVal, int param = 0);
	IconButtonWithText(PixelNumber py, PixelNumber px, PixelNumber pw, Icon ic, event_t e, int textVal, const char * _ecv_array param);

	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override final;

	void SetIcon(Icon newIcon)
	{
		if (icon == newIcon)
		{
			return;
		}
		icon = newIcon;
		changed = true;
	}

	void SetText(const char *_ecv_array null t)
	{
		if (text == nullptr)
		{
			if (t != nullptr)
			{
				changed = true;
			}
		}
		else if (t == nullptr || strcmp(text, t) != 0)
		{
			changed = true;
		}
		text = t;
	}

	void SetIntVal(int newVal)
	{
		if (newVal == val)
		{
			return;
		}
		val = newVal;
		changed = true;
	}

	void SetPrintText(const bool pt)
	{
		changed = pt != printText;
		printText = pt;
	}

	void SetDrawIcon(const bool di)
	{
		changed = di != drawIcon;
		drawIcon = di;
	}
};

// Button that displays an integer value, optionally preceded by a label and followed by units
class IntegerButton : public ButtonWithText
{
	const char* _ecv_array null label;
	const char* _ecv_array null units;
	int val;

protected:
	size_t PrintText(size_t offset) const override;

public:
	IntegerButton(PixelNumber py, PixelNumber px, PixelNumber pw, const char * _ecv_array pl = nullptr, const char * _ecv_array pt = nullptr)
		: ButtonWithText(py, px, pw), label(pl), units(pt), val(0) {}

	int GetValue() const { return val; }
	void SetLabel(const char* _ecv_array null pl) { if (label != pl) { label = pl; changed = true; } }

	void SetValue(int pv)
	{
		if (val == pv)
		{
			return;
		}
		val = pv;
		changed = true;
	}

	void Increment(int amount)
	{
		val += amount;
		changed = true;
	}
};

// Button that displays a float value, optionally followed by units
// Compact percent control for dense 800x480 I/O rows. It renders the short
// channel name at the left edge and the percentage right-aligned, avoiding
// clipping of values such as 100% in an 8-column layout.
class CompactPercentButton : public SingleButton
{
	LcdFont font;
	const char* _ecv_array prefix;
	VectorIcon icon;
	bool useIcon;
	int val;

protected:
	PixelNumber GetHeight() const override { return UTFT::GetFontHeight(font) + 4; }

public:
	CompactPercentButton(PixelNumber py, PixelNumber px, PixelNumber pw, const char* _ecv_array pp)
		: SingleButton(py, px, pw), font(DisplayField::defaultFont), prefix(pp), icon(VectorIcon::Fan), useIcon(false), val(0) {}
	CompactPercentButton(PixelNumber py, PixelNumber px, PixelNumber pw, VectorIcon pi)
		: SingleButton(py, px, pw), font(DisplayField::defaultFont), prefix(nullptr), icon(pi), useIcon(true), val(0) {}

	int GetValue() const { return val; }
	void SetValue(int pv) { if (val != pv) { val = pv; changed = true; } }
	void SetPrefix(const char* _ecv_array pp) { if (prefix != pp || useIcon) { prefix = pp; useIcon = false; changed = true; } }
	void SetIcon(VectorIcon pi) { if (!useIcon || icon != pi) { icon = pi; useIcon = true; changed = true; } }
	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
};

// One tile of the Quick page: a fan/output with its percentage, an action or macro, or an empty "+" tile.
// A single field per tile keeps the 4x4 page cheap in RAM.
class QuickTileButton : public SingleButton
{
	PixelNumber height;
	const char * _ecv_array null label;
	LcdFont labelFont, valueFont;
	int val;
	VectorIcon icon;
	uint8_t mode;

protected:
	PixelNumber GetHeight() const override { return height; }

public:
	enum : uint8_t { Empty = 0, Percent, Action };

	QuickTileButton(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, LcdFont pLabelFont, LcdFont pValueFont)
		: SingleButton(py, px, pw), height(ph), label(nullptr), labelFont(pLabelFont), valueFont(pValueFont),
		  val(0), icon(VectorIcon::Plus), mode(Empty) {}

	int GetValue() const { return val; }
	void SetValue(int pv) { if (val != pv) { val = pv; changed = true; } }
	void SetContent(uint8_t pMode, VectorIcon pIcon, const char * _ecv_array null pLabel)
	{
		if (mode != pMode || icon != pIcon || label != pLabel) { mode = pMode; icon = pIcon; label = pLabel; changed = true; }
	}
	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
};

// Bed height map read from heightmap.csv with M36.2 (RepRapFirmware 3.6.1 and later).
// Heights take one byte each: height = count * step. The step comes from the file's min and max
// error, so a flat bed keeps micron resolution. Grids over 21 points per side are thinned.
struct BedMesh
{
	static constexpr size_t MaxSide = 21;
	static constexpr int8_t Unprobed = -128;

	int8_t z[MaxSide * MaxSide];
	uint8_t cols, rows;					// stored points per axis
	float x0, y0, dx, dy;				// stored point (0, 0) and the spacing between stored points, mm
	float step;							// mm per count
	float lowest, highest, mean, deviation;
	uint16_t probed;
	bool valid;

	bool Probed(size_t c, size_t r) const { return z[r * cols + c] != Unprobed; }
	float Height(size_t c, size_t r) const { return (float)z[r * cols + c] * step; }
};

// The bed mesh seen from above as coloured cells, or as a 3D surface. The full view adds
// statistics, a colour scale and buttons on the right; the compact view is the small
// preview on a Home card. Touches report a cell index, or one of the commands below.
class MeshViewField : public ButtonBase
{
public:
	enum : int { CmdView = 1000, CmdRotate, CmdProbe, CmdLoad, CmdOpen };
	static constexpr unsigned int NumButtons = 4;

private:
	PixelNumber height;
	const BedMesh *mesh;
	const char * _ecv_array status;		// shown instead of the map, e.g. while reading
	int16_t selected;
	int16_t drawnSelected;				// selection on the screen, for redrawing just two cells
	uint32_t drawnKey;					// MeshKey() of what is on the screen
	uint8_t rotation;					// 3D view: quarter turns
	bool compact, view3d;
	bool selectionOnly;					// only the selection changed since the last draw
	Colour pageBack, mapBack, accent;

	void Invalidate() { changed = true; selectionOnly = false; }
	uint32_t MeshKey() const;
	int SelectionTop(int top) const;
	void DrawSelection(int left, int top, bool clear) const;

	int MapWidth() const { return compact ? (int)height : (int)width - 232; }
	void MapScale(int mw, int mh, int& ox, int& oy, int& gw, int& gh) const;
	void ButtonBox(unsigned int i, int& bx, int& by, int& bw, int& bh) const;
	void Project(float u, float v, float h, int cx, int cy, float s, float zs, int& sx, int& sy) const;
	void DrawTop(int left, int top, int mw, int mh, int onlyA = -2, int onlyB = -2) const;
	void Draw3D(int left, int top, int mw, int mh) const;
	void DrawSide(int left, int top) const;

protected:
	PixelNumber GetHeight() const override { return height; }
	void CheckEvent(PixelNumber tx, PixelNumber ty, int& bestError, ButtonPress& best) override;

public:
	MeshViewField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, event_t e, bool pCompact,
				  Colour pPageBack, Colour pMapBack, Colour pAccent);
	bool IsButton() const override { return true; }
	int GetIParam(unsigned int index) const override { return (int)index; }
	// Redraws only when the map, the statistics or the status text differ from what is shown
	void SetMesh(const BedMesh *m, const char * _ecv_array null s) { mesh = m; status = s; if (MeshKey() != drawnKey) { Invalidate(); } }
	void Select(int cell) { if (selected != cell) { selected = (int16_t)cell; if (!changed) { selectionOnly = true; } changed = true; } }
	int GetSelected() const { return selected; }
	void Toggle3D() { view3d = !view3d; Invalidate(); }
	void Rotate() { rotation = (rotation + 1) & 3; Invalidate(); }
	bool RedrawOnPress() const override { return false; }	// the view changes only through its event; a redraw on touch and release would flash the map
	bool Is3D() const { return view3d; }
	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
	static Colour HeightColour(float t, bool& dark);	// t from -1 (low, blue) to +1 (high, red)
};

// Filaments page body in one field: tool rows on the left ("T0: PLA"), filament names on the right.
// A touch on row n gives index n, on filament n gives FilamentBase + n.
class FilamentPageField : public ButtonBase
{
public:
	static constexpr size_t MaxRows = 6;
	static constexpr size_t MaxNames = 12;
	static constexpr int FilamentBase = 100;

private:
	PixelNumber height;
	PixelNumber rowWidth;
	const char * _ecv_array rowLoaded[MaxRows];
	const char * _ecv_array names[MaxNames];
	int8_t rowTool[MaxRows];
	uint8_t numRows, numNames, selected;
	int8_t loaded;
	Colour pageBack, accent;

	int Pitch() const { return (int)height / (int)MaxRows; }		// six rows of boxes fill the field
	void RowBox(size_t i, int& x, int& y, int& w, int& h) const;
	void NameBox(size_t i, int& x, int& y, int& w, int& h) const;

protected:
	PixelNumber GetHeight() const override { return height; }
	void CheckEvent(PixelNumber tx, PixelNumber ty, int& bestError, ButtonPress& best) override;

public:
	FilamentPageField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, PixelNumber pRowWidth,
					  event_t e, Colour pPageBack, Colour pAccent);
	bool IsButton() const override { return true; }
	int GetIParam(unsigned int index) const override { return (int)index; }
	void SetRow(size_t i, int tool, const char * _ecv_array pLoaded) { if (i < MaxRows) { rowTool[i] = (int8_t)tool; rowLoaded[i] = pLoaded; } }
	void SetName(size_t i, const char * _ecv_array name) { if (i < MaxNames) { names[i] = name; } }
	// Text behind the pointers may have changed, so always redraw
	void SetCounts(size_t pRows, size_t pSelected, size_t pNames, int pLoaded)
	{
		numRows = (uint8_t)pRows; selected = (uint8_t)pSelected; numNames = (uint8_t)pNames; loaded = (int8_t)pLoaded; changed = true;
	}
	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
};

// One compact field implements the whole Home-slot source picker, avoiding
// 17 separate button allocations on the memory-constrained PanelDue v3.
class HomeSlotPickerField : public ButtonBase
{
	PixelNumber height;
	uint8_t selected;
	uint8_t fanMask;
	uint8_t outputMask;
	uint8_t macroMask;
	const char* fanLabels[8];
	const char* outputLabels[8];
	const char* macroLabels[8];
	const uint8_t* heaterDesc;
	const char* const* topLabels;
	uint8_t topCount;
	uint8_t topBase;
	uint8_t extraConfig;					// optional choice after the top row items, 0 = none
	const char * _ecv_array null extraLabel;
	bool browse;

	unsigned int TopItems() const { return topCount + ((extraConfig != 0) ? 1u : 0u); }

	static constexpr unsigned int MaxTopChoices = 7;

	unsigned int CountBits(uint8_t mask) const;
	unsigned int GroupCount(unsigned int group) const;
	bool GroupHas(unsigned int group, unsigned int index) const;
	uint8_t ConfigForChoice(unsigned int choice) const;
	void TopRowButton(unsigned int index, PixelNumber& bx, PixelNumber& bw) const;
	void PrintTopLabel(unsigned int index) const;

protected:
	PixelNumber GetHeight() const override { return height; }
	void CheckEvent(PixelNumber tx, PixelNumber ty, int& bestError, ButtonPress& best) override;

public:
	static constexpr uint8_t BrowseMacros = 0xFF;		// choice result: pick a macro from any folder

	HomeSlotPickerField(PixelNumber py, PixelNumber px, PixelNumber pw, PixelNumber ph, event_t e);
	bool IsButton() const override { return true; }
	int GetIParam(unsigned int index) const override;
	void SetSelected(uint8_t value) { if (selected != value) { selected = value; changed = true; } }
	void SetAvailability(uint8_t fans, uint8_t outputs, uint8_t macros = 0)
	{
		macros &= 0x7F;		// seven root macros plus the Browse button fill two rows
		if (fanMask != fans || outputMask != outputs || macroMask != macros) { fanMask = fans; outputMask = outputs; macroMask = macros; changed = true; }
	}
	void SetFanLabel(size_t index, const char* label)
	{
		if (index < 8 && fanLabels[index] != label) { fanLabels[index] = label; changed = true; }
	}
	void SetOutputLabel(size_t index, const char* label)
	{
		if (index < 8 && outputLabels[index] != label) { outputLabels[index] = label; changed = true; }
	}
	void SetMacroLabel(size_t index, const char* label)
	{
		if (index < 8 && macroLabels[index] != label) { macroLabels[index] = label; changed = true; }
	}
	// desc: 0x00..0x7F tool number, 0x80 | n bed n, 0xC0 | n chamber n, plus 0x20 when there are several
	void EnableBrowse(bool enabled) { if (browse != enabled) { browse = enabled; changed = true; } }
	void SetExtra(uint8_t config, const char * _ecv_array null label) { extraConfig = config; extraLabel = label; changed = true; }
	void SetHeaters(const uint8_t* desc, size_t count)
	{
		heaterDesc = desc;
		topLabels = nullptr;
		topBase = 0x40;
		topCount = (uint8_t)((count < MaxTopChoices) ? count : MaxTopChoices);
		changed = true;
	}
	// Fixed actions for the Quick page top row; choice n gives 0x60 | n
	void SetActions(const char* const* labels, size_t count)
	{
		heaterDesc = nullptr;
		topLabels = labels;
		topBase = 0x60;
		topCount = (uint8_t)((count < MaxTopChoices) ? count : MaxTopChoices);
		changed = true;
	}
	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;
};

class FloatButton : public ButtonWithText
{
	const char * _ecv_array null units;
	float val;
	uint8_t numDecimals;

protected:
	size_t PrintText(size_t offset) const override;

public:
	FloatButton(PixelNumber py, PixelNumber px, PixelNumber pw, uint8_t pd, const char * _ecv_array pt = nullptr)
		: ButtonWithText(py, px, pw), units(pt), val(0.0), numDecimals(pd) {
	}

	float GetValue() const { return val; }

	void SetValue(float pv)
	{
		if (fabsf(val - pv) < epsilon)
		{
			return;
		}
		val = pv;
		changed = true;
	}

	void Increment(int amount)
	{
		val += amount;
		changed = true;
	}
};

class ProgressBar : public DisplayField
{
	PixelNumber lastNumPixelsSet;
	uint8_t height;
	uint8_t percent;

public:
	ProgressBar(uint16_t py, uint16_t px, uint8_t ph, uint16_t pw)
		: DisplayField(py, px, pw), lastNumPixelsSet(0), height(ph), percent(0)
	{
	}

	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;

	PixelNumber GetHeight() const override { return height; }

	void SetPercent(uint8_t pc)
	{
		if (percent == pc)
		{
			return;
		}
		percent = pc;
		changed = true;
	}
};

class StaticImageField: public DisplayField
{
	const uint16_t * _ecv_array data;					// compressed bitmap
	PixelNumber height;

public:
	StaticImageField(PixelNumber py, PixelNumber px, PixelNumber ph, PixelNumber pw, const uint16_t * _ecv_array imageData)
		: DisplayField(py, px, pw), data(imageData), height(ph)
	{
	}

	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;

	PixelNumber GetHeight() const override { return height; }
};

#include "qoi.h"

class DrawDirect: public DisplayField
{
	PixelNumber height;
	Window * null parent;						// window it is drawn in: DrawRect paints straight to the screen

	typedef void (*RefreshNotify)(bool full, bool changed);

	RefreshNotify refreshNotify;

public:
	DrawDirect(PixelNumber py, PixelNumber px, PixelNumber ph, PixelNumber pw, RefreshNotify pRefreshNotify)
		: DisplayField(py, px, pw), height(ph), parent(nullptr)
	{
		refreshNotify = pRefreshNotify;
	}

	void SetParent(Window *w) { parent = w; }

	PixelNumber GetHeight() const { return height; }
	PixelNumber GetWidth() const { return width; }

	void Refresh(bool full, PixelNumber xOffset, PixelNumber yOffset) override;

	void DrawRect(PixelNumber widthRect, PixelNumber heightRect, unsigned int pixels_offset, const qoi_rgba_t *pixels, size_t pixels_count);
};

#endif /* DISPLAY_H_ */
