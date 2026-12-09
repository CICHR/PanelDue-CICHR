#ifndef FLASH_DATA
#define FLASH_DATA 1

#include <cstdint>
#include <cstddef>

#include "Hardware/Backlight.hpp"
#include "UI/MessageLog.hpp"
#include "General/SimpleMath.h"
#include "UI/Display.hpp"

enum class DisplayDimmerType : uint8_t
{
	never = 0,				// never dim the display
	onIdle, 				// only display when printer status is idle
	always,					// default - always dim
	NumTypes
};

enum class HeaterCombineType : uint8_t
{
	notCombined = 0,
	combined,
	NumTypes
};

struct FlashData;

extern FlashData nvData, savedNvData;

#if SAM4S
// Macro files used by Home and Quick slots (slot config 0x50 | n). Paths are relative to the macros
// folder and stored without a trailing ".g" (hasG remembers it). There is one RAM copy; FlashData::Save
// writes it into the same flash page, right after the settings.
struct MacroRefs
{
	static constexpr size_t Count = 12;
	static constexpr size_t Length = 32;
	static constexpr uint32_t magicVal = 0x3146524D;	// "MRF1"

	uint32_t magic;
	uint16_t hasG;
	uint16_t spare;
	char path[Count][Length];

	void Clear();
	bool IsValid(size_t n) const { return n < Count && path[n][0] != 0; }
	const char *DisplayName(size_t n) const;			// file name without folder and ".g"
	int Find(const char *relPath, bool withG) const;
	bool Set(size_t n, const char *relPath, bool withG);
};

extern MacroRefs macroRefs;
extern bool macroRefsDirty;
#endif


struct FlashData
{
	// The magic value should be changed whenever the layout of the NVRAM changes
	// We now use a different magic value for each display size, to force the "touch the spot" screen to be displayed when you change the display size
	static const uint32_t magicVal = 0x3AB64A50 + DISPLAY_TYPE;
	static const uint32_t muggleVal = 0xFFFFFFFF;

	alignas(4) uint32_t magic;
	uint32_t baudRate;
	uint16_t xmin;
	uint16_t xmax;
	uint16_t ymin;
	uint16_t ymax;
	DisplayOrientation lcdOrientation;
	DisplayOrientation touchOrientation;
	uint8_t touchVolume;
	uint8_t language;
	uint8_t colourScheme;
	uint8_t brightness;
	DisplayDimmerType displayDimmerType;
	uint8_t infoTimeout;
	uint32_t screensaverTimeout;
	uint8_t babystepAmountIndex;
	uint16_t feedrate;
	HeaterCombineType heaterCombineType;
	MessageLog::LogLevel logLevel;
	// Persistent configuration of the Home dashboard slots.
	// The separate marker lets firmware distinguish new data from padding bytes
	// Keep the layout compatible with stored touch calibration data.
	static constexpr uint16_t homeSlotsMagicVal = 0x48A5;
	uint16_t homeSlotsMagic;
	// 0x00 = automatic/empty, 0x10..0x17 = FAN0..FAN7,
	// 0x20..0x27 = OUT0..OUT7, 0x30..0x37 = root macro 0..7,
	// 0x40..0x4B = heater card 0..11 (bed, tools, chamber in automatic order),
	// 0x50..0x5B = macro file n in MacroRefs (SAM4S only).
	uint8_t homeSlotConfig[12];
#if SAM4S
	// Quick page tiles: 0x00 empty, 0x1n fan, 0x2n output, 0x5n macro file, 0x6n built-in action
	static constexpr uint16_t quickSlotsMagicVal = 0x5143;
	static constexpr size_t NumQuickSlots = 16;
	uint16_t quickSlotsMagic;
	uint8_t quickSlotConfig[NumQuickSlots];
#endif
	alignas(4) char dummy;								// must be at a multiple of 4 bytes from the start because flash is read/written in whole dwords

	FlashData() : magic(muggleVal) { SetDefaults(); }
	bool operator==(const FlashData& other);
	bool operator!=(const FlashData& other) { return !operator==(other); }
	bool IsValid() const;
	void SetInvalid() { magic = muggleVal; }
	void SetDefaults();
	void Load();
	void Save() const;

	bool IsSaveNeeded();

	bool SetColourScheme(uint8_t newColours);
	void SetInfoTimeout(uint8_t newInfoTimeout) { nvData.infoTimeout = newInfoTimeout; }
	bool SetLanguage(uint8_t newLanguage);

	void SetDisplayDimmerType(DisplayDimmerType newType) { nvData.displayDimmerType = newType; }
	DisplayDimmerType GetDisplayDimmerType() { return nvData.displayDimmerType; }

	void SetVolume(uint8_t newVolume) { nvData.touchVolume = newVolume; }
	uint32_t GetVolume() { return nvData.touchVolume; }

	void SetScreensaverTimeout(uint32_t screensaverTimeout) { nvData.screensaverTimeout = screensaverTimeout; }
	uint32_t GetScreensaverTimeout() { return nvData.screensaverTimeout; }

	void SetBabystepAmountIndex(uint8_t babystepAmountIndex) { nvData.babystepAmountIndex = babystepAmountIndex; }
	uint8_t GetBabystepAmountIndex() { return nvData.babystepAmountIndex; }

	void SetFeedrate(uint16_t feedrate) { nvData.feedrate = feedrate; }
	uint16_t GetFeedrate() { return nvData.feedrate; }

	void SetHeaterCombineType(HeaterCombineType combine) { nvData.heaterCombineType = combine; }
	HeaterCombineType GetHeaterCombineType() { return nvData.heaterCombineType; }

	void SetLogLevel(MessageLog::LogLevel logLevel) { nvData.logLevel = logLevel; }
	MessageLog::LogLevel GetLogLevel() { return nvData.logLevel; }

	void SetBaudRate(uint32_t rate) { nvData.baudRate = rate; }
	uint32_t GetBaudRate() { return nvData.baudRate; }

	void SetBrightness(uint32_t percent) { nvData.brightness =
		constrain<int>(percent, Backlight::MinBrightness, Backlight::MaxBrightness); }
	int GetBrightness() { return (int)nvData.brightness; }

	bool GetInvertZ() const
	{
		return (homeSlotsMagic & 0x7FFFu) == homeSlotsMagicVal && (homeSlotsMagic & 0x8000u) != 0;
	}
	void SetInvertZ(bool enabled)
	{
		if ((homeSlotsMagic & 0x7FFFu) != homeSlotsMagicVal)
		{
			homeSlotsMagic = homeSlotsMagicVal;
			for (uint8_t &v : homeSlotConfig) { v = 0; }
		}
		homeSlotsMagic = enabled ? (homeSlotsMagic | 0x8000u) : (homeSlotsMagic & 0x7FFFu);
	}

	uint8_t GetHomeSlotConfig(size_t slot) const
	{
		if (slot >= 12 || (homeSlotsMagic & 0x7FFFu) != homeSlotsMagicVal) { return 0; }
		const uint8_t v = homeSlotConfig[slot];
		const uint8_t kind = v & 0xF0;
		const uint8_t index = v & 0x0F;
		return (v == 0 || ((kind == 0x10 || kind == 0x20 || kind == 0x30) && index < 8) || ((kind == 0x40 || kind == 0x50) && index < 12) || kind == 0x60) ? v : 0;
	}
	void SetHomeSlotConfig(size_t slot, uint8_t value)
	{
		if (slot >= 12) { return; }
		if ((homeSlotsMagic & 0x7FFFu) != homeSlotsMagicVal)
		{
			homeSlotsMagic = homeSlotsMagicVal;
			for (uint8_t &v : homeSlotConfig) { v = 0; }
		}
		homeSlotConfig[slot] = value;
	}

#if SAM4S
	uint8_t GetQuickSlotConfig(size_t slot) const
	{
		if (slot >= NumQuickSlots || quickSlotsMagic != quickSlotsMagicVal) { return 0; }
		const uint8_t v = quickSlotConfig[slot];
		const uint8_t kind = v & 0xF0;
		const uint8_t index = v & 0x0F;
		return (v == 0 || ((kind == 0x10 || kind == 0x20) && index < 8) || (kind == 0x50 && index < 12) || kind == 0x60) ? v : 0;
	}
	void SetQuickSlotConfig(size_t slot, uint8_t value)
	{
		if (slot >= NumQuickSlots) { return; }
		if (quickSlotsMagic != quickSlotsMagicVal)
		{
			quickSlotsMagic = quickSlotsMagicVal;
			for (uint8_t &v : quickSlotConfig) { v = 0; }
		}
		quickSlotConfig[slot] = value;
	}
#endif

};

#endif /* ifndef FLASH_DATA */
