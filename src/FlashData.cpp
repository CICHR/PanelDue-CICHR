#include "FlashData.hpp"

#include <cstddef>
#include <cstring>


#include "Hardware/Buzzer.hpp"
#include "UI/UserInterface.hpp"

#if SAM4S
#include "flash_efc.h"
#else
#include <Hardware/FlashStorage.hpp>
#endif

FlashData nvData, savedNvData;

#if SAM4S
MacroRefs macroRefs;
bool macroRefsDirty = false;

void MacroRefs::Clear()
{
	magic = magicVal;
	hasG = 0;
	spare = 0;
	memset(path, 0, sizeof(path));
}

const char *MacroRefs::DisplayName(size_t n) const
{
	const char *name = path[n];
	for (const char *p = path[n]; *p != 0; ++p)
	{
		if (*p == '/') { name = p + 1; }
	}
	return name;
}

int MacroRefs::Find(const char *relPath, bool withG) const
{
	for (size_t i = 0; i < Count; ++i)
	{
		if (path[i][0] != 0 && strcmp(path[i], relPath) == 0 && ((hasG & (1u << i)) != 0) == withG)
		{
			return (int)i;
		}
	}
	return -1;
}

bool MacroRefs::Set(size_t n, const char *relPath, bool withG)
{
	if (n >= Count || strlen(relPath) >= Length) { return false; }
	strcpy(path[n], relPath);
	hasG = withG ? (uint16_t)(hasG | (1u << n)) : (uint16_t)(hasG & ~(1u << n));
	macroRefsDirty = true;
	return true;
}

// Settings and macro paths share the 512-byte user signature page
static constexpr size_t SettingsWords = (offsetof(FlashData, dummy) - offsetof(FlashData, magic)) / sizeof(uint32_t);
static constexpr size_t MacroRefsWords = sizeof(MacroRefs) / sizeof(uint32_t);
static_assert(sizeof(MacroRefs) % sizeof(uint32_t) == 0, "MacroRefs must be a whole number of words");
static_assert((SettingsWords + MacroRefsWords) * sizeof(uint32_t) <= 512, "Settings and macro paths too large for the user signature");
#endif

bool FlashData::IsValid() const
{
	return magic == magicVal
		&& touchVolume <= Buzzer::MaxVolume
		&& brightness >= Backlight::MinBrightness
		&& brightness <= Backlight::MaxBrightness
		&& language < UI::GetNumLanguages()
		&& colourScheme < NumColourSchemes
		&& displayDimmerType < DisplayDimmerType::NumTypes
		&& babystepAmountIndex < ARRAY_SIZE(babystepAmounts)
		&& feedrate > 0
		&& heaterCombineType < HeaterCombineType::NumTypes;
}

bool FlashData::operator==(const FlashData& other)
{
	bool homeSlotsEqual = true;
	for (size_t i = 0; i < 12; ++i)
	{
		if (homeSlotConfig[i] != other.homeSlotConfig[i])
		{
			homeSlotsEqual = false;
			break;
		}
	}
#if SAM4S
	for (size_t i = 0; i < NumQuickSlots; ++i)
	{
		if (quickSlotConfig[i] != other.quickSlotConfig[i])
		{
			homeSlotsEqual = false;
			break;
		}
	}
	if (quickSlotsMagic != other.quickSlotsMagic) { homeSlotsEqual = false; }
#endif
	return magic == other.magic
		&& homeSlotsMagic == other.homeSlotsMagic
		&& baudRate == other.baudRate
		&& xmin == other.xmin
		&& xmax == other.xmax
		&& ymin == other.ymin
		&& ymax == other.ymax
		&& lcdOrientation == other.lcdOrientation
		&& touchOrientation == other.touchOrientation
		&& touchVolume == other.touchVolume
		&& language == other.language
		&& colourScheme == other.colourScheme
		&& brightness == other.brightness
		&& displayDimmerType == other.displayDimmerType
		&& infoTimeout == other.infoTimeout
		&& screensaverTimeout == other.screensaverTimeout
		&& babystepAmountIndex == other.babystepAmountIndex
		&& feedrate == other.feedrate
		&& heaterCombineType == other.heaterCombineType
		&& logLevel == other.logLevel
		&& homeSlotsEqual;
}

void FlashData::SetDefaults()
{
	baudRate = DefaultBaudRate;
	xmin = 0;
	xmax = DisplayX - 1;
	ymin = 0;
	ymax = DisplayY - 1;
	lcdOrientation = DefaultDisplayOrientAdjust;
	touchOrientation = DefaultTouchOrientAdjust;
	touchVolume = Buzzer::DefaultVolume;
	brightness = Backlight::MaxBrightness;
	language = 0;
	colourScheme = 0;
	displayDimmerType = DisplayDimmerType::always;
	infoTimeout = DefaultInfoTimeout;
	screensaverTimeout = DefaultScreensaverTimeout;
	babystepAmountIndex = DefaultBabystepAmountIndex;
	feedrate = DefaultFeedrate;
	heaterCombineType = HeaterCombineType::notCombined;
	logLevel = MessageLog::LogLevel::Normal;
	homeSlotsMagic = homeSlotsMagicVal;
	for (uint8_t &slot : homeSlotConfig) { slot = 0; }
#if SAM4S
	quickSlotsMagic = quickSlotsMagicVal;
	for (uint8_t &slot : quickSlotConfig) { slot = 0; }
	macroRefs.Clear();
	macroRefsDirty = true;
#endif
	magic = magicVal;
}

// Load parameters from flash memory
void FlashData::Load()
{
	magic = 0xFFFFFFFF;				// to make sure we know if the read failed
#if SAM4S
	uint32_t page[SettingsWords + MacroRefsWords];
	flash_read_user_signature(page, SettingsWords + MacroRefsWords);
	memcpy(&(this->magic), page, SettingsWords * sizeof(uint32_t));
	memcpy(&macroRefs, page + SettingsWords, sizeof(MacroRefs));
	if (macroRefs.magic != MacroRefs::magicVal)
	{
		macroRefs.Clear();							// settings saved by older firmware: no macro paths yet
	}
	for (char (&p)[MacroRefs::Length] : macroRefs.path)
	{
		p[MacroRefs::Length - 1] = 0;
	}
	macroRefsDirty = false;
#else
	FlashStorage::read(0, &(this->magic), &(this->dummy) - reinterpret_cast<const char*>(&(this->magic)));
#endif
}

// Save parameters to flash memory
void FlashData::Save() const
{
#if SAM4S
	uint32_t page[SettingsWords + MacroRefsWords];
	memcpy(page, &(this->magic), SettingsWords * sizeof(uint32_t));
	memcpy(page + SettingsWords, &macroRefs, sizeof(MacroRefs));
	flash_erase_user_signature();
	flash_write_user_signature(page, SettingsWords + MacroRefsWords);
	macroRefsDirty = false;
#else
	FlashStorage::write(0, &(this->magic), &(this->dummy) - reinterpret_cast<const char*>(&(this->magic)));
#endif
}

bool FlashData::IsSaveNeeded()
{
#if SAM4S
	return nvData != savedNvData || macroRefsDirty;
#else
	return nvData != savedNvData;
#endif
}

bool FlashData::SetColourScheme(uint8_t newColours)
{
	const bool ret = (newColours != nvData.colourScheme);
	nvData.colourScheme = newColours;
	return ret;
}

// Set the language, returning true if it has changed
bool FlashData::SetLanguage(uint8_t newLanguage)
{
	const bool ret = (newLanguage != nvData.language);
	nvData.language = newLanguage;
	return ret;
}

#if SAM4S
// FlashData must fit in user signature flash area
static_assert(sizeof(FlashData) <= 512, "Flash data too large");
#else
// FlashData must fit in the area we have reserved
static_assert(sizeof(FlashData) <= FLASH_DATA_LENGTH, "Flash data too large");
#endif
