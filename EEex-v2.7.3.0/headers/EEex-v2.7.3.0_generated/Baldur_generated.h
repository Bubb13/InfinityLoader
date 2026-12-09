
#pragma once

#include <map>
#include <queue>
#include <vector>

#ifdef _WIN32
#include <d3dx9.h>
#include <mbstring.h>
#else
#include "win32_types_linux.h"
#endif

#include "infinity_loader_common_api.h"
#include "lua_bindings_core_api.h"
#include "gl/glew.h"

typedef char sbyte;
typedef unsigned short ushort;
typedef unsigned int uint;

// Names a type through a template parameter: GCC resolves non-dependent names in template bodies at definition, where
// the type may still be incomplete (CTypedPtrList's CObList).
template<typename, typename U>
struct Dependent {
	using type = U;
};

template<typename T>
struct hasDestruct {
	template<typename U>
	static constexpr auto check(U*) -> decltype(std::declval<U>().Destruct(), false) {
		return true;
	}
	template<typename>
	static constexpr bool check(...) {
		return false;
	}
	static constexpr bool value = check<T>(nullptr);
};

enum class NO_CONSTRUCT
{
	FLAG
};

template<typename A, bool bDestruct = true>
struct EngineVal
{

private:

	union {
		A val;
	};

public:

	operator A*() {
		return &val;
	}

	operator A() {
		return val;
	}

	A* operator->() {
		return &val;
	}

	A& operator*() {
		return val;
	}

	EngineVal(NO_CONSTRUCT) {}

	template<typename... Args>
	EngineVal(Args&&... args) {
		val.Construct(std::forward<Args>(args)...);
	}

	~EngineVal() {
		if constexpr (bDestruct && hasDestruct<decltype(val)>::value) {
			val.Destruct();
		}
	}
};

template<typename T, typename... Args>
T* newEngineObj(Args&&... args) {
	T* ptr = reinterpret_cast<T*>(p_malloc(sizeof(T)));
	ptr->Construct(std::forward<Args>(args)...);
	return ptr;
}

struct ALCcontext_struct;
struct ALCdevice_struct;
struct C2DArray;
struct CAIAction;
struct CAICondition;
struct CAIGroup;
struct CAIIdList;
struct CAIObjectType;
struct CAIResponse;
struct CAIScript;
struct CAIScriptFile;
struct CAITrigger;
struct CAbilityData;
struct CAbilityId;
struct CAreaFileCharacterEntryPoint;
struct CAreaFileContainer;
struct CAreaFileProjectileObject;
struct CAreaPoint;
struct CBaldurChitin;
struct CBaldurEngine;
struct CButtonData;
struct CChitin;
struct CContingency;
struct CContingencyList;
struct CCreatureFileHeader;
struct CCreatureFileItem;
struct CCriticalEntry;
struct CDerivedStats;
struct CGameAIBase;
struct CGameAnimationType;
struct CGameArea;
struct CGameAreaNotes;
struct CGameContainer;
struct CGameDialogReply;
struct CGameDialogSprite;
struct CGameDoor;
struct CGameEffect;
struct CGameEffectList;
struct CGameEffectUsability;
struct CGameFile;
struct CGameObject;
struct CGameSave;
struct CGameSprite;
struct CGameText;
struct CGameTrigger;
struct CImmunitiesAIType;
struct CImmunitiesItemEquip;
struct CImmunitiesWeapon;
struct CImmunitySpell;
struct CInfButtonArray;
struct CInfCursor;
struct CInfGame;
struct CInfTileSet;
struct CInfinity;
struct CItem;
struct CMemINISection;
struct CMemINIValue;
struct CMessage;
struct CMessageHandler;
struct CMessageSetLastObject;
struct CMessageStartVEF;
struct CMoveListEntry;
struct CNetwork;
struct CObList;
struct CObjectMarker;
struct CPathNode;
struct CPlex;
struct CPoint;
struct CProjectile;
struct CRect;
struct CRes;
struct CResFont;
template<class RES_CLASS, int RES_ID>
struct CResHelper;
struct CResPVR;
struct CResRef;
struct CResTileSet;
struct CRuleTables;
struct CSaveGameSlot;
struct CSavedGamePartyCreature;
struct CSavedGameStoredLocation;
struct CScreenMap;
struct CScreenStore;
struct CScreenWorld;
struct CSearchBitmap;
struct CSearchRequest;
struct CSelectiveBonus;
struct CSelectiveBonusList;
struct CSelectiveWeaponType;
struct CSelectiveWeaponTypeList;
struct CSequenceSound;
struct CSound;
struct CSoundImp;
struct CSoundMixer;
struct CSoundMixerImp;
struct CSpawn;
struct CSpell;
struct CString;
struct CTimerWorld;
struct CTlkTable;
struct CUIControlTextDisplay;
struct CVIDIMG_PALETTEAFFECT;
struct CVVCHashEntry;
struct CVariable;
struct CVariableHash;
struct CVidBitmap;
struct CVidCell;
struct CVidFont;
struct CVidMode;
struct CVidPalette;
struct CVidTile;
struct CVisibilityMap;
struct CWarp;
struct CharString;
struct ConstCharString;
struct DP_Player;
struct IDPPeer;
struct IDPProvider;
struct Item_Header_st;
struct Item_ability_st;
struct Item_effect_st;
union SDL_Event;
struct SDL_MessageBoxButtonData;
struct SDL_MessageBoxColorScheme;
struct SDL_PixelFormat;
struct SDL_Point;
struct SDL_PrivateGLESData;
struct SDL_Rect;
struct SDL_Surface;
struct SDL_VideoDevice;
struct SDL_Window;
struct STR_RES;
struct Spell_Header_st;
struct Spell_ability_st;
struct SteamUGCDetails_t;
struct UI_PanelHeader_st;
struct WED_LayerHeader_st;
struct font_t;
struct st_tiledef;
struct uiItem;
struct uiMenu;
struct uiVariant;

struct ALCcontext_struct
{
	ALCcontext_struct() = delete;
};

struct ALCdevice_struct
{
	ALCdevice_struct() = delete;
};

struct CUIControlTextDisplay
{
	CUIControlTextDisplay() = delete;
};

struct CVideo
{
	CVidMode* pCurrentMode;

	CVideo() = delete;
};

template<typename T>
struct Primitive
{
	T value;

	Primitive() = delete;
};

struct SAreaFileWrapper
{
	CAreaFileContainer* pContainer;
	CCreatureFileItem* pStartingItem;
	CAreaPoint* pPickPointStart;

	SAreaFileWrapper() = delete;
};

struct SDL_Cursor
{
	SDL_Cursor* next;
	void* driverdata;

	SDL_Cursor() = delete;
};

struct SDL_PrivateGLESData
{
	SDL_PrivateGLESData() = delete;
};

struct SDL_WindowUserData
{
	char* name;
	void* data;
	SDL_WindowUserData* next;

	SDL_WindowUserData() = delete;
};

struct SProjectileWrapper
{
	CAreaFileProjectileObject* pProjectileObject;
	unsigned __int8* pEffectList;

	SProjectileWrapper() = delete;
};

struct UnmappedUserType
{
	UnmappedUserType() = delete;
};

struct VoidPointer
{
	void* reference;

	VoidPointer() = delete;
};

struct __POSITION
{
	__POSITION() = delete;
};

struct WED_ScreenSectionList
{
	unsigned __int16 nStartingPoly;
	unsigned __int16 nNumPolys;

	WED_ScreenSectionList() = delete;
};

struct WED_PolyPoint_st
{
	unsigned __int16 x;
	unsigned __int16 y;

	WED_PolyPoint_st() = delete;
};

struct NECK_POINTS
{
	__int16 x;
	__int16 y;

	NECK_POINTS() = delete;
};

struct CVIDPOLY_VERTEX
{
	unsigned __int16 x;
	unsigned __int16 y;

	CVIDPOLY_VERTEX() = delete;
};

struct CAreaPoint
{
	unsigned __int16 m_xPos;
	unsigned __int16 m_yPos;

	CAreaPoint() = delete;
};

enum class WindowShapeMode : __int32
{
	ShapeModeDefault = 0,
	ShapeModeBinarizeAlpha = 1,
	ShapeModeReverseBinarizeAlpha = 2,
	ShapeModeColorKey = 3,
};

enum class SDL_bool : __int32
{
	SDL_FALSE = 0,
	SDL_TRUE = 1,
};

enum class SDL_WindowFlags : __int32
{
	SDL_WINDOW_FULLSCREEN = 1,
	SDL_WINDOW_OPENGL = 2,
	SDL_WINDOW_SHOWN = 4,
	SDL_WINDOW_HIDDEN = 8,
	SDL_WINDOW_BORDERLESS = 16,
	SDL_WINDOW_RESIZABLE = 32,
	SDL_WINDOW_MINIMIZED = 64,
	SDL_WINDOW_MAXIMIZED = 128,
	SDL_WINDOW_INPUT_GRABBED = 256,
	SDL_WINDOW_INPUT_FOCUS = 512,
	SDL_WINDOW_MOUSE_FOCUS = 1024,
	SDL_WINDOW_FULLSCREEN_DESKTOP = 4097,
	SDL_WINDOW_FOREIGN = 2048,
	SDL_WINDOW_ALLOW_HIGHDPI = 8192,
	SDL_WINDOW_MOUSE_CAPTURE = 16384,
};

enum class SDL_Scancode : __int32
{
	SDL_SCANCODE_UNKNOWN = 0,
	SDL_SCANCODE_A = 4,
	SDL_SCANCODE_B = 5,
	SDL_SCANCODE_C = 6,
	SDL_SCANCODE_D = 7,
	SDL_SCANCODE_E = 8,
	SDL_SCANCODE_F = 9,
	SDL_SCANCODE_G = 10,
	SDL_SCANCODE_H = 11,
	SDL_SCANCODE_I = 12,
	SDL_SCANCODE_J = 13,
	SDL_SCANCODE_K = 14,
	SDL_SCANCODE_L = 15,
	SDL_SCANCODE_M = 16,
	SDL_SCANCODE_N = 17,
	SDL_SCANCODE_O = 18,
	SDL_SCANCODE_P = 19,
	SDL_SCANCODE_Q = 20,
	SDL_SCANCODE_R = 21,
	SDL_SCANCODE_S = 22,
	SDL_SCANCODE_T = 23,
	SDL_SCANCODE_U = 24,
	SDL_SCANCODE_V = 25,
	SDL_SCANCODE_W = 26,
	SDL_SCANCODE_X = 27,
	SDL_SCANCODE_Y = 28,
	SDL_SCANCODE_Z = 29,
	SDL_SCANCODE_1 = 30,
	SDL_SCANCODE_2 = 31,
	SDL_SCANCODE_3 = 32,
	SDL_SCANCODE_4 = 33,
	SDL_SCANCODE_5 = 34,
	SDL_SCANCODE_6 = 35,
	SDL_SCANCODE_7 = 36,
	SDL_SCANCODE_8 = 37,
	SDL_SCANCODE_9 = 38,
	SDL_SCANCODE_0 = 39,
	SDL_SCANCODE_RETURN = 40,
	SDL_SCANCODE_ESCAPE = 41,
	SDL_SCANCODE_BACKSPACE = 42,
	SDL_SCANCODE_TAB = 43,
	SDL_SCANCODE_SPACE = 44,
	SDL_SCANCODE_MINUS = 45,
	SDL_SCANCODE_EQUALS = 46,
	SDL_SCANCODE_LEFTBRACKET = 47,
	SDL_SCANCODE_RIGHTBRACKET = 48,
	SDL_SCANCODE_BACKSLASH = 49,
	SDL_SCANCODE_NONUSHASH = 50,
	SDL_SCANCODE_SEMICOLON = 51,
	SDL_SCANCODE_APOSTROPHE = 52,
	SDL_SCANCODE_GRAVE = 53,
	SDL_SCANCODE_COMMA = 54,
	SDL_SCANCODE_PERIOD = 55,
	SDL_SCANCODE_SLASH = 56,
	SDL_SCANCODE_CAPSLOCK = 57,
	SDL_SCANCODE_F1 = 58,
	SDL_SCANCODE_F2 = 59,
	SDL_SCANCODE_F3 = 60,
	SDL_SCANCODE_F4 = 61,
	SDL_SCANCODE_F5 = 62,
	SDL_SCANCODE_F6 = 63,
	SDL_SCANCODE_F7 = 64,
	SDL_SCANCODE_F8 = 65,
	SDL_SCANCODE_F9 = 66,
	SDL_SCANCODE_F10 = 67,
	SDL_SCANCODE_F11 = 68,
	SDL_SCANCODE_F12 = 69,
	SDL_SCANCODE_PRINTSCREEN = 70,
	SDL_SCANCODE_SCROLLLOCK = 71,
	SDL_SCANCODE_PAUSE = 72,
	SDL_SCANCODE_INSERT = 73,
	SDL_SCANCODE_HOME = 74,
	SDL_SCANCODE_PAGEUP = 75,
	SDL_SCANCODE_DELETE = 76,
	SDL_SCANCODE_END = 77,
	SDL_SCANCODE_PAGEDOWN = 78,
	SDL_SCANCODE_RIGHT = 79,
	SDL_SCANCODE_LEFT = 80,
	SDL_SCANCODE_DOWN = 81,
	SDL_SCANCODE_UP = 82,
	SDL_SCANCODE_NUMLOCKCLEAR = 83,
	SDL_SCANCODE_KP_DIVIDE = 84,
	SDL_SCANCODE_KP_MULTIPLY = 85,
	SDL_SCANCODE_KP_MINUS = 86,
	SDL_SCANCODE_KP_PLUS = 87,
	SDL_SCANCODE_KP_ENTER = 88,
	SDL_SCANCODE_KP_1 = 89,
	SDL_SCANCODE_KP_2 = 90,
	SDL_SCANCODE_KP_3 = 91,
	SDL_SCANCODE_KP_4 = 92,
	SDL_SCANCODE_KP_5 = 93,
	SDL_SCANCODE_KP_6 = 94,
	SDL_SCANCODE_KP_7 = 95,
	SDL_SCANCODE_KP_8 = 96,
	SDL_SCANCODE_KP_9 = 97,
	SDL_SCANCODE_KP_0 = 98,
	SDL_SCANCODE_KP_PERIOD = 99,
	SDL_SCANCODE_NONUSBACKSLASH = 100,
	SDL_SCANCODE_APPLICATION = 101,
	SDL_SCANCODE_POWER = 102,
	SDL_SCANCODE_KP_EQUALS = 103,
	SDL_SCANCODE_F13 = 104,
	SDL_SCANCODE_F14 = 105,
	SDL_SCANCODE_F15 = 106,
	SDL_SCANCODE_F16 = 107,
	SDL_SCANCODE_F17 = 108,
	SDL_SCANCODE_F18 = 109,
	SDL_SCANCODE_F19 = 110,
	SDL_SCANCODE_F20 = 111,
	SDL_SCANCODE_F21 = 112,
	SDL_SCANCODE_F22 = 113,
	SDL_SCANCODE_F23 = 114,
	SDL_SCANCODE_F24 = 115,
	SDL_SCANCODE_EXECUTE = 116,
	SDL_SCANCODE_HELP = 117,
	SDL_SCANCODE_MENU = 118,
	SDL_SCANCODE_SELECT = 119,
	SDL_SCANCODE_STOP = 120,
	SDL_SCANCODE_AGAIN = 121,
	SDL_SCANCODE_UNDO = 122,
	SDL_SCANCODE_CUT = 123,
	SDL_SCANCODE_COPY = 124,
	SDL_SCANCODE_PASTE = 125,
	SDL_SCANCODE_FIND = 126,
	SDL_SCANCODE_MUTE = 127,
	SDL_SCANCODE_VOLUMEUP = 128,
	SDL_SCANCODE_VOLUMEDOWN = 129,
	SDL_SCANCODE_KP_COMMA = 133,
	SDL_SCANCODE_KP_EQUALSAS400 = 134,
	SDL_SCANCODE_INTERNATIONAL1 = 135,
	SDL_SCANCODE_INTERNATIONAL2 = 136,
	SDL_SCANCODE_INTERNATIONAL3 = 137,
	SDL_SCANCODE_INTERNATIONAL4 = 138,
	SDL_SCANCODE_INTERNATIONAL5 = 139,
	SDL_SCANCODE_INTERNATIONAL6 = 140,
	SDL_SCANCODE_INTERNATIONAL7 = 141,
	SDL_SCANCODE_INTERNATIONAL8 = 142,
	SDL_SCANCODE_INTERNATIONAL9 = 143,
	SDL_SCANCODE_LANG1 = 144,
	SDL_SCANCODE_LANG2 = 145,
	SDL_SCANCODE_LANG3 = 146,
	SDL_SCANCODE_LANG4 = 147,
	SDL_SCANCODE_LANG5 = 148,
	SDL_SCANCODE_LANG6 = 149,
	SDL_SCANCODE_LANG7 = 150,
	SDL_SCANCODE_LANG8 = 151,
	SDL_SCANCODE_LANG9 = 152,
	SDL_SCANCODE_ALTERASE = 153,
	SDL_SCANCODE_SYSREQ = 154,
	SDL_SCANCODE_CANCEL = 155,
	SDL_SCANCODE_CLEAR = 156,
	SDL_SCANCODE_PRIOR = 157,
	SDL_SCANCODE_RETURN2 = 158,
	SDL_SCANCODE_SEPARATOR = 159,
	SDL_SCANCODE_OUT = 160,
	SDL_SCANCODE_OPER = 161,
	SDL_SCANCODE_CLEARAGAIN = 162,
	SDL_SCANCODE_CRSEL = 163,
	SDL_SCANCODE_EXSEL = 164,
	SDL_SCANCODE_KP_00 = 176,
	SDL_SCANCODE_KP_000 = 177,
	SDL_SCANCODE_THOUSANDSSEPARATOR = 178,
	SDL_SCANCODE_DECIMALSEPARATOR = 179,
	SDL_SCANCODE_CURRENCYUNIT = 180,
	SDL_SCANCODE_CURRENCYSUBUNIT = 181,
	SDL_SCANCODE_KP_LEFTPAREN = 182,
	SDL_SCANCODE_KP_RIGHTPAREN = 183,
	SDL_SCANCODE_KP_LEFTBRACE = 184,
	SDL_SCANCODE_KP_RIGHTBRACE = 185,
	SDL_SCANCODE_KP_TAB = 186,
	SDL_SCANCODE_KP_BACKSPACE = 187,
	SDL_SCANCODE_KP_A = 188,
	SDL_SCANCODE_KP_B = 189,
	SDL_SCANCODE_KP_C = 190,
	SDL_SCANCODE_KP_D = 191,
	SDL_SCANCODE_KP_E = 192,
	SDL_SCANCODE_KP_F = 193,
	SDL_SCANCODE_KP_XOR = 194,
	SDL_SCANCODE_KP_POWER = 195,
	SDL_SCANCODE_KP_PERCENT = 196,
	SDL_SCANCODE_KP_LESS = 197,
	SDL_SCANCODE_KP_GREATER = 198,
	SDL_SCANCODE_KP_AMPERSAND = 199,
	SDL_SCANCODE_KP_DBLAMPERSAND = 200,
	SDL_SCANCODE_KP_VERTICALBAR = 201,
	SDL_SCANCODE_KP_DBLVERTICALBAR = 202,
	SDL_SCANCODE_KP_COLON = 203,
	SDL_SCANCODE_KP_HASH = 204,
	SDL_SCANCODE_KP_SPACE = 205,
	SDL_SCANCODE_KP_AT = 206,
	SDL_SCANCODE_KP_EXCLAM = 207,
	SDL_SCANCODE_KP_MEMSTORE = 208,
	SDL_SCANCODE_KP_MEMRECALL = 209,
	SDL_SCANCODE_KP_MEMCLEAR = 210,
	SDL_SCANCODE_KP_MEMADD = 211,
	SDL_SCANCODE_KP_MEMSUBTRACT = 212,
	SDL_SCANCODE_KP_MEMMULTIPLY = 213,
	SDL_SCANCODE_KP_MEMDIVIDE = 214,
	SDL_SCANCODE_KP_PLUSMINUS = 215,
	SDL_SCANCODE_KP_CLEAR = 216,
	SDL_SCANCODE_KP_CLEARENTRY = 217,
	SDL_SCANCODE_KP_BINARY = 218,
	SDL_SCANCODE_KP_OCTAL = 219,
	SDL_SCANCODE_KP_DECIMAL = 220,
	SDL_SCANCODE_KP_HEXADECIMAL = 221,
	SDL_SCANCODE_LCTRL = 224,
	SDL_SCANCODE_LSHIFT = 225,
	SDL_SCANCODE_LALT = 226,
	SDL_SCANCODE_LGUI = 227,
	SDL_SCANCODE_RCTRL = 228,
	SDL_SCANCODE_RSHIFT = 229,
	SDL_SCANCODE_RALT = 230,
	SDL_SCANCODE_RGUI = 231,
	SDL_SCANCODE_MODE = 257,
	SDL_SCANCODE_AUDIONEXT = 258,
	SDL_SCANCODE_AUDIOPREV = 259,
	SDL_SCANCODE_AUDIOSTOP = 260,
	SDL_SCANCODE_AUDIOPLAY = 261,
	SDL_SCANCODE_AUDIOMUTE = 262,
	SDL_SCANCODE_MEDIASELECT = 263,
	SDL_SCANCODE_WWW = 264,
	SDL_SCANCODE_MAIL = 265,
	SDL_SCANCODE_CALCULATOR = 266,
	SDL_SCANCODE_COMPUTER = 267,
	SDL_SCANCODE_AC_SEARCH = 268,
	SDL_SCANCODE_AC_HOME = 269,
	SDL_SCANCODE_AC_BACK = 270,
	SDL_SCANCODE_AC_FORWARD = 271,
	SDL_SCANCODE_AC_STOP = 272,
	SDL_SCANCODE_AC_REFRESH = 273,
	SDL_SCANCODE_AC_BOOKMARKS = 274,
	SDL_SCANCODE_BRIGHTNESSDOWN = 275,
	SDL_SCANCODE_BRIGHTNESSUP = 276,
	SDL_SCANCODE_DISPLAYSWITCH = 277,
	SDL_SCANCODE_KBDILLUMTOGGLE = 278,
	SDL_SCANCODE_KBDILLUMDOWN = 279,
	SDL_SCANCODE_KBDILLUMUP = 280,
	SDL_SCANCODE_EJECT = 281,
	SDL_SCANCODE_SLEEP = 282,
	SDL_SCANCODE_APP1 = 283,
	SDL_SCANCODE_APP2 = 284,
	SDL_NUM_SCANCODES = 512,
};

enum class SDL_SYSWM_TYPE : __int32
{
	SDL_SYSWM_UNKNOWN = 0,
	SDL_SYSWM_WINDOWS = 1,
	SDL_SYSWM_X11 = 2,
	SDL_SYSWM_DIRECTFB = 3,
	SDL_SYSWM_COCOA = 4,
	SDL_SYSWM_UIKIT = 5,
	SDL_SYSWM_WAYLAND = 6,
	SDL_SYSWM_MIR = 7,
	SDL_SYSWM_WINRT = 8,
	SDL_SYSWM_ANDROID = 9,
};

enum class SDL_Keymod : __int32
{
	KMOD_NONE = 0,
	KMOD_LSHIFT = 1,
	KMOD_RSHIFT = 2,
	KMOD_LCTRL = 64,
	KMOD_RCTRL = 128,
	KMOD_LALT = 256,
	KMOD_RALT = 512,
	KMOD_LGUI = 1024,
	KMOD_RGUI = 2048,
	KMOD_NUM = 4096,
	KMOD_CAPS = 8192,
	KMOD_MODE = 16384,
	KMOD_RESERVED = 32768,
};

enum class SDL_Keycode : __int32
{
	SDLK_UNKNOWN = 0,
	SDLK_BACKSPACE = 8,
	SDLK_TAB = 9,
	SDLK_RETURN = 13,
	SDLK_ESCAPE = 27,
	SDLK_SPACE = 32,
	SDLK_EXCLAIM = 33,
	SDLK_QUOTEDBL = 34,
	SDLK_HASH = 35,
	SDLK_DOLLAR = 36,
	SDLK_PERCENT = 37,
	SDLK_AMPERSAND = 38,
	SDLK_QUOTE = 39,
	SDLK_LEFTPAREN = 40,
	SDLK_RIGHTPAREN = 41,
	SDLK_ASTERISK = 42,
	SDLK_PLUS = 43,
	SDLK_COMMA = 44,
	SDLK_MINUS = 45,
	SDLK_PERIOD = 46,
	SDLK_SLASH = 47,
	SDLK_0 = 48,
	SDLK_1 = 49,
	SDLK_2 = 50,
	SDLK_3 = 51,
	SDLK_4 = 52,
	SDLK_5 = 53,
	SDLK_6 = 54,
	SDLK_7 = 55,
	SDLK_8 = 56,
	SDLK_9 = 57,
	SDLK_COLON = 58,
	SDLK_SEMICOLON = 59,
	SDLK_LESS = 60,
	SDLK_EQUALS = 61,
	SDLK_GREATER = 62,
	SDLK_QUESTION = 63,
	SDLK_AT = 64,
	SDLK_LEFTBRACKET = 91,
	SDLK_BACKSLASH = 92,
	SDLK_RIGHTBRACKET = 93,
	SDLK_CARET = 94,
	SDLK_UNDERSCORE = 95,
	SDLK_BACKQUOTE = 96,
	SDLK_a = 97,
	SDLK_b = 98,
	SDLK_c = 99,
	SDLK_d = 100,
	SDLK_e = 101,
	SDLK_f = 102,
	SDLK_g = 103,
	SDLK_h = 104,
	SDLK_i = 105,
	SDLK_j = 106,
	SDLK_k = 107,
	SDLK_l = 108,
	SDLK_m = 109,
	SDLK_n = 110,
	SDLK_o = 111,
	SDLK_p = 112,
	SDLK_q = 113,
	SDLK_r = 114,
	SDLK_s = 115,
	SDLK_t = 116,
	SDLK_u = 117,
	SDLK_v = 118,
	SDLK_w = 119,
	SDLK_x = 120,
	SDLK_y = 121,
	SDLK_z = 122,
	SDLK_DELETE = 127,
	SDLK_CAPSLOCK = 1073741881,
	SDLK_F1 = 1073741882,
	SDLK_F2 = 1073741883,
	SDLK_F3 = 1073741884,
	SDLK_F4 = 1073741885,
	SDLK_F5 = 1073741886,
	SDLK_F6 = 1073741887,
	SDLK_F7 = 1073741888,
	SDLK_F8 = 1073741889,
	SDLK_F9 = 1073741890,
	SDLK_F10 = 1073741891,
	SDLK_F11 = 1073741892,
	SDLK_F12 = 1073741893,
	SDLK_PRINTSCREEN = 1073741894,
	SDLK_SCROLLLOCK = 1073741895,
	SDLK_PAUSE = 1073741896,
	SDLK_INSERT = 1073741897,
	SDLK_HOME = 1073741898,
	SDLK_PAGEUP = 1073741899,
	SDLK_END = 1073741901,
	SDLK_PAGEDOWN = 1073741902,
	SDLK_RIGHT = 1073741903,
	SDLK_LEFT = 1073741904,
	SDLK_DOWN = 1073741905,
	SDLK_UP = 1073741906,
	SDLK_NUMLOCKCLEAR = 1073741907,
	SDLK_KP_DIVIDE = 1073741908,
	SDLK_KP_MULTIPLY = 1073741909,
	SDLK_KP_MINUS = 1073741910,
	SDLK_KP_PLUS = 1073741911,
	SDLK_KP_ENTER = 1073741912,
	SDLK_KP_1 = 1073741913,
	SDLK_KP_2 = 1073741914,
	SDLK_KP_3 = 1073741915,
	SDLK_KP_4 = 1073741916,
	SDLK_KP_5 = 1073741917,
	SDLK_KP_6 = 1073741918,
	SDLK_KP_7 = 1073741919,
	SDLK_KP_8 = 1073741920,
	SDLK_KP_9 = 1073741921,
	SDLK_KP_0 = 1073741922,
	SDLK_KP_PERIOD = 1073741923,
	SDLK_APPLICATION = 1073741925,
	SDLK_POWER = 1073741926,
	SDLK_KP_EQUALS = 1073741927,
	SDLK_F13 = 1073741928,
	SDLK_F14 = 1073741929,
	SDLK_F15 = 1073741930,
	SDLK_F16 = 1073741931,
	SDLK_F17 = 1073741932,
	SDLK_F18 = 1073741933,
	SDLK_F19 = 1073741934,
	SDLK_F20 = 1073741935,
	SDLK_F21 = 1073741936,
	SDLK_F22 = 1073741937,
	SDLK_F23 = 1073741938,
	SDLK_F24 = 1073741939,
	SDLK_EXECUTE = 1073741940,
	SDLK_HELP = 1073741941,
	SDLK_MENU = 1073741942,
	SDLK_SELECT = 1073741943,
	SDLK_STOP = 1073741944,
	SDLK_AGAIN = 1073741945,
	SDLK_UNDO = 1073741946,
	SDLK_CUT = 1073741947,
	SDLK_COPY = 1073741948,
	SDLK_PASTE = 1073741949,
	SDLK_FIND = 1073741950,
	SDLK_MUTE = 1073741951,
	SDLK_VOLUMEUP = 1073741952,
	SDLK_VOLUMEDOWN = 1073741953,
	SDLK_KP_COMMA = 1073741957,
	SDLK_KP_EQUALSAS400 = 1073741958,
	SDLK_ALTERASE = 1073741977,
	SDLK_SYSREQ = 1073741978,
	SDLK_CANCEL = 1073741979,
	SDLK_CLEAR = 1073741980,
	SDLK_PRIOR = 1073741981,
	SDLK_RETURN2 = 1073741982,
	SDLK_SEPARATOR = 1073741983,
	SDLK_OUT = 1073741984,
	SDLK_OPER = 1073741985,
	SDLK_CLEARAGAIN = 1073741986,
	SDLK_CRSEL = 1073741987,
	SDLK_EXSEL = 1073741988,
	SDLK_KP_00 = 1073742000,
	SDLK_KP_000 = 1073742001,
	SDLK_THOUSANDSSEPARATOR = 1073742002,
	SDLK_DECIMALSEPARATOR = 1073742003,
	SDLK_CURRENCYUNIT = 1073742004,
	SDLK_CURRENCYSUBUNIT = 1073742005,
	SDLK_KP_LEFTPAREN = 1073742006,
	SDLK_KP_RIGHTPAREN = 1073742007,
	SDLK_KP_LEFTBRACE = 1073742008,
	SDLK_KP_RIGHTBRACE = 1073742009,
	SDLK_KP_TAB = 1073742010,
	SDLK_KP_BACKSPACE = 1073742011,
	SDLK_KP_A = 1073742012,
	SDLK_KP_B = 1073742013,
	SDLK_KP_C = 1073742014,
	SDLK_KP_D = 1073742015,
	SDLK_KP_E = 1073742016,
	SDLK_KP_F = 1073742017,
	SDLK_KP_XOR = 1073742018,
	SDLK_KP_POWER = 1073742019,
	SDLK_KP_PERCENT = 1073742020,
	SDLK_KP_LESS = 1073742021,
	SDLK_KP_GREATER = 1073742022,
	SDLK_KP_AMPERSAND = 1073742023,
	SDLK_KP_DBLAMPERSAND = 1073742024,
	SDLK_KP_VERTICALBAR = 1073742025,
	SDLK_KP_DBLVERTICALBAR = 1073742026,
	SDLK_KP_COLON = 1073742027,
	SDLK_KP_HASH = 1073742028,
	SDLK_KP_SPACE = 1073742029,
	SDLK_KP_AT = 1073742030,
	SDLK_KP_EXCLAM = 1073742031,
	SDLK_KP_MEMSTORE = 1073742032,
	SDLK_KP_MEMRECALL = 1073742033,
	SDLK_KP_MEMCLEAR = 1073742034,
	SDLK_KP_MEMADD = 1073742035,
	SDLK_KP_MEMSUBTRACT = 1073742036,
	SDLK_KP_MEMMULTIPLY = 1073742037,
	SDLK_KP_MEMDIVIDE = 1073742038,
	SDLK_KP_PLUSMINUS = 1073742039,
	SDLK_KP_CLEAR = 1073742040,
	SDLK_KP_CLEARENTRY = 1073742041,
	SDLK_KP_BINARY = 1073742042,
	SDLK_KP_OCTAL = 1073742043,
	SDLK_KP_DECIMAL = 1073742044,
	SDLK_KP_HEXADECIMAL = 1073742045,
	SDLK_LCTRL = 1073742048,
	SDLK_LSHIFT = 1073742049,
	SDLK_LALT = 1073742050,
	SDLK_LGUI = 1073742051,
	SDLK_RCTRL = 1073742052,
	SDLK_RSHIFT = 1073742053,
	SDLK_RALT = 1073742054,
	SDLK_RGUI = 1073742055,
	SDLK_MODE = 1073742081,
	SDLK_AUDIONEXT = 1073742082,
	SDLK_AUDIOPREV = 1073742083,
	SDLK_AUDIOSTOP = 1073742084,
	SDLK_AUDIOPLAY = 1073742085,
	SDLK_AUDIOMUTE = 1073742086,
	SDLK_MEDIASELECT = 1073742087,
	SDLK_WWW = 1073742088,
	SDLK_MAIL = 1073742089,
	SDLK_CALCULATOR = 1073742090,
	SDLK_COMPUTER = 1073742091,
	SDLK_AC_SEARCH = 1073742092,
	SDLK_AC_HOME = 1073742093,
	SDLK_AC_BACK = 1073742094,
	SDLK_AC_FORWARD = 1073742095,
	SDLK_AC_STOP = 1073742096,
	SDLK_AC_REFRESH = 1073742097,
	SDLK_AC_BOOKMARKS = 1073742098,
	SDLK_BRIGHTNESSDOWN = 1073742099,
	SDLK_BRIGHTNESSUP = 1073742100,
	SDLK_DISPLAYSWITCH = 1073742101,
	SDLK_KBDILLUMTOGGLE = 1073742102,
	SDLK_KBDILLUMDOWN = 1073742103,
	SDLK_KBDILLUMUP = 1073742104,
	SDLK_EJECT = 1073742105,
	SDLK_SLEEP = 1073742106,
};

enum class SDL_HitTestResult : __int32
{
	SDL_HITTEST_NORMAL = 0,
	SDL_HITTEST_DRAGGABLE = 1,
	SDL_HITTEST_RESIZE_TOPLEFT = 2,
	SDL_HITTEST_RESIZE_TOP = 3,
	SDL_HITTEST_RESIZE_TOPRIGHT = 4,
	SDL_HITTEST_RESIZE_RIGHT = 5,
	SDL_HITTEST_RESIZE_BOTTOMRIGHT = 6,
	SDL_HITTEST_RESIZE_BOTTOM = 7,
	SDL_HITTEST_RESIZE_BOTTOMLEFT = 8,
	SDL_HITTEST_RESIZE_LEFT = 9,
};

enum class SDL_EventType : __int32
{
	SDL_FIRSTEVENT = 0,
	SDL_QUIT = 256,
	SDL_APP_TERMINATING = 257,
	SDL_APP_LOWMEMORY = 258,
	SDL_APP_WILLENTERBACKGROUND = 259,
	SDL_APP_DIDENTERBACKGROUND = 260,
	SDL_APP_WILLENTERFOREGROUND = 261,
	SDL_APP_DIDENTERFOREGROUND = 262,
	SDL_APP_UI_COVERED = 263,
	SDL_APP_SHOW_GAME_MESSAGE = 264,
	SDL_WINDOWEVENT = 512,
	SDL_SYSWMEVENT = 513,
	SDL_KEYDOWN = 768,
	SDL_KEYUP = 769,
	SDL_TEXTEDITING = 770,
	SDL_TEXTINPUT = 771,
	SDL_KEYMAPCHANGED = 772,
	SDL_MOUSEMOTION = 1024,
	SDL_MOUSEBUTTONDOWN = 1025,
	SDL_MOUSEBUTTONUP = 1026,
	SDL_MOUSEWHEEL = 1027,
	SDL_JOYAXISMOTION = 1536,
	SDL_JOYBALLMOTION = 1537,
	SDL_JOYHATMOTION = 1538,
	SDL_JOYBUTTONDOWN = 1539,
	SDL_JOYBUTTONUP = 1540,
	SDL_JOYDEVICEADDED = 1541,
	SDL_JOYDEVICEREMOVED = 1542,
	SDL_CONTROLLERAXISMOTION = 1616,
	SDL_CONTROLLERBUTTONDOWN = 1617,
	SDL_CONTROLLERBUTTONUP = 1618,
	SDL_CONTROLLERDEVICEADDED = 1619,
	SDL_CONTROLLERDEVICEREMOVED = 1620,
	SDL_CONTROLLERDEVICEREMAPPED = 1621,
	SDL_FINGERDOWN = 1792,
	SDL_FINGERUP = 1793,
	SDL_FINGERMOTION = 1794,
	SDL_DOLLARGESTURE = 2048,
	SDL_DOLLARRECORD = 2049,
	SDL_MULTIGESTURE = 2050,
	SDL_MAGNIFY = 2051,
	SDL_PAN = 2052,
	SDL_TAP = 2053,
	SDL_DOUBLETAP = 2054,
	SDL_LONGTAP = 2055,
	SDL_FLICK = 2056,
	SDL_CLIPBOARDUPDATE = 2304,
	SDL_DROPFILE = 4096,
	SDL_AUDIODEVICEADDED = 4352,
	SDL_AUDIODEVICEREMOVED = 4353,
	SDL_RENDER_TARGETS_RESET = 8192,
	SDL_RENDER_DEVICE_RESET = 8193,
	SDL_USEREVENT = 32768,
	SDL_LASTEVENT = 65535,
};

enum class RendererType : __int32
{
	RENDERER_OPENGL = 0,
	RENDERER_DX9 = 1,
	RENDERER_METAL = 2,
};

enum class EWorkshopVideoProvider : __int32
{
	k_EWorkshopVideoProviderNone = 0,
	k_EWorkshopVideoProviderYoutube = 1,
};

enum class EWorkshopFileType : __int32
{
	k_EWorkshopFileTypeFirst = 0,
	k_EWorkshopFileTypeCommunity = 0,
	k_EWorkshopFileTypeMicrotransaction = 1,
	k_EWorkshopFileTypeCollection = 2,
	k_EWorkshopFileTypeArt = 3,
	k_EWorkshopFileTypeVideo = 4,
	k_EWorkshopFileTypeScreenshot = 5,
	k_EWorkshopFileTypeGame = 6,
	k_EWorkshopFileTypeSoftware = 7,
	k_EWorkshopFileTypeConcept = 8,
	k_EWorkshopFileTypeWebGuide = 9,
	k_EWorkshopFileTypeIntegratedGuide = 10,
	k_EWorkshopFileTypeMerch = 11,
	k_EWorkshopFileTypeControllerBinding = 12,
	k_EWorkshopFileTypeSteamworksAccessInvite = 13,
	k_EWorkshopFileTypeSteamVideo = 14,
	k_EWorkshopFileTypeGameManagedItem = 15,
	k_EWorkshopFileTypeMax = 16,
};

enum class EWorkshopFileAction : __int32
{
	k_EWorkshopFileActionPlayed = 0,
	k_EWorkshopFileActionCompleted = 1,
};

enum class EWorkshopEnumerationType : __int32
{
	k_EWorkshopEnumerationTypeRankedByVote = 0,
	k_EWorkshopEnumerationTypeRecent = 1,
	k_EWorkshopEnumerationTypeTrending = 2,
	k_EWorkshopEnumerationTypeFavoritesOfFriends = 3,
	k_EWorkshopEnumerationTypeVotedByFriends = 4,
	k_EWorkshopEnumerationTypeContentByFriends = 5,
	k_EWorkshopEnumerationTypeRecentFromFollowedUsers = 6,
};

enum class EUserUGCListSortOrder : __int32
{
	k_EUserUGCListSortOrder_CreationOrderDesc = 0,
	k_EUserUGCListSortOrder_CreationOrderAsc = 1,
	k_EUserUGCListSortOrder_TitleAsc = 2,
	k_EUserUGCListSortOrder_LastUpdatedDesc = 3,
	k_EUserUGCListSortOrder_SubscriptionDateDesc = 4,
	k_EUserUGCListSortOrder_VoteScoreDesc = 5,
	k_EUserUGCListSortOrder_ForModeration = 6,
};

enum class EUserUGCList : __int32
{
	k_EUserUGCList_Published = 0,
	k_EUserUGCList_VotedOn = 1,
	k_EUserUGCList_VotedUp = 2,
	k_EUserUGCList_VotedDown = 3,
	k_EUserUGCList_WillVoteLater = 4,
	k_EUserUGCList_Favorited = 5,
	k_EUserUGCList_Subscribed = 6,
	k_EUserUGCList_UsedOrPlayed = 7,
	k_EUserUGCList_Followed = 8,
};

enum class EUGCReadAction : __int32
{
	k_EUGCRead_ContinueReadingUntilFinished = 0,
	k_EUGCRead_ContinueReading = 1,
	k_EUGCRead_Close = 2,
};

enum class EUGCQuery : __int32
{
	k_EUGCQuery_RankedByVote = 0,
	k_EUGCQuery_RankedByPublicationDate = 1,
	k_EUGCQuery_AcceptedForGameRankedByAcceptanceDate = 2,
	k_EUGCQuery_RankedByTrend = 3,
	k_EUGCQuery_FavoritedByFriendsRankedByPublicationDate = 4,
	k_EUGCQuery_CreatedByFriendsRankedByPublicationDate = 5,
	k_EUGCQuery_RankedByNumTimesReported = 6,
	k_EUGCQuery_CreatedByFollowedUsersRankedByPublicationDate = 7,
	k_EUGCQuery_NotYetRated = 8,
	k_EUGCQuery_RankedByTotalVotesAsc = 9,
	k_EUGCQuery_RankedByVotesUp = 10,
	k_EUGCQuery_RankedByTextSearch = 11,
	k_EUGCQuery_RankedByTotalUniqueSubscriptions = 12,
	k_EUGCQuery_RankedByPlaytimeTrend = 13,
	k_EUGCQuery_RankedByTotalPlaytime = 14,
	k_EUGCQuery_RankedByAveragePlaytimeTrend = 15,
	k_EUGCQuery_RankedByLifetimeAveragePlaytime = 16,
	k_EUGCQuery_RankedByPlaytimeSessionsTrend = 17,
	k_EUGCQuery_RankedByLifetimePlaytimeSessions = 18,
};

enum class EUGCMatchingUGCType : __int32
{
	k_EUGCMatchingUGCType_Items = 0,
	k_EUGCMatchingUGCType_Items_Mtx = 1,
	k_EUGCMatchingUGCType_Items_ReadyToUse = 2,
	k_EUGCMatchingUGCType_Collections = 3,
	k_EUGCMatchingUGCType_Artwork = 4,
	k_EUGCMatchingUGCType_Videos = 5,
	k_EUGCMatchingUGCType_Screenshots = 6,
	k_EUGCMatchingUGCType_AllGuides = 7,
	k_EUGCMatchingUGCType_WebGuides = 8,
	k_EUGCMatchingUGCType_IntegratedGuides = 9,
	k_EUGCMatchingUGCType_UsableInGame = 10,
	k_EUGCMatchingUGCType_ControllerBindings = 11,
	k_EUGCMatchingUGCType_GameManagedItems = 12,
	k_EUGCMatchingUGCType_All = -1,
};

enum class EUGCContentDescriptorID : __int32
{
	k_EUGCContentDescriptor_NudityOrSexualContent = 1,
	k_EUGCContentDescriptor_FrequentViolenceOrGore = 2,
	k_EUGCContentDescriptor_AdultOnlySexualContent = 3,
	k_EUGCContentDescriptor_GratuitousSexualContent = 4,
	k_EUGCContentDescriptor_AnyMatureContent = 5,
};

enum class EResult : __int32
{
	k_EResultNone = 0,
	k_EResultOK = 1,
	k_EResultFail = 2,
	k_EResultNoConnection = 3,
	k_EResultInvalidPassword = 5,
	k_EResultLoggedInElsewhere = 6,
	k_EResultInvalidProtocolVer = 7,
	k_EResultInvalidParam = 8,
	k_EResultFileNotFound = 9,
	k_EResultBusy = 10,
	k_EResultInvalidState = 11,
	k_EResultInvalidName = 12,
	k_EResultInvalidEmail = 13,
	k_EResultDuplicateName = 14,
	k_EResultAccessDenied = 15,
	k_EResultTimeout = 16,
	k_EResultBanned = 17,
	k_EResultAccountNotFound = 18,
	k_EResultInvalidSteamID = 19,
	k_EResultServiceUnavailable = 20,
	k_EResultNotLoggedOn = 21,
	k_EResultPending = 22,
	k_EResultEncryptionFailure = 23,
	k_EResultInsufficientPrivilege = 24,
	k_EResultLimitExceeded = 25,
	k_EResultRevoked = 26,
	k_EResultExpired = 27,
	k_EResultAlreadyRedeemed = 28,
	k_EResultDuplicateRequest = 29,
	k_EResultAlreadyOwned = 30,
	k_EResultIPNotFound = 31,
	k_EResultPersistFailed = 32,
	k_EResultLockingFailed = 33,
	k_EResultLogonSessionReplaced = 34,
	k_EResultConnectFailed = 35,
	k_EResultHandshakeFailed = 36,
	k_EResultIOFailure = 37,
	k_EResultRemoteDisconnect = 38,
	k_EResultShoppingCartNotFound = 39,
	k_EResultBlocked = 40,
	k_EResultIgnored = 41,
	k_EResultNoMatch = 42,
	k_EResultAccountDisabled = 43,
	k_EResultServiceReadOnly = 44,
	k_EResultAccountNotFeatured = 45,
	k_EResultAdministratorOK = 46,
	k_EResultContentVersion = 47,
	k_EResultTryAnotherCM = 48,
	k_EResultPasswordRequiredToKickSession = 49,
	k_EResultAlreadyLoggedInElsewhere = 50,
	k_EResultSuspended = 51,
	k_EResultCancelled = 52,
	k_EResultDataCorruption = 53,
	k_EResultDiskFull = 54,
	k_EResultRemoteCallFailed = 55,
	k_EResultPasswordUnset = 56,
	k_EResultExternalAccountUnlinked = 57,
	k_EResultPSNTicketInvalid = 58,
	k_EResultExternalAccountAlreadyLinked = 59,
	k_EResultRemoteFileConflict = 60,
	k_EResultIllegalPassword = 61,
	k_EResultSameAsPreviousValue = 62,
	k_EResultAccountLogonDenied = 63,
	k_EResultCannotUseOldPassword = 64,
	k_EResultInvalidLoginAuthCode = 65,
	k_EResultAccountLogonDeniedNoMail = 66,
	k_EResultHardwareNotCapableOfIPT = 67,
	k_EResultIPTInitError = 68,
	k_EResultParentalControlRestricted = 69,
	k_EResultFacebookQueryError = 70,
	k_EResultExpiredLoginAuthCode = 71,
	k_EResultIPLoginRestrictionFailed = 72,
	k_EResultAccountLockedDown = 73,
	k_EResultAccountLogonDeniedVerifiedEmailRequired = 74,
	k_EResultNoMatchingURL = 75,
	k_EResultBadResponse = 76,
	k_EResultRequirePasswordReEntry = 77,
	k_EResultValueOutOfRange = 78,
	k_EResultUnexpectedError = 79,
	k_EResultDisabled = 80,
	k_EResultInvalidCEGSubmission = 81,
	k_EResultRestrictedDevice = 82,
	k_EResultRegionLocked = 83,
	k_EResultRateLimitExceeded = 84,
	k_EResultAccountLoginDeniedNeedTwoFactor = 85,
	k_EResultItemDeleted = 86,
	k_EResultAccountLoginDeniedThrottle = 87,
	k_EResultTwoFactorCodeMismatch = 88,
	k_EResultTwoFactorActivationCodeMismatch = 89,
	k_EResultAccountAssociatedToMultiplePartners = 90,
	k_EResultNotModified = 91,
	k_EResultNoMobileDevice = 92,
	k_EResultTimeNotSynced = 93,
	k_EResultSmsCodeFailed = 94,
	k_EResultAccountLimitExceeded = 95,
	k_EResultAccountActivityLimitExceeded = 96,
	k_EResultPhoneActivityLimitExceeded = 97,
	k_EResultRefundToWallet = 98,
	k_EResultEmailSendFailure = 99,
	k_EResultNotSettled = 100,
	k_EResultNeedCaptcha = 101,
	k_EResultGSLTDenied = 102,
	k_EResultGSOwnerDenied = 103,
	k_EResultInvalidItemType = 104,
	k_EResultIPBanned = 105,
	k_EResultGSLTExpired = 106,
	k_EResultInsufficientFunds = 107,
	k_EResultTooManyPending = 108,
	k_EResultNoSiteLicensesFound = 109,
	k_EResultWGNetworkSendExceeded = 110,
	k_EResultAccountNotFriends = 111,
	k_EResultLimitedUserAccount = 112,
	k_EResultCantRemoveItem = 113,
	k_EResultAccountDeleted = 114,
	k_EResultExistingUserCancelledLicense = 115,
	k_EResultCommunityCooldown = 116,
};

enum class ERemoteStoragePublishedFileVisibility : __int32
{
	k_ERemoteStoragePublishedFileVisibilityPublic = 0,
	k_ERemoteStoragePublishedFileVisibilityFriendsOnly = 1,
	k_ERemoteStoragePublishedFileVisibilityPrivate = 2,
	k_ERemoteStoragePublishedFileVisibilityUnlisted = 3,
};

enum class ERemoteStoragePlatform : __int32
{
	k_ERemoteStoragePlatformNone = 0,
	k_ERemoteStoragePlatformWindows = 1,
	k_ERemoteStoragePlatformOSX = 2,
	k_ERemoteStoragePlatformPS3 = 4,
	k_ERemoteStoragePlatformLinux = 8,
	k_ERemoteStoragePlatformSwitch = 16,
	k_ERemoteStoragePlatformAndroid = 32,
	k_ERemoteStoragePlatformIOS = 64,
	k_ERemoteStoragePlatformAll = -1,
};

enum class ERemoteStorageLocalFileChange : __int32
{
	k_ERemoteStorageLocalFileChange_Invalid = 0,
	k_ERemoteStorageLocalFileChange_FileUpdated = 1,
	k_ERemoteStorageLocalFileChange_FileDeleted = 2,
};

enum class ERemoteStorageFilePathType : __int32
{
	k_ERemoteStorageFilePathType_Invalid = 0,
	k_ERemoteStorageFilePathType_Absolute = 1,
	k_ERemoteStorageFilePathType_APIFilename = 2,
};

enum class ELeaderboardUploadScoreMethod : __int32
{
	k_ELeaderboardUploadScoreMethodNone = 0,
	k_ELeaderboardUploadScoreMethodKeepBest = 1,
	k_ELeaderboardUploadScoreMethodForceUpdate = 2,
};

enum class ELeaderboardSortMethod : __int32
{
	k_ELeaderboardSortMethodNone = 0,
	k_ELeaderboardSortMethodAscending = 1,
	k_ELeaderboardSortMethodDescending = 2,
};

enum class ELeaderboardDisplayType : __int32
{
	k_ELeaderboardDisplayTypeNone = 0,
	k_ELeaderboardDisplayTypeNumeric = 1,
	k_ELeaderboardDisplayTypeTimeSeconds = 2,
	k_ELeaderboardDisplayTypeTimeMilliSeconds = 3,
};

enum class ELeaderboardDataRequest : __int32
{
	k_ELeaderboardDataRequestGlobal = 0,
	k_ELeaderboardDataRequestGlobalAroundUser = 1,
	k_ELeaderboardDataRequestFriends = 2,
	k_ELeaderboardDataRequestUsers = 3,
};

enum class EItemUpdateStatus : __int32
{
	k_EItemUpdateStatusInvalid = 0,
	k_EItemUpdateStatusPreparingConfig = 1,
	k_EItemUpdateStatusPreparingContent = 2,
	k_EItemUpdateStatusUploadingContent = 3,
	k_EItemUpdateStatusUploadingPreviewFile = 4,
	k_EItemUpdateStatusCommittingChanges = 5,
};

enum class EItemStatistic : __int32
{
	k_EItemStatistic_NumSubscriptions = 0,
	k_EItemStatistic_NumFavorites = 1,
	k_EItemStatistic_NumFollowers = 2,
	k_EItemStatistic_NumUniqueSubscriptions = 3,
	k_EItemStatistic_NumUniqueFavorites = 4,
	k_EItemStatistic_NumUniqueFollowers = 5,
	k_EItemStatistic_NumUniqueWebsiteViews = 6,
	k_EItemStatistic_ReportScore = 7,
	k_EItemStatistic_NumSecondsPlayed = 8,
	k_EItemStatistic_NumPlaytimeSessions = 9,
	k_EItemStatistic_NumComments = 10,
	k_EItemStatistic_NumSecondsPlayedDuringTimePeriod = 11,
	k_EItemStatistic_NumPlaytimeSessionsDuringTimePeriod = 12,
};

enum class EItemPreviewType : __int32
{
	k_EItemPreviewType_Image = 0,
	k_EItemPreviewType_YouTubeVideo = 1,
	k_EItemPreviewType_Sketchfab = 2,
	k_EItemPreviewType_EnvironmentMap_HorizontalCross = 3,
	k_EItemPreviewType_EnvironmentMap_LatLong = 4,
	k_EItemPreviewType_ReservedMax = 255,
};

enum class EEex_ScriptingObject : __int32
{
	ATTACKER = 0,
	ORDERED_BY = 1,
	HITTER = 2,
	HELP = 3,
	TRIGGER = 4,
	SEEN = 5,
	TALKED_TO = 6,
	HEARD = 7,
	SUMMONED_BY = 8,
	KILLED = 9,
};

enum class EEex_MatchObjectFlags : __int32
{
	IGNORE_LOS = 1,
	MATCH_NON_SPRITES = 2,
	IGNORE_INVISIBLE = 4,
	MATCH_INVISIBLE = 8,
	MATCH_SLEEPING = 16,
	MATCH_DEAD = 32,
	MATCH_BACKLIST = 64,
	PRIORITIZE_BACKLIST = 128,
	MATCH_ONLY_BACKLIST = 256,
	FARTHEST = 512,
};

enum class EEex_HookIntegrityWatchdogRegister : __int32
{
	RAX = 1,
	RBX = 2,
	RCX = 4,
	RDX = 8,
	RBP = 16,
	RSP = 32,
	RSI = 64,
	RDI = 128,
	R8 = 256,
	R9 = 512,
	R10 = 1024,
	R11 = 2048,
	R12 = 65536,
	R13 = 131072,
	R14 = 262144,
	R15 = 524288,
};

enum class DrawTone : __int32
{
	DRAW_TONE_NORMAL = 0,
	DRAW_TONE_GREY = 1,
	DRAW_TONE_SEPIA = 2,
	DRAW_TONE_YUV = 3,
	DRAW_TONE_YUV_GREY = 4,
	DRAW_TONE_SPRITE = 5,
	DRAW_TONE_FONT = 6,
	DRAW_TONE_SELECT = 7,
	DRAW_TONE_SEAM = 8,
};

enum class DrawMode : __int32
{
	DRAW_POINTS = 0,
	DRAW_LINES = 1,
	DRAW_TRIANGLES = 2,
	DRAW_TRIANGLE_STRIP = 3,
};

enum class DrawFilter : __int32
{
	DRAW_NEAREST = 9728,
	DRAW_LINEAR = 9729,
};

enum class DrawFeature : __int32
{
	DRAW_TEXTURE_2D = 3553,
	DRAW_BLEND = 3042,
	DRAW_SCISSOR_TEST = 3089,
	DRAW_RENDER_YUV = 3090,
};

enum class DrawBlend : __int32
{
	DRAW_ZERO = 0,
	DRAW_ONE = 1,
	DRAW_DST_COLOR = 2,
	DRAW_SRC_COLOR = 3,
	DRAW_ONE_MINUS_DST_COLOR = 4,
	DRAW_ONE_MINUS_SRC_COLOR = 5,
	DRAW_SRC_ALPHA = 6,
	DRAW_ONE_MINUS_SRC_ALPHA = 7,
	DRAW_DST_ALPHA = 8,
	DRAW_ONE_MINUS_DST_ALPHA = 9,
};

enum class DepthLockState : __int32
{
	DEPTH_LOCKED_HARD = 0,
	DEPTH_LOCKED_SOFT = 1,
	DEPTH_UNLOCKED = 2,
};

enum class DP_ProviderID : __int32
{
	DP_PROVIDER_NONE = 0,
	DP_PROVIDER_TCPIP = 1,
	DP_PROVIDER_JINGLE = 2,
	DP_PROVIDER_GAMEKIT = 3,
};

enum class DP_EventType : __int32
{
	DP_EVENT_TYPE_NONE = 0,
	DP_EVENT_TYPE_CONNECT = 1,
	DP_EVENT_TYPE_DISCONNECT = 2,
	DP_EVENT_TYPE_RECEIVE = 3,
};

enum class CScreenCreateCharStep : __int32
{
	CSCREENCREATECHAR_STEP_GENDER = 0,
	CSCREENCREATECHAR_STEP_PORTRAIT = 1,
	CSCREENCREATECHAR_STEP_CUSTOMPORTRAITS = 2,
	CSCREENCREATECHAR_STEP_RACE = 3,
	CSCREENCREATECHAR_STEP_CLASS = 4,
	CSCREENCREATECHAR_STEP_MULTICLASS = 5,
	CSCREENCREATECHAR_STEP_KIT = 6,
	CSCREENCREATECHAR_STEP_ALIGNMENT = 7,
	CSCREENCREATECHAR_STEP_ABILITIES = 8,
	CSCREENCREATECHAR_STEP_SKILLS = 9,
	CSCREENCREATECHAR_STEP_HATEDRACE = 10,
	CSCREENCREATECHAR_STEP_CHOOSE_MAGE = 11,
	CSCREENCREATECHAR_STEP_MEMORIZE_MAGE = 12,
	CSCREENCREATECHAR_STEP_MEMORIZE_PRIEST = 13,
	CSCREENCREATECHAR_STEP_PROFICIENCIES = 14,
	CSCREENCREATECHAR_STEP_APPEARANCE = 15,
	CSCREENCREATECHAR_STEP_CUSTOMSOUNDS = 16,
	CSCREENCREATECHAR_STEP_NAME = 17,
	CSCREENCREATECHAR_STEP_DONE = 18,
	CSCREENCREATECHAR_STEP_IMPORT = 19,
	CSCREENCREATECHAR_STEP_EXPORT = 20,
	CSCREENCREATECHAR_STEP_BIOGRAPHY = 21,
	CSCREENCREATECHAR_STEP_PREROLL = 22,
	CSCREENCREATECHAR_STEP_ERROR_MESSAGE = 23,
	CSCREENCREATECHAR_STEP_DUALCLASS_CLASS = 24,
	CSCREENCREATECHAR_STEP_DUALCLASS_PROFICIENCIES = 25,
	CSCREENCREATECHAR_STEP_DUALCLASS_CHOOSE_MAGE = 26,
	CSCREENCREATECHAR_STEP_DUALCLASS_DONE = 27,
	CSCREENCREATECHAR_STEP_LEVELUP_PROFICIENCIES = 28,
	CSCREENCREATECHAR_STEP_LEVELUP_HIGH_LEVEL_ABILITIES = 29,
};

enum class CGameJournalEntryFlag : __int32
{
	CGJEOpen = 0,
	CGJEClosed = 1,
	CGJEInUse = 2,
};

enum class CButtonType : __int32
{
	BARD_SONG = 2,
	CAST_SPELL = 3,
	FIND_TRAPS = 4,
	TALK = 5,
	GUARD = 7,
	ATTACK = 8,
	SPECIAL_ABILITIES = 10,
	STEALTH = 11,
	THIEVING = 12,
	TURN_UNDEAD = 13,
	USE_ITEM = 14,
	STOP = 15,
	QUICK_ITEM_1 = 21,
	QUICK_ITEM_2 = 22,
	QUICK_ITEM_3 = 23,
	QUICK_SPELL_1 = 24,
	QUICK_SPELL_2 = 25,
	QUICK_SPELL_3 = 26,
	QUICK_WEAPON_1 = 27,
	QUICK_WEAPON_2 = 28,
	QUICK_WEAPON_3 = 29,
	QUICK_WEAPON_4 = 30,
	NONE = 100,
};

struct _730FDA81411627D18117760CFDFC5D48
{
	unsigned __int32 program : 4;
	unsigned __int32 mode : 2;
	unsigned __int32 projection : 2;
	unsigned __int32 blending : 1;
	unsigned __int32 srcBlend : 4;
	unsigned __int32 dstBlend : 4;
	unsigned __int32 tone : 3;
	unsigned __int32 scissor : 1;
	unsigned __int32 texture : 9;

	_730FDA81411627D18117760CFDFC5D48() = delete;
};

struct _6B279AA1C7A281E7C97E085DB9F2DFBB
{
	__int32 move : 1;
	__int32 left : 1;
	__int32 right : 1;
	__int32 top : 1;
	__int32 bottom : 1;

	_6B279AA1C7A281E7C97E085DB9F2DFBB() = delete;
};

struct CSteamID
{
	union SteamID_t
	{
		struct SteamIDComponent_t
		{
			unsigned __int32 m_unAccountID : 32;
			unsigned __int32 m_unAccountInstance : 20;
			unsigned __int32 m_EAccountType : 4;
			__int32 m_EUniverse : 8;

			SteamIDComponent_t() = delete;
		};

		CSteamID::SteamID_t::SteamIDComponent_t m_comp;
		unsigned __int64 m_unAll64Bits;

		SteamID_t() = delete;
	};

	CSteamID::SteamID_t m_steamid;

	CSteamID() = delete;
};

enum class VertListType : __int8
{
	LIST_FRONT = 0,
	LIST_BACK = 1,
	LIST_FLIGHT = 2,
	LIST_UNDER = 3,
};

struct VRAM_FLAGS
{
	unsigned __int8 bVRamUpdated : 1;

	VRAM_FLAGS() = delete;
};

struct TILE_CODE
{
	unsigned __int8 tileNW;
	unsigned __int8 tileNE;
	unsigned __int8 tileSW;
	unsigned __int8 tileSE;

	TILE_CODE() = delete;
};

struct SDL_version
{
	unsigned __int8 major;
	unsigned __int8 minor;
	unsigned __int8 patch;

	SDL_version() = delete;
};

struct SDL_MessageBoxColor
{
	unsigned __int8 r;
	unsigned __int8 g;
	unsigned __int8 b;

	SDL_MessageBoxColor() = delete;
};

struct SDL_Color
{
	unsigned __int8 r;
	unsigned __int8 g;
	unsigned __int8 b;
	unsigned __int8 a;

	SDL_Color() = delete;
};

union SDL_WindowShapeParams
{
	unsigned __int8 binarizationCutoff;
	SDL_Color colorKey;

	SDL_WindowShapeParams() = delete;
};

struct SDL_WindowShapeMode
{
	WindowShapeMode mode;
	SDL_WindowShapeParams parameters;

	SDL_WindowShapeMode() = delete;
};

struct CVisibilityMapEllipse
{
	__int16 m_nXExploreRange;
	__int16 m_nYExploreRange;
	unsigned __int8* m_pXEllipsePts;
	unsigned __int8* m_pYEllipsePts;
	unsigned __int8 m_nXPtsSize;
	unsigned __int8 m_nYPtsSize;

	CVisibilityMapEllipse() = delete;
};

enum class CGameObjectType : __int8
{
	NONE = 0,
	AIBASE = 1,
	SOUND = 16,
	CONTAINER = 17,
	SPAWNING = 32,
	DOOR = 33,
	STATIC = 48,
	SPRITE = 49,
	OBJECT_MARKER = 64,
	TRIGGER = 65,
	TILED_OBJECT = 81,
	TEMPORAL = 96,
	AREA_AI = 97,
	FIREBALL = 112,
	GAME_AI = 113,
};

struct CColorRange
{
	unsigned __int8 m_range;
	unsigned __int8 m_color;

	CColorRange() = delete;
};

struct SubmitItemUpdateResult_t
{
	EResult m_eResult;
	bool m_bUserNeedsToAcceptWorkshopLegalAgreement;
	unsigned __int64 m_nPublishedFileId;

	SubmitItemUpdateResult_t() = delete;
};

struct CreateItemResult_t
{
	EResult m_eResult;
	unsigned __int64 m_nPublishedFileId;
	bool m_bUserNeedsToAcceptWorkshopLegalAgreement;

	CreateItemResult_t() = delete;
};

struct _D98D369160A0DDA2B95F5D0F301081BB
{
	byte lhs;
	byte nrhs;
	unsigned __int8 lhs_2;
	unsigned __int8 nrhs_2;

	_D98D369160A0DDA2B95F5D0F301081BB() = delete;
};

union _DEC82102868918D992B707FF755C8272
{
	float y;
	float g;

	_DEC82102868918D992B707FF755C8272() = delete;
};

union _DCA4A7CF5EA786B859D71FBD4D5071B1
{
	float z;
	float b;

	_DCA4A7CF5EA786B859D71FBD4D5071B1() = delete;
};

union _982F841FE54CFF99ACD9FF52992C4925
{
	float w;
	float a;

	_982F841FE54CFF99ACD9FF52992C4925() = delete;
};

union _872C6102D0359DAE2EF3C8EA2BA4F27D
{
	float x;
	float r;

	_872C6102D0359DAE2EF3C8EA2BA4F27D() = delete;
};

enum class importStateType : __int32
{
	Character = 0,
	Game = 1,
	CharacterFromGame = 2,
	GameInvalid = 3,
	PartyFromGame = 4,
};

struct glyphHashEntry_t
{
	int key;
	int glyphIndex;

	glyphHashEntry_t() = delete;
};

struct glyphAdvance_t
{
	int numGlyphAdvanceItems;
	int* glyphAdvances;

	glyphAdvance_t() = delete;
};

struct frameTableEntry_st
{
	struct _anonymous_tag_
	{
		struct v2_t
		{
			__int16 nQuadStart;
			__int16 nQuadCount;

			v2_t() = delete;
		};

		_anonymous_tag_() = delete;
	};

	union _88802FF52EC9F765D08A1F200C158D49
	{
		unsigned int nOffset;
		frameTableEntry_st::_anonymous_tag_::v2_t v2;

		_88802FF52EC9F765D08A1F200C158D49() = delete;
	};

	typedef _88802FF52EC9F765D08A1F200C158D49 frameTableEntryVersion_t;

	unsigned __int16 nWidth;
	unsigned __int16 nHeight;
	__int16 nCenterX;
	__int16 nCenterY;
	frameTableEntry_st::_88802FF52EC9F765D08A1F200C158D49 ___u4;

	frameTableEntry_st() = delete;
};

struct file_t
{
	int fd;
	int fm;
	int fs;
	int zo;
	int zs;

	file_t() = delete;
};

union drawState_t
{
	_730FDA81411627D18117760CFDFC5D48 __s0;
	int all;

	drawState_t() = delete;
};

struct drawCmd_t
{
	drawState_t state;
	int primStart;
	int primCount;

	drawCmd_t() = delete;
};

struct d3dvertex_t
{
	float x;
	float y;
	float z;
	unsigned int c;
	float s;
	float t;
	float s1;
	float t1;

	d3dvertex_t() = delete;
};

struct cnetworkwindow_queueentry_st
{
	int dpIDFrom;
	int dpIDTo;
	unsigned __int8* pInfo;
	unsigned int dwSize;
	unsigned int dwFlags;

	cnetworkwindow_queueentry_st() = delete;
};

struct bamHeader_st
{
	unsigned int nFileType;
	unsigned int nFileVersion;
	unsigned __int16 nFrames;
	unsigned __int8 nSequences;
	unsigned __int8 nTransparentColor;
	unsigned int nTableOffset;
	unsigned int nPaletteOffset;
	unsigned int nFrameListOffset;

	bamHeader_st() = delete;
};

struct adjustmentData_t
{
	int maxAscent;
	int maxDescent;
};

struct _EdgeDescription
{
	_EdgeDescription* pNextEdge;
	int x;
	int nStartY;
	int nXDirection;
	int nXIncrement;
	int nErrTerm;
	int nErrTermAdjUp;
	int nErrTermAdjDown;
	int nCount;

	_EdgeDescription() = delete;
};

struct _EAXPRESET
{
	unsigned int dwEnvironment;
	float fVolume;
	float fDecay;
	float fDamping;

	_EAXPRESET() = delete;
};

struct CSoundProperties
{
	_EAXPRESET m_iEAXpreset;

	CSoundProperties() = delete;
};

struct WED_WedHeader_st
{
	unsigned int nFileType;
	unsigned int nFileVersion;
	unsigned int nLayers;
	unsigned int nTiledObjects;
	unsigned int nOffsetToLayerHeaders;
	unsigned int nOffsetToPolyHeader;
	unsigned int nOffsetToTiledObjects;
	unsigned int nOffsetToObjectTileList;
	unsigned __int16 nVisiblityRange;
	unsigned __int16 nChanceOfRain;
	unsigned __int16 nChanceOfFog;
	unsigned __int16 nChanceOfSnow;
	unsigned int dwFlags;

	WED_WedHeader_st() = delete;
};

#pragma pack(push, 1)
struct WED_PolyList_st
{
	unsigned int nStartingPoint;
	unsigned int nNumPoints;
	unsigned __int8 nType;
	unsigned __int8 nHeight;
	unsigned __int16 nLeft;
	unsigned __int16 nRight;
	unsigned __int16 nTop;
	unsigned __int16 nBottom;

	WED_PolyList_st() = delete;
};
#pragma pack(pop)

struct WED_PolyHeader_st
{
	unsigned int nPolys;
	unsigned int nOffsetToPolyList;
	unsigned int nOffsetToPointList;
	unsigned int nOffsetToScreenSectionList;
	unsigned int nOffsetToScreenPolyList;

	WED_PolyHeader_st() = delete;
};

#pragma pack(push, 1)
struct WAV_Header
{
	unsigned __int16 wFormatTag;
	unsigned __int16 nChannels;
	unsigned int nSamplesPerSec;
	unsigned int nAvgBytesPerSec;
	unsigned __int16 nBlockAlign;
	unsigned __int16 wBitsPerSample;
	unsigned __int16 cbSize;

	WAV_Header() = delete;
};
#pragma pack(pop)

struct UI_Header_st
{
	unsigned int nFileType;
	unsigned int nFileVersion;
	unsigned int nPanels;
	unsigned int nOffsetToControlTable;
	unsigned int nOffsetToPanelTable;

	UI_Header_st() = delete;
};

struct UI_ControlTableEntry_st
{
	unsigned int nControlOffset;
	unsigned int nControlSize;

	UI_ControlTableEntry_st() = delete;
};

struct SteamParamStringArray_t
{
	const char** m_ppStrings;
	int m_nNumStrings;

	SteamParamStringArray_t() = delete;
};

struct SDL_WindowShaper
{
	SDL_Window* window;
	unsigned int userx;
	unsigned int usery;
	SDL_WindowShapeMode mode;
	SDL_bool hasshape;
	void* driverdata;

	SDL_WindowShaper() = delete;
};

struct SDL_WindowEvent
{
	unsigned int type;
	unsigned int timestamp;
	unsigned int windowID;
	unsigned __int8 event;
	unsigned __int8 padding1;
	unsigned __int8 padding2;
	unsigned __int8 padding3;
	int data1;
	int data2;

	SDL_WindowEvent() = delete;
};

struct SDL_UserEvent
{
	unsigned int type;
	unsigned int timestamp;
	unsigned int windowID;
	int code;
	void* data1;
	void* data2;

	SDL_UserEvent() = delete;
};

struct SDL_TouchFingerEvent
{
	unsigned int type;
	unsigned int timestamp;
	__int64 touchId;
	__int64 fingerId;
	float x;
	float y;
	float dx;
	float dy;
	float pressure;

	SDL_TouchFingerEvent() = delete;
};

struct SDL_SysWMmsg
{
	union _D45E198607189331C405A91C30AA5FD3
	{
		struct _8AFE4138E477CC14E68A17A1D8C9DE9B
		{
			HWND__* hwnd;
			unsigned int msg;
			unsigned __int64 wParam;
			__int64 lParam;

			_8AFE4138E477CC14E68A17A1D8C9DE9B() = delete;
		};

		SDL_SysWMmsg::_D45E198607189331C405A91C30AA5FD3::_8AFE4138E477CC14E68A17A1D8C9DE9B win;
		int dummy;

		_D45E198607189331C405A91C30AA5FD3() = delete;
	};

	SDL_version version;
	SDL_SYSWM_TYPE subsystem;
	SDL_SysWMmsg::_D45E198607189331C405A91C30AA5FD3 msg;

	SDL_SysWMmsg() = delete;
};

struct SDL_SysWMinfo
{
	union info_t
	{
		struct win_t
		{
			HWND__* window;
			HDC__* hdc;

			win_t() = delete;
		};

		SDL_SysWMinfo::info_t::win_t win;
		int dummy;

		info_t() = delete;
	};

	SDL_version version;
	SDL_SYSWM_TYPE subsystem;
	SDL_SysWMinfo::info_t info;

	SDL_SysWMinfo() = delete;
};

struct SDL_SysWMEvent
{
	unsigned int type;
	unsigned int timestamp;
	SDL_SysWMmsg* msg;

	SDL_SysWMEvent() = delete;
};

struct SDL_ShapeDriver
{
	SDL_WindowShaper* (__fastcall *CreateShaper)(SDL_Window*);
	int (__fastcall *SetWindowShape)(SDL_WindowShaper*, SDL_Surface*, SDL_WindowShapeMode*);
	int (__fastcall *ResizeWindowShape)(SDL_Window*);

	SDL_ShapeDriver() = delete;
};

struct SDL_QuitEvent
{
	unsigned int type;
	unsigned int timestamp;

	SDL_QuitEvent() = delete;
};

struct SDL_Palette
{
	int ncolors;
	SDL_Color* colors;
	unsigned int version;
	int refcount;

	SDL_Palette() = delete;
};

struct SDL_MultiGestureEvent
{
	unsigned int type;
	unsigned int timestamp;
	__int64 touchId;
	float dTheta;
	float dDist;
	float x;
	float y;
	unsigned __int16 numFingers;
	unsigned __int16 padding;

	SDL_MultiGestureEvent() = delete;
};

struct SDL_MouseWheelEvent
{
	unsigned int type;
	unsigned int timestamp;
	unsigned int windowID;
	unsigned int which;
	int x;
	int y;
	unsigned int direction;

	SDL_MouseWheelEvent() = delete;
};

struct SDL_MouseMotionEvent
{
	unsigned int type;
	unsigned int timestamp;
	unsigned int windowID;
	unsigned int which;
	unsigned int state;
	int x;
	int y;
	int xrel;
	int yrel;

	SDL_MouseMotionEvent() = delete;
};

struct SDL_MouseButtonEvent
{
	unsigned int type;
	unsigned int timestamp;
	unsigned int windowID;
	unsigned int which;
	unsigned __int8 button;
	unsigned __int8 state;
	unsigned __int8 clicks;
	unsigned __int8 padding1;
	int x;
	int y;

	SDL_MouseButtonEvent() = delete;
};

struct SDL_MessageBoxData
{
	unsigned int flags;
	SDL_Window* window;
	const char* title;
	const char* message;
	int numbuttons;
	const SDL_MessageBoxButtonData* buttons;
	const SDL_MessageBoxColorScheme* colorScheme;

	SDL_MessageBoxData() = delete;
};

struct SDL_MessageBoxButtonData
{
	unsigned int flags;
	int buttonid;
	const char* text;

	SDL_MessageBoxButtonData() = delete;
};

struct SDL_Keysym
{
	SDL_Scancode scancode;
	SDL_Keycode sym;
	unsigned __int16 mod;
	unsigned int unused;

	SDL_Keysym() = delete;
};

struct SDL_KeyboardEvent
{
	unsigned int type;
	unsigned int timestamp;
	unsigned int windowID;
	unsigned __int8 state;
	unsigned __int8 repeat;
	unsigned __int8 padding2;
	unsigned __int8 padding3;
	SDL_Keysym keysym;

	SDL_KeyboardEvent() = delete;
};

struct SDL_JoyHatEvent
{
	unsigned int type;
	unsigned int timestamp;
	int which;
	unsigned __int8 hat;
	unsigned __int8 value;
	unsigned __int8 padding1;
	unsigned __int8 padding2;

	SDL_JoyHatEvent() = delete;
};

struct SDL_JoyDeviceEvent
{
	unsigned int type;
	unsigned int timestamp;
	int which;

	SDL_JoyDeviceEvent() = delete;
};

struct SDL_JoyButtonEvent
{
	unsigned int type;
	unsigned int timestamp;
	int which;
	unsigned __int8 button;
	unsigned __int8 state;
	unsigned __int8 padding1;
	unsigned __int8 padding2;

	SDL_JoyButtonEvent() = delete;
};

struct SDL_JoyBallEvent
{
	unsigned int type;
	unsigned int timestamp;
	int which;
	unsigned __int8 ball;
	unsigned __int8 padding1;
	unsigned __int8 padding2;
	unsigned __int8 padding3;
	__int16 xrel;
	__int16 yrel;

	SDL_JoyBallEvent() = delete;
};

struct SDL_JoyAxisEvent
{
	unsigned int type;
	unsigned int timestamp;
	int which;
	unsigned __int8 axis;
	unsigned __int8 padding1;
	unsigned __int8 padding2;
	unsigned __int8 padding3;
	__int16 value;
	unsigned __int16 padding4;

	SDL_JoyAxisEvent() = delete;
};

struct SDL_GLDriverData
{
	SDL_bool HAS_WGL_ARB_pixel_format;
	SDL_bool HAS_WGL_EXT_swap_control_tear;
	SDL_bool HAS_WGL_EXT_create_context_es2_profile;
	SDL_bool HAS_WGL_ARB_context_flush_control;
	void* (__fastcall *wglGetProcAddress)(const char*);
	HGLRC__* (__fastcall *wglCreateContext)(HDC__*);
	int (__fastcall *wglDeleteContext)(HGLRC__*);
	int (__fastcall *wglMakeCurrent)(HDC__*, HGLRC__*);
	int (__fastcall *wglShareLists)(HGLRC__*, HGLRC__*);
	int (__fastcall *wglChoosePixelFormatARB)(HDC__*, const int*, const float*, unsigned int, int*, unsigned int*);
	int (__fastcall *wglGetPixelFormatAttribivARB)(HDC__*, int, int, unsigned int, const int*, int*);
	int (__fastcall *wglSwapIntervalEXT)(int);
	int (__fastcall *wglGetSwapIntervalEXT)();

	SDL_GLDriverData() = delete;
};

struct SDL_EGL_VideoData
{
	void* egl_dll_handle;
	void* dll_handle;
	void* egl_display;
	void* egl_config;
	int egl_swapinterval;
	void* (__fastcall *eglGetDisplay)(HDC__*);
	unsigned int (__fastcall *eglInitialize)(void*, int*, int*);
	unsigned int (__fastcall *eglTerminate)(void*);
	void* (__fastcall *eglGetProcAddress)(const char*);
	unsigned int (__fastcall *eglChooseConfig)(void*, const int*, void**, int, int*);
	void* (__fastcall *eglCreateContext)(void*, void*, void*, const int*);
	unsigned int (__fastcall *eglDestroyContext)(void*, void*);
	void* (__fastcall *eglCreateWindowSurface)(void*, void*, HWND__*, const int*);
	unsigned int (__fastcall *eglDestroySurface)(void*, void*);
	unsigned int (__fastcall *eglMakeCurrent)(void*, void*, void*, void*);
	unsigned int (__fastcall *eglSwapBuffers)(void*, void*);
	unsigned int (__fastcall *eglSwapInterval)(void*, int);
	const char* (__fastcall *eglQueryString)(void*, int);
	unsigned int (__fastcall *eglGetConfigAttrib)(void*, void*, int, int*);
	unsigned int (__fastcall *eglWaitNative)(int);
	unsigned int (__fastcall *eglWaitGL)();
	unsigned int (__fastcall *eglBindAPI)(unsigned int);

	SDL_EGL_VideoData() = delete;
};

struct SDL_DropEvent
{
	unsigned int type;
	unsigned int timestamp;
	char* file;

	SDL_DropEvent() = delete;
};

struct SDL_DollarGestureEvent
{
	unsigned int type;
	unsigned int timestamp;
	__int64 touchId;
	__int64 gestureId;
	unsigned int numFingers;
	float error;
	float x;
	float y;

	SDL_DollarGestureEvent() = delete;
};

struct SDL_DisplayMode
{
	unsigned int format;
	int w;
	int h;
	int refresh_rate;
	void* driverdata;

	SDL_DisplayMode() = delete;
};

struct SDL_VideoDisplay
{
	char* name;
	int max_display_modes;
	int num_display_modes;
	SDL_DisplayMode* display_modes;
	SDL_DisplayMode desktop_mode;
	SDL_DisplayMode current_mode;
	SDL_Window* fullscreen_window;
	SDL_VideoDevice* device;
	void* driverdata;

	SDL_VideoDisplay() = delete;
};

struct SDL_ControllerDeviceEvent
{
	unsigned int type;
	unsigned int timestamp;
	int which;

	SDL_ControllerDeviceEvent() = delete;
};

struct SDL_ControllerButtonEvent
{
	unsigned int type;
	unsigned int timestamp;
	int which;
	unsigned __int8 button;
	unsigned __int8 state;
	unsigned __int8 padding1;
	unsigned __int8 padding2;

	SDL_ControllerButtonEvent() = delete;
};

struct SDL_ControllerAxisEvent
{
	unsigned int type;
	unsigned int timestamp;
	int which;
	unsigned __int8 axis;
	unsigned __int8 padding1;
	unsigned __int8 padding2;
	unsigned __int8 padding3;
	__int16 value;
	unsigned __int16 padding4;

	SDL_ControllerAxisEvent() = delete;
};

struct SDL_CommonEvent
{
	unsigned int type;
	unsigned int timestamp;

	SDL_CommonEvent() = delete;
};

struct SDL_BlitInfo
{
	unsigned __int8* src;
	int src_w;
	int src_h;
	int src_pitch;
	int src_skip;
	unsigned __int8* dst;
	int dst_w;
	int dst_h;
	int dst_pitch;
	int dst_skip;
	SDL_PixelFormat* src_fmt;
	SDL_PixelFormat* dst_fmt;
	unsigned __int8* table;
	int flags;
	unsigned int colorkey;
	unsigned __int8 r;
	unsigned __int8 g;
	unsigned __int8 b;
	unsigned __int8 a;

	SDL_BlitInfo() = delete;
};

struct SDL_BlitMap
{
	SDL_Surface* dst;
	int identity;
	int (__fastcall *blit)(SDL_Surface*, SDL_Rect*, SDL_Surface*, SDL_Rect*);
	void* data;
	SDL_BlitInfo info;
	unsigned int dst_palette_version;
	unsigned int src_palette_version;

	SDL_BlitMap() = delete;
};

struct SDL_AudioDeviceEvent
{
	unsigned int type;
	unsigned int timestamp;
	unsigned int which;
	unsigned __int8 iscapture;
	unsigned __int8 padding1;
	unsigned __int8 padding2;
	unsigned __int8 padding3;

	SDL_AudioDeviceEvent() = delete;
};

struct ResFixedHeader_st
{
	unsigned int nFileType;
	unsigned int nFileVersion;
	unsigned int nNumber;
	unsigned int nSize;
	unsigned int nTableOffset;

	ResFixedHeader_st() = delete;
};

struct PLTHeader_st
{
	unsigned int nType;
	unsigned int nVersion;
	unsigned int nLayers;
	unsigned int nCompressed;
	unsigned int nWidth;
	unsigned int nHeight;

	PLTHeader_st() = delete;
};

struct Marker
{
	const char* src;
	int start;
	int count;
	int line;

	Marker() = delete;
};

struct MOSAICQUAD
{
	int textureIndex;
	int x;
	int y;
	int w;
	int h;
	int sx;
	int sy;

	MOSAICQUAD() = delete;
};

struct MOSAICHEADERV2
{
	unsigned int nFileType;
	unsigned int nFileVersion;
	unsigned int nWidth;
	unsigned int nHeight;
	unsigned int nQuads;
	unsigned int nOffsetToQuads;

	MOSAICHEADERV2() = delete;
};

struct LeaderboardEntry_t
{
	CSteamID m_steamIDUser;
	int m_nGlobalRank;
	int m_nScore;
	int m_cDetails;
	unsigned __int64 m_hUGC;

	LeaderboardEntry_t() = delete;
};

struct ISteamUserStats
{
	struct vtbl
	{
		bool (__fastcall *GetStat)(ISteamUserStats*, const char*, float*);
		bool (__fastcall *GetStat_2)(ISteamUserStats*, const char*, int*);
		bool (__fastcall *SetStat)(ISteamUserStats*, const char*, float);
		bool (__fastcall *SetStat_2)(ISteamUserStats*, const char*, int);
		bool (__fastcall *UpdateAvgRateStat)(ISteamUserStats*, const char*, float, long double);
		bool (__fastcall *GetAchievement)(ISteamUserStats*, const char*, bool*);
		bool (__fastcall *SetAchievement)(ISteamUserStats*, const char*);
		bool (__fastcall *ClearAchievement)(ISteamUserStats*, const char*);
		bool (__fastcall *GetAchievementAndUnlockTime)(ISteamUserStats*, const char*, bool*, unsigned int*);
		bool (__fastcall *StoreStats)(ISteamUserStats*);
		int (__fastcall *GetAchievementIcon)(ISteamUserStats*, const char*);
		const char* (__fastcall *GetAchievementDisplayAttribute)(ISteamUserStats*, const char*, const char*);
		bool (__fastcall *IndicateAchievementProgress)(ISteamUserStats*, const char*, unsigned int, unsigned int);
		unsigned int (__fastcall *GetNumAchievements)(ISteamUserStats*);
		const char* (__fastcall *GetAchievementName)(ISteamUserStats*, unsigned int);
		unsigned __int64 (__fastcall *RequestUserStats)(ISteamUserStats*, CSteamID);
		bool (__fastcall *GetUserStat)(ISteamUserStats*, CSteamID, const char*, float*);
		bool (__fastcall *GetUserStat_2)(ISteamUserStats*, CSteamID, const char*, int*);
		bool (__fastcall *GetUserAchievement)(ISteamUserStats*, CSteamID, const char*, bool*);
		bool (__fastcall *GetUserAchievementAndUnlockTime)(ISteamUserStats*, CSteamID, const char*, bool*, unsigned int*);
		bool (__fastcall *ResetAllStats)(ISteamUserStats*, bool);
		unsigned __int64 (__fastcall *FindOrCreateLeaderboard)(ISteamUserStats*, const char*, ELeaderboardSortMethod, ELeaderboardDisplayType);
		unsigned __int64 (__fastcall *FindLeaderboard)(ISteamUserStats*, const char*);
		const char* (__fastcall *GetLeaderboardName)(ISteamUserStats*, unsigned __int64);
		int (__fastcall *GetLeaderboardEntryCount)(ISteamUserStats*, unsigned __int64);
		ELeaderboardSortMethod (__fastcall *GetLeaderboardSortMethod)(ISteamUserStats*, unsigned __int64);
		ELeaderboardDisplayType (__fastcall *GetLeaderboardDisplayType)(ISteamUserStats*, unsigned __int64);
		unsigned __int64 (__fastcall *DownloadLeaderboardEntries)(ISteamUserStats*, unsigned __int64, ELeaderboardDataRequest, int, int);
		unsigned __int64 (__fastcall *DownloadLeaderboardEntriesForUsers)(ISteamUserStats*, unsigned __int64, CSteamID*, int);
		bool (__fastcall *GetDownloadedLeaderboardEntry)(ISteamUserStats*, unsigned __int64, int, LeaderboardEntry_t*, int*, int);
		unsigned __int64 (__fastcall *UploadLeaderboardScore)(ISteamUserStats*, unsigned __int64, ELeaderboardUploadScoreMethod, int, const int*, int);
		unsigned __int64 (__fastcall *AttachLeaderboardUGC)(ISteamUserStats*, unsigned __int64, unsigned __int64);
		unsigned __int64 (__fastcall *GetNumberOfCurrentPlayers)(ISteamUserStats*);
		unsigned __int64 (__fastcall *RequestGlobalAchievementPercentages)(ISteamUserStats*);
		int (__fastcall *GetMostAchievedAchievementInfo)(ISteamUserStats*, char*, unsigned int, float*, bool*);
		int (__fastcall *GetNextMostAchievedAchievementInfo)(ISteamUserStats*, int, char*, unsigned int, float*, bool*);
		bool (__fastcall *GetAchievementAchievedPercent)(ISteamUserStats*, const char*, float*);
		unsigned __int64 (__fastcall *RequestGlobalStats)(ISteamUserStats*, int);
		bool (__fastcall *GetGlobalStat)(ISteamUserStats*, const char*, long double*);
		bool (__fastcall *GetGlobalStat_2)(ISteamUserStats*, const char*, __int64*);
		int (__fastcall *GetGlobalStatHistory)(ISteamUserStats*, const char*, long double*, unsigned int);
		int (__fastcall *GetGlobalStatHistory_2)(ISteamUserStats*, const char*, __int64*, unsigned int);
		bool (__fastcall *GetAchievementProgressLimits)(ISteamUserStats*, const char*, float*, float*);
		bool (__fastcall *GetAchievementProgressLimits_2)(ISteamUserStats*, const char*, int*, int*);

		vtbl() = delete;
	};

	ISteamUserStats() = delete;

	virtual bool virtual_GetStat(const char*, float*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetStat_2(const char*, int*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetStat(const char*, float)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetStat_2(const char*, int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_UpdateAvgRateStat(const char*, float, long double)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetAchievement(const char*, bool*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetAchievement(const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_ClearAchievement(const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetAchievementAndUnlockTime(const char*, bool*, unsigned int*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_StoreStats()
	{
		return *(bool*)nullptr;
	}

	virtual int virtual_GetAchievementIcon(const char*)
	{
		return *(int*)nullptr;
	}

	virtual const char* virtual_GetAchievementDisplayAttribute(const char*, const char*)
	{
		return *(const char**)nullptr;
	}

	virtual bool virtual_IndicateAchievementProgress(const char*, unsigned int, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned int virtual_GetNumAchievements()
	{
		return *(unsigned int*)nullptr;
	}

	virtual const char* virtual_GetAchievementName(unsigned int)
	{
		return *(const char**)nullptr;
	}

	virtual unsigned __int64 virtual_RequestUserStats(CSteamID)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_GetUserStat(CSteamID, const char*, float*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetUserStat_2(CSteamID, const char*, int*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetUserAchievement(CSteamID, const char*, bool*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetUserAchievementAndUnlockTime(CSteamID, const char*, bool*, unsigned int*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_ResetAllStats(bool)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned __int64 virtual_FindOrCreateLeaderboard(const char*, ELeaderboardSortMethod, ELeaderboardDisplayType)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_FindLeaderboard(const char*)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual const char* virtual_GetLeaderboardName(unsigned __int64)
	{
		return *(const char**)nullptr;
	}

	virtual int virtual_GetLeaderboardEntryCount(unsigned __int64)
	{
		return *(int*)nullptr;
	}

	virtual ELeaderboardSortMethod virtual_GetLeaderboardSortMethod(unsigned __int64)
	{
		return *(ELeaderboardSortMethod*)nullptr;
	}

	virtual ELeaderboardDisplayType virtual_GetLeaderboardDisplayType(unsigned __int64)
	{
		return *(ELeaderboardDisplayType*)nullptr;
	}

	virtual unsigned __int64 virtual_DownloadLeaderboardEntries(unsigned __int64, ELeaderboardDataRequest, int, int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_DownloadLeaderboardEntriesForUsers(unsigned __int64, CSteamID*, int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_GetDownloadedLeaderboardEntry(unsigned __int64, int, LeaderboardEntry_t*, int*, int)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned __int64 virtual_UploadLeaderboardScore(unsigned __int64, ELeaderboardUploadScoreMethod, int, const int*, int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_AttachLeaderboardUGC(unsigned __int64, unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_GetNumberOfCurrentPlayers()
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_RequestGlobalAchievementPercentages()
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual int virtual_GetMostAchievedAchievementInfo(char*, unsigned int, float*, bool*)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_GetNextMostAchievedAchievementInfo(int, char*, unsigned int, float*, bool*)
	{
		return *(int*)nullptr;
	}

	virtual bool virtual_GetAchievementAchievedPercent(const char*, float*)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned __int64 virtual_RequestGlobalStats(int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_GetGlobalStat(const char*, long double*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetGlobalStat_2(const char*, __int64*)
	{
		return *(bool*)nullptr;
	}

	virtual int virtual_GetGlobalStatHistory(const char*, long double*, unsigned int)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_GetGlobalStatHistory_2(const char*, __int64*, unsigned int)
	{
		return *(int*)nullptr;
	}

	virtual bool virtual_GetAchievementProgressLimits(const char*, float*, float*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetAchievementProgressLimits_2(const char*, int*, int*)
	{
		return *(bool*)nullptr;
	}
};

struct DP_Packet
{
	unsigned int flags;
	unsigned __int8* data;
	unsigned __int64 dataLength;
	unsigned __int64 offset;

	DP_Packet() = delete;
};

struct DP_Event
{
	DP_EventType type;
	IDPPeer* peer;
	unsigned __int8 channelID;
	unsigned int data;
	DP_Packet* packet;

	DP_Event() = delete;
};

struct DPWrapper
{
	enum class PEER_STATE_t : __int32
	{
		PEER_INITIAL = 0,
		PEER_DISCONNECTED = 1,
		PEER_NEGOTIATING = 2,
		PEER_CONNECTING = 3,
		PEER_CONNECTED = 4,
		PEER_INVALID_PASSWORD = 5,
		PEER_JOIN_ROOM_FULL = 6,
		PEER_JOIN_ERROR = 7,
	};

	std::vector<DP_Player*,std::allocator<DP_Player*>> m_players;
	std::queue<DP_Packet*,std::deque<DP_Packet*,std::allocator<DP_Packet*>>> m_packetQueue;
	int m_currentSessionId;
	IDPProvider* m_provider;
	IDPPeer* m_connection;
	int m_peerState;
	bool m_server;
	int m_ReplyFlags;
	int m_playerCreateID;
	DP_ProviderID m_nProvider;
	int m_nMyID;
	DPWrapper::PEER_STATE_t PEER_STATE;

	DPWrapper() = delete;
};

struct CWorldMapHeader
{
	unsigned int m_nMapCount;
	unsigned int m_nMapOffset;

	CWorldMapHeader() = delete;
};

struct CWeaponIdentification
{
	unsigned __int16 m_itemType;
	unsigned int m_itemFlags;
	unsigned int m_itemFlagMask;
	unsigned int m_attributes;
};

struct CVariableHash
{
	CVariable* m_hashEntries;
	int m_nTableEntries;

	CVariableHash() = delete;

	typedef CVariable* (__thiscall *type_FindKey)(CVariableHash* pThis, CString* inVarName);
	static type_FindKey p_FindKey;

	typedef int (__thiscall *type_AddKey)(CVariableHash* pThis, CVariable* var);
	static type_AddKey p_AddKey;

	CVariable* FindKey(CString* inVarName)
	{
		return p_FindKey(this, inVarName);
	}

	int AddKey(CVariable* var)
	{
		return p_AddKey(this, var);
	}
};

struct CVVCHash
{
	CVVCHashEntry* m_hashEntries;
	int m_nTableEntries;

	CVVCHash() = delete;
};

struct CVRamPool
{
	int nVTiles;
	st_tiledef* pTileDef;

	CVRamPool() = delete;
};

struct CVIDPALETTE_COLOR
{
	int rgbRed;
	int rgbGreen;
	int rgbBlue;
};

struct CUtil
{
	CUtil() = delete;

	typedef int (*type_UtilRandInt)(int nRange, int nWeight);
	static type_UtilRandInt p_UtilRandInt;

	static int UtilRandInt(int nRange, int nWeight)
	{
		return p_UtilRandInt(nRange, nWeight);
	}
};

struct CTlkFileOverride
{
	int bLoaded;
	int m_UserAddedCount;

	CTlkFileOverride() = delete;
};

struct CSpellLevelDecrementing
{
	int m_bImmune;
	int m_nLevels;

	CSpellLevelDecrementing() = delete;
};

struct CScriptCache
{
	CAIScript** m_scriptMap;
	int m_nTableEntries;

	CScriptCache() = delete;
};

struct CSchoolAndSecondaryDecrementing
{
	unsigned int m_nType;
	int m_nLevels;

	CSchoolAndSecondaryDecrementing() = delete;
};

struct CResTile
{
	CResTileSet* tis;
	int tileIndex;
	CResPVR* pvr;

	CResTile() = delete;
};

struct CResInfTile : CResTile
{
	int nVRamTile;
	TILE_CODE renderCode;
	CResTile* pDualTileRes;
	VRAM_FLAGS flags;

	CResInfTile() = delete;
};

struct CPathSearch
{
	int PATH_SMOOTH;
	CPathNode** m_pListGrid;
	CPathNode** m_pOpenList;
	__int16 m_openListLevel;
	__int16 m_nOpenList;
	int* m_pathBegin;
	__int16 m_nPathNodes;
	__int16 m_pathCurrent;

	CPathSearch() = delete;
};

struct CPathNode
{
	CPathNode* m_pathNodePrev;
	int m_gridPosition;
	int m_costStart;
	int m_costTotal;
	unsigned __int8 m_fIsOpen;

	CPathNode() = delete;
};

struct CPARTICLE_POINT
{
	int x;
	int y;
	int z;

	CPARTICLE_POINT() = delete;
};

struct CParticle
{
	__int16 m_nTimeStamp;
	__int16 m_nTailLength;
	__int16 m_nRenderTime;
	unsigned int m_rgbColor;
	unsigned __int16 m_wType;
	int m_nLifeSpan;
	unsigned __int8 m_bTag;
	CPARTICLE_POINT m_pos;
	CPARTICLE_POINT m_vel;
	int m_nGravity;

	CParticle() = delete;
};

struct CSnowFlake : CParticle
{
	unsigned __int8 m_nDriftWidth;
	unsigned __int8 m_nDriftCounter;
	unsigned __int16 m_nMeltTime;
	int m_nLastDriftVelocity;

	CSnowFlake() = delete;
};

struct CRainDrop : CParticle
{
	CRainDrop() = delete;
};

struct CMusicPosition
{
	int m_nSong;
	int m_nSection;
	int m_nPosition;

	CMusicPosition() = delete;
};

struct CMachineState
{
	unsigned int m_inputState;

	CMachineState() = delete;
};

struct CKeyInfo
{
	unsigned int m_repeatCount;
	int m_keyCode;
	unsigned __int8 m_repeatDelay;
	unsigned __int8 m_repeatRate;

	CKeyInfo() = delete;
};

struct CImmunitiesItemTypeEquip
{
	unsigned int m_type;
	unsigned int m_error;
	CGameEffect* m_pEffect;

	CImmunitiesItemTypeEquip() = delete;
};

struct CGameTimer
{
	int m_time;
	unsigned __int8 m_id;

	CGameTimer() = delete;
};

struct CGameRemoteObjectListEntry
{
	int remotePlayerID;
	int remoteObjectID;
	int localObjectID;
	CGameRemoteObjectListEntry* pNext;

	CGameRemoteObjectListEntry() = delete;
};

struct CGameRemoteObjectDeletion
{
	int deletedPlayerID;
	int deletedObjectID;
	CGameRemoteObjectDeletion* pNext;

	CGameRemoteObjectDeletion() = delete;
};

struct CGameRemoteObjectControlChange
{
	int oldPlayerID;
	int oldObjectID;
	int newPlayerID;
	int newObjectID;
	CGameRemoteObjectControlChange* pNext;
	unsigned __int8 localControl;

	CGameRemoteObjectControlChange() = delete;
};

struct CGameOptions
{
	unsigned int m_gore;
	unsigned int m_goreOption;
	unsigned int m_scrollSpeed;
	unsigned int m_displayVerbalText;
	unsigned int m_guiFeedBackLevel;
	unsigned int m_locatorFeedBackLevel;
	unsigned int m_soundMusicVolume;
	unsigned int m_soundFXVolume;
	unsigned int m_soundDialogVolume;
	unsigned int m_nVolumeAmbients;
	unsigned int m_soundMovieVolume;
	unsigned int m_soundFootStepsOn;
	unsigned int m_soundVoicesNo;
	unsigned int m_graphicsBrightness;
	unsigned int m_graphicsFontZoom;
	float m_spriteBlurAmount;
	unsigned int m_graphicsTranslucentShadows;
	unsigned int m_graphicsForceMirroringOff;
	unsigned int m_graphicsTranslucentEffects;
	unsigned int m_toolTips;
	unsigned int m_nBoredTime;
	unsigned int m_nCommandSoundsFrequency;
	unsigned int m_nSelectionSoundsFrequency;
	unsigned int m_bAlwaysDither;
	unsigned int m_nKeyBoardScrollAmount;
	unsigned int m_nEffectTextLevel;
	unsigned int m_nTutorialState;
	unsigned int m_nAttackSounds;
	unsigned int m_nAutoPauseState;
	unsigned int m_bAutoPauseCenter;
	int m_nDifficultyMultiplier;
	int m_nMPDifficultyMultiplier;
	int m_bNoExtraDamage;
	int m_bAutoUseMagicAmmo;
	int m_bNoExtraXP;
	unsigned int m_bInfravision;
	unsigned int m_bStupidQuickItemStuff;
	int m_bWeatherEnabled;
	int m_bCheatsEnabled;
	int m_bEnvironmentalAudio;
	int m_bRestHealParty;
	int m_bTerrainHugging;
	int m_bHPOverHead;
	int m_bDebugMode;
	int m_bUIEditMode;
	int m_bCloudSavesEnabled;
	int m_bNeverShowNuisanceSOD;
	int m_nActiveCampaign;
	int m_bDeveloperMode;
	int m_bForceDialogPause;
	int m_bUse3dAnimations;
	int m_bCriticalHitScreenShake;
	int m_bHotkeysOnToolTips;
	int m_bVeryLowPerformance;
	int m_bDisplayExtraCombatInfo;
	unsigned __int16 m_nAreaEffectsDensity;
	int m_bDuplicateFloatingText;
	unsigned __int8 m_nTilesPrecachePercent;
	int m_bColorCircles;
	int m_bClassicCircles;
	int m_nCombatUI;
	int m_bOverConfirmEverything;
	int m_bShowLearnableSpells;
	int m_bShowTriggersOnTab;
	int m_bShowBlackSpace;
	int m_bUseNearestNeighbourScaling;
	int m_showAOE;
	int m_bEquipmentComparison;
	int m_bDisableCastingGlows;
	int m_bLowMemSounds1;
	int m_bLowMemSounds2;
	int m_bDisableVEFVidCells;
	int m_bDisableDisplayText;
	int m_bMidLevelBrighten;
	int m_bHighLevelBrighten;
	unsigned __int16 m_nAreaEffectsRefreshProb;
	int m_bEnhancedPathSearch;
	int m_bPausingMap;
	int m_bExtraFeedback;
	int m_bFilterGames;
	int m_bAllLearnSpellInfo;
	int m_bDisableStaticsDuringCombat;
	int m_bDisableFootstepsDuringCombat;
	int m_bDisablePlacedSoundsDuringCombat;
	int m_nSuperDesperateSpeedAttempt;
	int m_bAutomatedSpeedAdjusting;
	int m_bAutomatedGraphicsTranslucentShadows;
	int m_bAutomatedVeryLowPerformance;
	int m_bAutomatedLowPerformance;
	int m_bAutomatedDisableBrightest;
	int m_bAutomatedLimitTransparency;
	int m_bAutomatedDisableCastingGlows;
	int m_bAutomatedDisableVEFVidCells;
	int m_bAutomatedMidLevelBrighten;
	int m_bAutomatedHighLevelBrighten;
	int m_bAutomatedSoundFootStepsOn;
	int m_bAutomatedAttackSounds;
	int m_bAutomatedUse3dAnimations;
	int m_bAutomatedDisableVVCSounds;
	int m_bAutomatedFasterBlur;
	int m_nCutAutomatedGraphicsTranslucentShadows;
	int m_nCutAutomatedVeryLowPerformance;
	int m_nCutAutomatedLowPerformance;
	int m_nCutAutomatedDisableBrightest;
	int m_nCutAutomatedLimitTransparency;
	int m_nCutAutomatedDisableCastingGlows;
	int m_nCutAutomatedDisableVEFVidCells;
	int m_nCutAutomatedMidLevelBrighten;
	int m_nCutAutomatedHighLevelBrighten;
	int m_nCutAutomatedSoundFootStepsOn;
	int m_nCutAutomatedAttackSounds;
	int m_nCutAutomatedUse3dAnimations;
	int m_nCutAutomatedDisableVVCSounds;
	int m_nCutAutomatedFasterBlur;
	int m_bPCOnlyCombatMode;
	int m_bFullyDisableNonVisibleDuringCombat;
	int m_bDisableVVCSounds;
	int m_bFasterBlur;
	int m_nFatFingerRadius;
	int m_bScaleUI;
	int m_nRenderActionQueue;
	int m_bConfirmDialog;
	int m_bHardwareMouseCursor;
	int m_bShowHealth;
	int m_bMaxHP;
	int m_bStoryMode;
	int m_bNightmareMode;
	int m_bNightmareBonusGold;
	int m_bNightmareBonusXP;
	int m_b3ESneakAttack;
	int m_bClericRangerFix;
	int m_bShowPauseDate;
	int m_bDisableCosmeticAttacks;
	int m_bJournalPopups;
	int m_bRenderTravelRegions;
	int m_bRenderSearchMap;
	int m_bRenderDynamicSearchMap;
	int m_bRenderFrameTimes;
	int m_bZoomLock;
	int m_bDisableMultiplayerBanters;
	int m_bRenderPath;
	int m_bFogEnabled;
	int m_bUseSpriteShader;
	int m_bCharacterHighlightsEnabled;
	int m_bGreyscaleOnPauseEnabled;
	int m_bShortDescription;
	int m_nMaxStringEntries;
	int m_bRenderExploredMap;
	int m_bEnableDirectX;
	int m_bEnableMPChatMenu;
	int m_bExpireTraps;
	int m_bAreaMapZoom;
	int m_nDifficultyLevel;

	CGameOptions() = delete;
};

struct CGameObjectArray
{
	CGameObjectArray() = delete;

	typedef byte (__cdecl *type_GetShare)(int index, CGameObject** ptr);
	static type_GetShare p_GetShare;

	static byte GetShare(int index, CGameObject** ptr)
	{
		return p_GetShare(index, ptr);
	}
};

struct CGameJournalEntry
{
	unsigned int m_strText;
	int m_nTime;
	CGameJournalEntryFlag m_Flag;
	unsigned __int16 m_wType;
	unsigned __int8 m_bCharacter;
	unsigned __int8 m_nCharacterHasNotRead;

	CGameJournalEntry() = delete;
};

struct CGameAnimation
{
	CGameAnimationType* m_animation;
	unsigned int m_overrides;
	__int16 m_sequenceHighLevel;
	unsigned __int8 m_detectedByInfravision;
	unsigned __int8 m_bloodColor;
	unsigned __int8 m_personalSpace;

	CGameAnimation() = delete;
};

struct CDeathSound
{
	int m_soundLength;
	int m_characterId;
	__int16 m_soundNum;
	int m_started;
	CAITrigger* m_pTrigger;

	CDeathSound() = delete;
};

struct CCreatureFileMemorizedSpellLevel
{
	unsigned __int16 m_spellLevel;
	unsigned __int16 m_baseCount;
	unsigned __int16 m_count;
	unsigned __int16 m_magicType;
	unsigned int m_memorizedStartingSpell;
	unsigned int m_memorizedCount;

	CCreatureFileMemorizedSpellLevel() = delete;
};

struct CColorEffect
{
	unsigned __int8 m_effectType;
	unsigned __int8 m_range;
	unsigned int m_tintColor;
	unsigned __int8 m_periodLength;

	CColorEffect() = delete;
};

struct CBounceEntry
{
	int m_levelDecrement;
	unsigned int m_effectId;
	CProjectile* m_pProjectile;
	int m_decrementOnly;
	unsigned int m_string;
	int m_stringOnly;
	int m_recoverSpellLevels;

	CBounceEntry() = delete;
};

struct BAMHEADERV2
{
	unsigned int nFileType;
	unsigned int nFileVersion;
	unsigned int nFrames;
	unsigned int nSequences;
	unsigned int nQuads;
	unsigned int nFramesOffset;
	unsigned int nSequencesOffset;
	unsigned int nQuadsOffset;

	BAMHEADERV2() = delete;
};

struct _E0F28929DE512A6510251329DBCD9F43
{
	int state;
	int opacity;
	uiMenu* prevMenu;
	uiMenu* newMenu;

	_E0F28929DE512A6510251329DBCD9F43() = delete;
};

typedef _E0F28929DE512A6510251329DBCD9F43 transition_t;

struct _7A482BBA0D1D34ED5A2E6984BF7642B3
{
	int x;
	int y;
	int w;
	int h;

	_7A482BBA0D1D34ED5A2E6984BF7642B3() = delete;
};

union _12EE925A9F44D2C1EA748A4ABDD6CDA4
{
	_6B279AA1C7A281E7C97E085DB9F2DFBB __s0;
	int all;

	_12EE925A9F44D2C1EA748A4ABDD6CDA4() = delete;
};

struct keyword
{
	const char* name;
	int tt;

	keyword() = delete;
};

struct letter_t
{
	int gi;
	int w;
	const char* T;

	letter_t() = delete;
};

struct line_metric
{
	float size;
	float line_spacing;
	float ascent;
	float descent;
	float scale;

	line_metric() = delete;
};

struct mosHeader_st
{
	unsigned int nFileType;
	unsigned int nFileVersion;
	unsigned __int16 nWidth;
	unsigned __int16 nHeight;
	unsigned __int16 nXTiles;
	unsigned __int16 nYTiles;
	unsigned __int16 nTileSize;
	unsigned __int8 nTransparentColor;
	unsigned __int8 nCompressed;
	unsigned int nPaletteOffset;

	mosHeader_st() = delete;
};

struct program_t
{
	unsigned int p;
	unsigned int uST;
	unsigned int uTcScale;
	unsigned int uTex;
	unsigned int uTex2;
	unsigned int uColorTone;
	unsigned int uZoomStrength;
	unsigned int uTcClamp;
	unsigned int uScreenHeight;
	unsigned int uSpriteBlurAmount;

	program_t() = delete;
};

struct samplerState_t
{
	unsigned int nWrapS;
	unsigned int nWrapT;
	unsigned int nMinFilter;
	unsigned int nMagFilter;

	samplerState_t() = delete;
};

struct sequenceTableEntry_st
{
	__int16 nFrames;
	unsigned __int16 nStartingFrame;

	sequenceTableEntry_st() = delete;
};

struct sheet
{
	int texture;
	int w;
	int h;

	sheet() = delete;
};

template<class T, size_t size>
struct ConstArray
{
	const T data[size];

	T get(size_t index)
	{
		if (index >= size) {
			return (T)NULL;
		}
		return data[index];
	}

	const T* getReference(size_t index)
	{
		if (index >= size) {
			return NULL;
		}
		return &data[index];
	}

	const T& operator[](size_t index)
	{
		return data[index];
	}

	operator const T*()
	{
		return &data[0];
	}
};

struct st_tiledef
{
	int nTile;
	int nUsageCount;
	int texture;
	CInfTileSet* pTileSet;

	st_tiledef() = delete;
};

struct stbrp_node
{
	unsigned __int16 x;
	unsigned __int16 y;
	stbrp_node* next;

	stbrp_node() = delete;
};

struct stbrp_rect
{
	int id;
	unsigned __int16 w;
	unsigned __int16 h;
	unsigned __int16 x;
	unsigned __int16 y;
	int was_packed;

	stbrp_rect() = delete;
};

struct glyphmap_t
{
	stbrp_rect packedRect;
	int glyphIndex;
	int xOffset;
	int yOffset;
	float leftSideBearing;
	int advanceWidth;
	int sheetIndex;
	bool renderable;
	bool fullyProcessed;

	glyphmap_t() = delete;
};

struct stbtt_fontinfo
{
	void* userdata;
	unsigned __int8* data;
	int fontstart;
	int numGlyphs;
	int loca;
	int head;
	int glyf;
	int hhea;
	int hmtx;
	int kern;
	int index_map;
	int indexToLocFormat;

	stbtt_fontinfo() = delete;
};

struct CSize : tagSIZE
{
};

struct texture_t
{
	unsigned int texture;
	int w;
	int h;
	bool initialized;
	bool deleted;
	DrawFilter minFilter;
	DrawFilter magFilter;
	unsigned int wrapS;
	unsigned int wrapT;
	int internalFormat;
	unsigned int altTexture;

	texture_t() = delete;
};

struct uiColumn
{
	uiVariant* width;
	uiItem* items;
	uiColumn* next;

	uiColumn() = delete;
};

enum class uiItemType : __int32
{
	ITEM_NONE = 0,
	ITEM_TEXT = 1,
	ITEM_BUTTON = 2,
	ITEM_LIST = 3,
	ITEM_EDIT = 4,
	ITEM_MOVIE = 5,
	ITEM_SLIDER = 6,
	ITEM_HANDLE = 7,
	ITEM_DRAGGABLE = 8,
	ITEM_SLOT = 9,
	ITEM_MAP = 10,
	ITEM_TEMPLATE = 11,
};

enum class uiVariantType : __int32
{
	UIVAR_INT = 0,
	UIVAR_FUNCTION = 1,
	UIVAR_STRING = 2,
	UIVAR_FLOAT = 3,
};

struct uiVariant
{
	union _3115DAD0F2F06644FD216D21C529EEF1
	{
		int intVal;
		const char* strVal;
		float floatVal;
		int luaFunc;

		_3115DAD0F2F06644FD216D21C529EEF1() = delete;
	};

	uiVariantType type;
	uiVariant::_3115DAD0F2F06644FD216D21C529EEF1 value;

	uiVariant() = delete;
};

struct texture_t_DX
{
	IDirect3DTexture9* texture;
	IDirect3DTexture9* altTexture;
	int w;
	int h;
	bool generated;
	bool deleted;
	DrawFilter minFilter;
	DrawFilter magFilter;
	uint wrapS;
	uint wrapT;
	_D3DFORMAT internalFormat;

	texture_t_DX() = delete;
};

struct vec4_t
{
	_872C6102D0359DAE2EF3C8EA2BA4F27D ___u0;
	_DEC82102868918D992B707FF755C8272 ___u1;
	_DCA4A7CF5EA786B859D71FBD4D5071B1 ___u2;
	_982F841FE54CFF99ACD9FF52992C4925 ___u3;

	vec4_t() = delete;
};

struct vertex_t
{
	__int16 x;
	__int16 y;
	__int16 z;
	__int16 s;
	__int16 t;
	unsigned int c;
	__int16 s1;
	__int16 t1;

	vertex_t() = delete;
};

struct view_t
{
	void* viewOfFile;
	unsigned int viewBase;
	unsigned int viewSize;
	int size;

	view_t() = delete;
};

struct CFileView
{
	file_t f;
	view_t v;
	int fileSize;
	int filePos;

	CFileView() = delete;
};

template<class T>
struct VariableArray
{
	T data;

	VariableArray() = delete;

	T get(size_t index)
	{
		return (&data)[index];
	}

	T* getReference(size_t index)
	{
		return &(&data)[index];
	}

	void set(size_t index, T value)
	{
		(&data)[index] = value;
	}
};

struct SDL_Rect
{
	int x;
	int y;
	int w;
	int h;

	SDL_Rect()
	{
	}

	SDL_Rect(int x, int y, int w, int h)
	{
		this->x = x;
		this->y = y;
		this->w = w;
		this->h = h;
	}

	SDL_Rect(const SDL_Rect* pOther)
	{
		this->x = pOther->x;
		this->y = pOther->y;
		this->w = pOther->w;
		this->h = pOther->h;
	}
};

struct _D4E299EA4C1CBFB84205044EB5B126C3
{
	_12EE925A9F44D2C1EA748A4ABDD6CDA4 selected;
	SDL_Rect mouseOver;

	_D4E299EA4C1CBFB84205044EB5B126C3() = delete;
};

struct SDL_Window
{
	const void* magic;
	unsigned int id;
	char* title;
	SDL_Surface* icon;
	int x;
	int y;
	int w;
	int h;
	int min_w;
	int min_h;
	int max_w;
	int max_h;
	unsigned int flags;
	unsigned int last_fullscreen_flags;
	SDL_Rect windowed;
	SDL_DisplayMode fullscreen_mode;
	float brightness;
	wchar_t* gamma;
	wchar_t* saved_gamma;
	SDL_Surface* surface;
	SDL_bool surface_valid;
	SDL_bool is_hiding;
	SDL_bool is_destroying;
	SDL_WindowShaper* shaper;
	SDL_HitTestResult (__fastcall *hit_test)(SDL_Window*, const SDL_Point*, void*);
	void* hit_test_data;
	SDL_WindowUserData* data;
	void* driverdata;
	SDL_Window* prev;
	SDL_Window* next;

	SDL_Window() = delete;
};

struct SDL_Surface
{
	unsigned int flags;
	SDL_PixelFormat* format;
	int w;
	int h;
	int pitch;
	void* pixels;
	void* userdata;
	int locked;
	void* lock_data;
	SDL_Rect clip_rect;
	SDL_BlitMap* map;
	int refcount;

	SDL_Surface() = delete;
};

struct SDL_Point
{
	int x;
	int y;

	SDL_Point()
	{
	}
};

struct uiMenu
{
	Marker menuSrc;
	const char* name;
	int panel;
	int state;
	uiItem* items;
	uiVariant* modal;
	uiVariant* opacity;
	uiVariant* greyscale;
	int onOpen;
	int onClose;
	SDL_Point offset;
	int ha;
	int va;
	int width;
	int height;
	int enabled;
	int ignoreEsc;

	uiMenu() = delete;
};

struct slicedRect
{
	SDL_Rect tl;
	SDL_Rect t;
	SDL_Rect tr;
	SDL_Rect r;
	SDL_Rect br;
	SDL_Rect b;
	SDL_Rect bl;
	SDL_Rect l;
	SDL_Rect c;
	SDL_Point d;
	const char* name;
	int flags;

	slicedRect()
	{
	}
};

struct _0E5B34B6ACBB54D058261B16827425C7
{
	SDL_Point pt;
	bool on;
	const char* text;
	SDL_Rect r;
	int count;
	const char* lastText;
	bool playedSound;

	_0E5B34B6ACBB54D058261B16827425C7() = delete;
};

typedef _0E5B34B6ACBB54D058261B16827425C7 tooltip_t;

struct _35F126B06FBEF93EF81BE920E2D7EDF1
{
	bool (__fastcall *f)(uiMenu*, const SDL_Rect*, SDL_Event*);
	SDL_Point start;
	uiItem* item;
	uiMenu* m;
	_D4E299EA4C1CBFB84205044EB5B126C3 editor;

	_35F126B06FBEF93EF81BE920E2D7EDF1() = delete;
};

typedef _35F126B06FBEF93EF81BE920E2D7EDF1 capture_t;

template<class POINTED_TO_TYPE>
struct Pointer
{
	POINTED_TO_TYPE* reference;

	Pointer() = delete;

	POINTED_TO_TYPE getValue()
	{
		return *reference;
	}

	void setValue(POINTED_TO_TYPE val)
	{
		*reference = val;
	}
};

struct ISteamUGC
{
	struct vtbl
	{
		unsigned __int64 (__fastcall *CreateQueryUserUGCRequest)(ISteamUGC*, unsigned int, EUserUGCList, EUGCMatchingUGCType, EUserUGCListSortOrder, unsigned int, unsigned int, unsigned int);
		unsigned __int64 (__fastcall *CreateQueryAllUGCRequest)(ISteamUGC*, EUGCQuery, EUGCMatchingUGCType, unsigned int, unsigned int, const char*);
		unsigned __int64 (__fastcall *CreateQueryAllUGCRequest_2)(ISteamUGC*, EUGCQuery, EUGCMatchingUGCType, unsigned int, unsigned int, unsigned int);
		unsigned __int64 (__fastcall *CreateQueryUGCDetailsRequest)(ISteamUGC*, unsigned __int64*, unsigned int);
		unsigned __int64 (__fastcall *SendQueryUGCRequest)(ISteamUGC*, unsigned __int64);
		bool (__fastcall *GetQueryUGCResult)(ISteamUGC*, unsigned __int64, unsigned int, SteamUGCDetails_t*);
		unsigned int (__fastcall *GetQueryUGCNumTags)(ISteamUGC*, unsigned __int64, unsigned int);
		bool (__fastcall *GetQueryUGCTag)(ISteamUGC*, unsigned __int64, unsigned int, unsigned int, char*, unsigned int);
		bool (__fastcall *GetQueryUGCTagDisplayName)(ISteamUGC*, unsigned __int64, unsigned int, unsigned int, char*, unsigned int);
		bool (__fastcall *GetQueryUGCPreviewURL)(ISteamUGC*, unsigned __int64, unsigned int, char*, unsigned int);
		bool (__fastcall *GetQueryUGCMetadata)(ISteamUGC*, unsigned __int64, unsigned int, char*, unsigned int);
		bool (__fastcall *GetQueryUGCChildren)(ISteamUGC*, unsigned __int64, unsigned int, unsigned __int64*, unsigned int);
		bool (__fastcall *GetQueryUGCStatistic)(ISteamUGC*, unsigned __int64, unsigned int, EItemStatistic, unsigned __int64*);
		unsigned int (__fastcall *GetQueryUGCNumAdditionalPreviews)(ISteamUGC*, unsigned __int64, unsigned int);
		bool (__fastcall *GetQueryUGCAdditionalPreview)(ISteamUGC*, unsigned __int64, unsigned int, unsigned int, char*, unsigned int, char*, unsigned int, EItemPreviewType*);
		unsigned int (__fastcall *GetQueryUGCNumKeyValueTags)(ISteamUGC*, unsigned __int64, unsigned int);
		bool (__fastcall *GetQueryUGCKeyValueTag)(ISteamUGC*, unsigned __int64, unsigned int, const char*, char*, unsigned int);
		bool (__fastcall *GetQueryUGCKeyValueTag_2)(ISteamUGC*, unsigned __int64, unsigned int, unsigned int, char*, unsigned int, char*, unsigned int);
		unsigned int (__fastcall *GetNumSupportedGameVersions)(ISteamUGC*, unsigned __int64, unsigned int);
		bool (__fastcall *GetSupportedGameVersionData)(ISteamUGC*, unsigned __int64, unsigned int, unsigned int, char*, char*, unsigned int);
		unsigned int (__fastcall *GetQueryUGCContentDescriptors)(ISteamUGC*, unsigned __int64, unsigned int, EUGCContentDescriptorID*, unsigned int);
		bool (__fastcall *ReleaseQueryUGCRequest)(ISteamUGC*, unsigned __int64);
		bool (__fastcall *AddRequiredTag)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *AddRequiredTagGroup)(ISteamUGC*, unsigned __int64, const SteamParamStringArray_t*);
		bool (__fastcall *AddExcludedTag)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *SetReturnOnlyIDs)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *SetReturnKeyValueTags)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *SetReturnLongDescription)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *SetReturnMetadata)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *SetReturnChildren)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *SetReturnAdditionalPreviews)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *SetReturnTotalOnly)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *SetReturnPlaytimeStats)(ISteamUGC*, unsigned __int64, unsigned int);
		bool (__fastcall *SetLanguage)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *SetAllowCachedResponse)(ISteamUGC*, unsigned __int64, unsigned int);
		bool (__fastcall *SetAdminQuery)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *SetCloudFileNameFilter)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *SetMatchAnyTag)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *SetSearchText)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *SetRankedByTrendDays)(ISteamUGC*, unsigned __int64, unsigned int);
		bool (__fastcall *SetTimeCreatedDateRange)(ISteamUGC*, unsigned __int64, unsigned int, unsigned int);
		bool (__fastcall *SetTimeUpdatedDateRange)(ISteamUGC*, unsigned __int64, unsigned int, unsigned int);
		bool (__fastcall *AddRequiredKeyValueTag)(ISteamUGC*, unsigned __int64, const char*, const char*);
		unsigned __int64 (__fastcall *RequestUGCDetails)(ISteamUGC*, unsigned __int64, unsigned int);
		unsigned __int64 (__fastcall *CreateItem)(ISteamUGC*, unsigned int, EWorkshopFileType);
		unsigned __int64 (__fastcall *StartItemUpdate)(ISteamUGC*, unsigned int, unsigned __int64);
		bool (__fastcall *SetItemTitle)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *SetItemDescription)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *SetItemUpdateLanguage)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *SetItemMetadata)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *SetItemVisibility)(ISteamUGC*, unsigned __int64, ERemoteStoragePublishedFileVisibility);
		bool (__fastcall *SetItemTags)(ISteamUGC*, unsigned __int64, const SteamParamStringArray_t*, bool);
		bool (__fastcall *SetItemContent)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *SetItemPreview)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *SetAllowLegacyUpload)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *RemoveAllItemKeyValueTags)(ISteamUGC*, unsigned __int64);
		bool (__fastcall *RemoveItemKeyValueTags)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *AddItemKeyValueTag)(ISteamUGC*, unsigned __int64, const char*, const char*);
		bool (__fastcall *AddItemPreviewFile)(ISteamUGC*, unsigned __int64, const char*, EItemPreviewType);
		bool (__fastcall *AddItemPreviewVideo)(ISteamUGC*, unsigned __int64, const char*);
		bool (__fastcall *UpdateItemPreviewFile)(ISteamUGC*, unsigned __int64, unsigned int, const char*);
		bool (__fastcall *UpdateItemPreviewVideo)(ISteamUGC*, unsigned __int64, unsigned int, const char*);
		bool (__fastcall *RemoveItemPreview)(ISteamUGC*, unsigned __int64, unsigned int);
		bool (__fastcall *AddContentDescriptor)(ISteamUGC*, unsigned __int64, EUGCContentDescriptorID);
		bool (__fastcall *RemoveContentDescriptor)(ISteamUGC*, unsigned __int64, EUGCContentDescriptorID);
		bool (__fastcall *SetRequiredGameVersions)(ISteamUGC*, unsigned __int64, const char*, const char*);
		unsigned __int64 (__fastcall *SubmitItemUpdate)(ISteamUGC*, unsigned __int64, const char*);
		EItemUpdateStatus (__fastcall *GetItemUpdateProgress)(ISteamUGC*, unsigned __int64, unsigned __int64*, unsigned __int64*);
		unsigned __int64 (__fastcall *SetUserItemVote)(ISteamUGC*, unsigned __int64, bool);
		unsigned __int64 (__fastcall *GetUserItemVote)(ISteamUGC*, unsigned __int64);
		unsigned __int64 (__fastcall *AddItemToFavorites)(ISteamUGC*, unsigned int, unsigned __int64);
		unsigned __int64 (__fastcall *RemoveItemFromFavorites)(ISteamUGC*, unsigned int, unsigned __int64);
		unsigned __int64 (__fastcall *SubscribeItem)(ISteamUGC*, unsigned __int64);
		unsigned __int64 (__fastcall *UnsubscribeItem)(ISteamUGC*, unsigned __int64);
		unsigned int (__fastcall *GetNumSubscribedItems)(ISteamUGC*, bool);
		unsigned int (__fastcall *GetSubscribedItems)(ISteamUGC*, unsigned __int64*, unsigned int, bool);
		unsigned int (__fastcall *GetItemState)(ISteamUGC*, unsigned __int64);
		bool (__fastcall *GetItemInstallInfo)(ISteamUGC*, unsigned __int64, unsigned __int64*, char*, unsigned int, unsigned int*);
		bool (__fastcall *GetItemDownloadInfo)(ISteamUGC*, unsigned __int64, unsigned __int64*, unsigned __int64*);
		bool (__fastcall *DownloadItem)(ISteamUGC*, unsigned __int64, bool);
		bool (__fastcall *BInitWorkshopForGameServer)(ISteamUGC*, unsigned int, const char*);
		void (__fastcall *SuspendDownloads)(ISteamUGC*, bool);
		unsigned __int64 (__fastcall *StartPlaytimeTracking)(ISteamUGC*, unsigned __int64*, unsigned int);
		unsigned __int64 (__fastcall *StopPlaytimeTracking)(ISteamUGC*, unsigned __int64*, unsigned int);
		unsigned __int64 (__fastcall *StopPlaytimeTrackingForAllItems)(ISteamUGC*);
		unsigned __int64 (__fastcall *AddDependency)(ISteamUGC*, unsigned __int64, unsigned __int64);
		unsigned __int64 (__fastcall *RemoveDependency)(ISteamUGC*, unsigned __int64, unsigned __int64);
		unsigned __int64 (__fastcall *AddAppDependency)(ISteamUGC*, unsigned __int64, unsigned int);
		unsigned __int64 (__fastcall *RemoveAppDependency)(ISteamUGC*, unsigned __int64, unsigned int);
		unsigned __int64 (__fastcall *GetAppDependencies)(ISteamUGC*, unsigned __int64);
		unsigned __int64 (__fastcall *DeleteItem)(ISteamUGC*, unsigned __int64);
		bool (__fastcall *ShowWorkshopEULA)(ISteamUGC*);
		unsigned __int64 (__fastcall *GetWorkshopEULAStatus)(ISteamUGC*);
		unsigned int (__fastcall *GetUserContentDescriptorPreferences)(ISteamUGC*, EUGCContentDescriptorID*, unsigned int);
		bool (__fastcall *SetItemsDisabledLocally)(ISteamUGC*, unsigned __int64*, unsigned int, bool);
		bool (__fastcall *SetSubscriptionsLoadOrder)(ISteamUGC*, unsigned __int64*, unsigned int);

		vtbl() = delete;
	};

	ISteamUGC() = delete;

	virtual unsigned __int64 virtual_CreateQueryUserUGCRequest(unsigned int, EUserUGCList, EUGCMatchingUGCType, EUserUGCListSortOrder, unsigned int, unsigned int, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_CreateQueryAllUGCRequest(EUGCQuery, EUGCMatchingUGCType, unsigned int, unsigned int, const char*)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_CreateQueryAllUGCRequest_2(EUGCQuery, EUGCMatchingUGCType, unsigned int, unsigned int, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_CreateQueryUGCDetailsRequest(unsigned __int64*, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_SendQueryUGCRequest(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_GetQueryUGCResult(unsigned __int64, unsigned int, SteamUGCDetails_t*)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned int virtual_GetQueryUGCNumTags(unsigned __int64, unsigned int)
	{
		return *(unsigned int*)nullptr;
	}

	virtual bool virtual_GetQueryUGCTag(unsigned __int64, unsigned int, unsigned int, char*, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetQueryUGCTagDisplayName(unsigned __int64, unsigned int, unsigned int, char*, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetQueryUGCPreviewURL(unsigned __int64, unsigned int, char*, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetQueryUGCMetadata(unsigned __int64, unsigned int, char*, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetQueryUGCChildren(unsigned __int64, unsigned int, unsigned __int64*, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetQueryUGCStatistic(unsigned __int64, unsigned int, EItemStatistic, unsigned __int64*)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned int virtual_GetQueryUGCNumAdditionalPreviews(unsigned __int64, unsigned int)
	{
		return *(unsigned int*)nullptr;
	}

	virtual bool virtual_GetQueryUGCAdditionalPreview(unsigned __int64, unsigned int, unsigned int, char*, unsigned int, char*, unsigned int, EItemPreviewType*)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned int virtual_GetQueryUGCNumKeyValueTags(unsigned __int64, unsigned int)
	{
		return *(unsigned int*)nullptr;
	}

	virtual bool virtual_GetQueryUGCKeyValueTag(unsigned __int64, unsigned int, const char*, char*, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetQueryUGCKeyValueTag_2(unsigned __int64, unsigned int, unsigned int, char*, unsigned int, char*, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned int virtual_GetNumSupportedGameVersions(unsigned __int64, unsigned int)
	{
		return *(unsigned int*)nullptr;
	}

	virtual bool virtual_GetSupportedGameVersionData(unsigned __int64, unsigned int, unsigned int, char*, char*, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned int virtual_GetQueryUGCContentDescriptors(unsigned __int64, unsigned int, EUGCContentDescriptorID*, unsigned int)
	{
		return *(unsigned int*)nullptr;
	}

	virtual bool virtual_ReleaseQueryUGCRequest(unsigned __int64)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_AddRequiredTag(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_AddRequiredTagGroup(unsigned __int64, const SteamParamStringArray_t*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_AddExcludedTag(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetReturnOnlyIDs(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetReturnKeyValueTags(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetReturnLongDescription(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetReturnMetadata(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetReturnChildren(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetReturnAdditionalPreviews(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetReturnTotalOnly(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetReturnPlaytimeStats(unsigned __int64, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetLanguage(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetAllowCachedResponse(unsigned __int64, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetAdminQuery(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetCloudFileNameFilter(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetMatchAnyTag(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetSearchText(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetRankedByTrendDays(unsigned __int64, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetTimeCreatedDateRange(unsigned __int64, unsigned int, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetTimeUpdatedDateRange(unsigned __int64, unsigned int, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_AddRequiredKeyValueTag(unsigned __int64, const char*, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned __int64 virtual_RequestUGCDetails(unsigned __int64, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_CreateItem(unsigned int, EWorkshopFileType)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_StartItemUpdate(unsigned int, unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_SetItemTitle(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetItemDescription(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetItemUpdateLanguage(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetItemMetadata(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetItemVisibility(unsigned __int64, ERemoteStoragePublishedFileVisibility)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetItemTags(unsigned __int64, const SteamParamStringArray_t*, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetItemContent(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetItemPreview(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetAllowLegacyUpload(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_RemoveAllItemKeyValueTags(unsigned __int64)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_RemoveItemKeyValueTags(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_AddItemKeyValueTag(unsigned __int64, const char*, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_AddItemPreviewFile(unsigned __int64, const char*, EItemPreviewType)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_AddItemPreviewVideo(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_UpdateItemPreviewFile(unsigned __int64, unsigned int, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_UpdateItemPreviewVideo(unsigned __int64, unsigned int, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_RemoveItemPreview(unsigned __int64, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_AddContentDescriptor(unsigned __int64, EUGCContentDescriptorID)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_RemoveContentDescriptor(unsigned __int64, EUGCContentDescriptorID)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetRequiredGameVersions(unsigned __int64, const char*, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned __int64 virtual_SubmitItemUpdate(unsigned __int64, const char*)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual EItemUpdateStatus virtual_GetItemUpdateProgress(unsigned __int64, unsigned __int64*, unsigned __int64*)
	{
		return *(EItemUpdateStatus*)nullptr;
	}

	virtual unsigned __int64 virtual_SetUserItemVote(unsigned __int64, bool)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_GetUserItemVote(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_AddItemToFavorites(unsigned int, unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_RemoveItemFromFavorites(unsigned int, unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_SubscribeItem(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_UnsubscribeItem(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned int virtual_GetNumSubscribedItems(bool)
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_GetSubscribedItems(unsigned __int64*, unsigned int, bool)
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_GetItemState(unsigned __int64)
	{
		return *(unsigned int*)nullptr;
	}

	virtual bool virtual_GetItemInstallInfo(unsigned __int64, unsigned __int64*, char*, unsigned int, unsigned int*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetItemDownloadInfo(unsigned __int64, unsigned __int64*, unsigned __int64*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_DownloadItem(unsigned __int64, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_BInitWorkshopForGameServer(unsigned int, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual void virtual_SuspendDownloads(bool)
	{
	}

	virtual unsigned __int64 virtual_StartPlaytimeTracking(unsigned __int64*, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_StopPlaytimeTracking(unsigned __int64*, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_StopPlaytimeTrackingForAllItems()
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_AddDependency(unsigned __int64, unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_RemoveDependency(unsigned __int64, unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_AddAppDependency(unsigned __int64, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_RemoveAppDependency(unsigned __int64, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_GetAppDependencies(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_DeleteItem(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_ShowWorkshopEULA()
	{
		return *(bool*)nullptr;
	}

	virtual unsigned __int64 virtual_GetWorkshopEULAStatus()
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned int virtual_GetUserContentDescriptorPreferences(EUGCContentDescriptorID*, unsigned int)
	{
		return *(unsigned int*)nullptr;
	}

	virtual bool virtual_SetItemsDisabledLocally(unsigned __int64*, unsigned int, bool)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_SetSubscriptionsLoadOrder(unsigned __int64*, unsigned int)
	{
		return *(bool*)nullptr;
	}
};

struct ISteamRemoteStorage
{
	struct vtbl
	{
		bool (__fastcall *FileWrite)(ISteamRemoteStorage*, const char*, const void*, int);
		int (__fastcall *FileRead)(ISteamRemoteStorage*, const char*, void*, int);
		unsigned __int64 (__fastcall *FileWriteAsync)(ISteamRemoteStorage*, const char*, const void*, unsigned int);
		unsigned __int64 (__fastcall *FileReadAsync)(ISteamRemoteStorage*, const char*, unsigned int, unsigned int);
		bool (__fastcall *FileReadAsyncComplete)(ISteamRemoteStorage*, unsigned __int64, void*, unsigned int);
		bool (__fastcall *FileForget)(ISteamRemoteStorage*, const char*);
		bool (__fastcall *FileDelete)(ISteamRemoteStorage*, const char*);
		unsigned __int64 (__fastcall *FileShare)(ISteamRemoteStorage*, const char*);
		bool (__fastcall *SetSyncPlatforms)(ISteamRemoteStorage*, const char*, ERemoteStoragePlatform);
		unsigned __int64 (__fastcall *FileWriteStreamOpen)(ISteamRemoteStorage*, const char*);
		bool (__fastcall *FileWriteStreamWriteChunk)(ISteamRemoteStorage*, unsigned __int64, const void*, int);
		bool (__fastcall *FileWriteStreamClose)(ISteamRemoteStorage*, unsigned __int64);
		bool (__fastcall *FileWriteStreamCancel)(ISteamRemoteStorage*, unsigned __int64);
		bool (__fastcall *FileExists)(ISteamRemoteStorage*, const char*);
		bool (__fastcall *FilePersisted)(ISteamRemoteStorage*, const char*);
		int (__fastcall *GetFileSize)(ISteamRemoteStorage*, const char*);
		__int64 (__fastcall *GetFileTimestamp)(ISteamRemoteStorage*, const char*);
		ERemoteStoragePlatform (__fastcall *GetSyncPlatforms)(ISteamRemoteStorage*, const char*);
		int (__fastcall *GetFileCount)(ISteamRemoteStorage*);
		const char* (__fastcall *GetFileNameAndSize)(ISteamRemoteStorage*, int, int*);
		bool (__fastcall *GetQuota)(ISteamRemoteStorage*, unsigned __int64*, unsigned __int64*);
		bool (__fastcall *IsCloudEnabledForAccount)(ISteamRemoteStorage*);
		bool (__fastcall *IsCloudEnabledForApp)(ISteamRemoteStorage*);
		void (__fastcall *SetCloudEnabledForApp)(ISteamRemoteStorage*, bool);
		unsigned __int64 (__fastcall *UGCDownload)(ISteamRemoteStorage*, unsigned __int64, unsigned int);
		bool (__fastcall *GetUGCDownloadProgress)(ISteamRemoteStorage*, unsigned __int64, int*, int*);
		bool (__fastcall *GetUGCDetails)(ISteamRemoteStorage*, unsigned __int64, unsigned int*, char**, int*, CSteamID*);
		int (__fastcall *UGCRead)(ISteamRemoteStorage*, unsigned __int64, void*, int, unsigned int, EUGCReadAction);
		int (__fastcall *GetCachedUGCCount)(ISteamRemoteStorage*);
		unsigned __int64 (__fastcall *GetCachedUGCHandle)(ISteamRemoteStorage*, int);
		unsigned __int64 (__fastcall *PublishWorkshopFile)(ISteamRemoteStorage*, const char*, const char*, unsigned int, const char*, const char*, ERemoteStoragePublishedFileVisibility, SteamParamStringArray_t*, EWorkshopFileType);
		unsigned __int64 (__fastcall *CreatePublishedFileUpdateRequest)(ISteamRemoteStorage*, unsigned __int64);
		bool (__fastcall *UpdatePublishedFileFile)(ISteamRemoteStorage*, unsigned __int64, const char*);
		bool (__fastcall *UpdatePublishedFilePreviewFile)(ISteamRemoteStorage*, unsigned __int64, const char*);
		bool (__fastcall *UpdatePublishedFileTitle)(ISteamRemoteStorage*, unsigned __int64, const char*);
		bool (__fastcall *UpdatePublishedFileDescription)(ISteamRemoteStorage*, unsigned __int64, const char*);
		bool (__fastcall *UpdatePublishedFileVisibility)(ISteamRemoteStorage*, unsigned __int64, ERemoteStoragePublishedFileVisibility);
		bool (__fastcall *UpdatePublishedFileTags)(ISteamRemoteStorage*, unsigned __int64, SteamParamStringArray_t*);
		unsigned __int64 (__fastcall *CommitPublishedFileUpdate)(ISteamRemoteStorage*, unsigned __int64);
		unsigned __int64 (__fastcall *GetPublishedFileDetails)(ISteamRemoteStorage*, unsigned __int64, unsigned int);
		unsigned __int64 (__fastcall *DeletePublishedFile)(ISteamRemoteStorage*, unsigned __int64);
		unsigned __int64 (__fastcall *EnumerateUserPublishedFiles)(ISteamRemoteStorage*, unsigned int);
		unsigned __int64 (__fastcall *SubscribePublishedFile)(ISteamRemoteStorage*, unsigned __int64);
		unsigned __int64 (__fastcall *EnumerateUserSubscribedFiles)(ISteamRemoteStorage*, unsigned int);
		unsigned __int64 (__fastcall *UnsubscribePublishedFile)(ISteamRemoteStorage*, unsigned __int64);
		bool (__fastcall *UpdatePublishedFileSetChangeDescription)(ISteamRemoteStorage*, unsigned __int64, const char*);
		unsigned __int64 (__fastcall *GetPublishedItemVoteDetails)(ISteamRemoteStorage*, unsigned __int64);
		unsigned __int64 (__fastcall *UpdateUserPublishedItemVote)(ISteamRemoteStorage*, unsigned __int64, bool);
		unsigned __int64 (__fastcall *GetUserPublishedItemVoteDetails)(ISteamRemoteStorage*, unsigned __int64);
		unsigned __int64 (__fastcall *EnumerateUserSharedWorkshopFiles)(ISteamRemoteStorage*, CSteamID, unsigned int, SteamParamStringArray_t*, SteamParamStringArray_t*);
		unsigned __int64 (__fastcall *PublishVideo)(ISteamRemoteStorage*, EWorkshopVideoProvider, const char*, const char*, const char*, unsigned int, const char*, const char*, ERemoteStoragePublishedFileVisibility, SteamParamStringArray_t*);
		unsigned __int64 (__fastcall *SetUserPublishedFileAction)(ISteamRemoteStorage*, unsigned __int64, EWorkshopFileAction);
		unsigned __int64 (__fastcall *EnumeratePublishedFilesByUserAction)(ISteamRemoteStorage*, EWorkshopFileAction, unsigned int);
		unsigned __int64 (__fastcall *EnumeratePublishedWorkshopFiles)(ISteamRemoteStorage*, EWorkshopEnumerationType, unsigned int, unsigned int, unsigned int, SteamParamStringArray_t*, SteamParamStringArray_t*);
		unsigned __int64 (__fastcall *UGCDownloadToLocation)(ISteamRemoteStorage*, unsigned __int64, const char*, unsigned int);
		int (__fastcall *GetLocalFileChangeCount)(ISteamRemoteStorage*);
		const char* (__fastcall *GetLocalFileChange)(ISteamRemoteStorage*, int, ERemoteStorageLocalFileChange*, ERemoteStorageFilePathType*);
		bool (__fastcall *BeginFileWriteBatch)(ISteamRemoteStorage*);
		bool (__fastcall *EndFileWriteBatch)(ISteamRemoteStorage*);

		vtbl() = delete;
	};

	ISteamRemoteStorage() = delete;

	virtual bool virtual_FileWrite(const char*, const void*, int)
	{
		return *(bool*)nullptr;
	}

	virtual int virtual_FileRead(const char*, void*, int)
	{
		return *(int*)nullptr;
	}

	virtual unsigned __int64 virtual_FileWriteAsync(const char*, const void*, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_FileReadAsync(const char*, unsigned int, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_FileReadAsyncComplete(unsigned __int64, void*, unsigned int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_FileForget(const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_FileDelete(const char*)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned __int64 virtual_FileShare(const char*)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_SetSyncPlatforms(const char*, ERemoteStoragePlatform)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned __int64 virtual_FileWriteStreamOpen(const char*)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_FileWriteStreamWriteChunk(unsigned __int64, const void*, int)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_FileWriteStreamClose(unsigned __int64)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_FileWriteStreamCancel(unsigned __int64)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_FileExists(const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_FilePersisted(const char*)
	{
		return *(bool*)nullptr;
	}

	virtual int virtual_GetFileSize(const char*)
	{
		return *(int*)nullptr;
	}

	virtual __int64 virtual_GetFileTimestamp(const char*)
	{
		return *(__int64*)nullptr;
	}

	virtual ERemoteStoragePlatform virtual_GetSyncPlatforms(const char*)
	{
		return *(ERemoteStoragePlatform*)nullptr;
	}

	virtual int virtual_GetFileCount()
	{
		return *(int*)nullptr;
	}

	virtual const char* virtual_GetFileNameAndSize(int, int*)
	{
		return *(const char**)nullptr;
	}

	virtual bool virtual_GetQuota(unsigned __int64*, unsigned __int64*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_IsCloudEnabledForAccount()
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_IsCloudEnabledForApp()
	{
		return *(bool*)nullptr;
	}

	virtual void virtual_SetCloudEnabledForApp(bool)
	{
	}

	virtual unsigned __int64 virtual_UGCDownload(unsigned __int64, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_GetUGCDownloadProgress(unsigned __int64, int*, int*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_GetUGCDetails(unsigned __int64, unsigned int*, char**, int*, CSteamID*)
	{
		return *(bool*)nullptr;
	}

	virtual int virtual_UGCRead(unsigned __int64, void*, int, unsigned int, EUGCReadAction)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_GetCachedUGCCount()
	{
		return *(int*)nullptr;
	}

	virtual unsigned __int64 virtual_GetCachedUGCHandle(int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_PublishWorkshopFile(const char*, const char*, unsigned int, const char*, const char*, ERemoteStoragePublishedFileVisibility, SteamParamStringArray_t*, EWorkshopFileType)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_CreatePublishedFileUpdateRequest(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_UpdatePublishedFileFile(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_UpdatePublishedFilePreviewFile(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_UpdatePublishedFileTitle(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_UpdatePublishedFileDescription(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_UpdatePublishedFileVisibility(unsigned __int64, ERemoteStoragePublishedFileVisibility)
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_UpdatePublishedFileTags(unsigned __int64, SteamParamStringArray_t*)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned __int64 virtual_CommitPublishedFileUpdate(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_GetPublishedFileDetails(unsigned __int64, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_DeletePublishedFile(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_EnumerateUserPublishedFiles(unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_SubscribePublishedFile(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_EnumerateUserSubscribedFiles(unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_UnsubscribePublishedFile(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual bool virtual_UpdatePublishedFileSetChangeDescription(unsigned __int64, const char*)
	{
		return *(bool*)nullptr;
	}

	virtual unsigned __int64 virtual_GetPublishedItemVoteDetails(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_UpdateUserPublishedItemVote(unsigned __int64, bool)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_GetUserPublishedItemVoteDetails(unsigned __int64)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_EnumerateUserSharedWorkshopFiles(CSteamID, unsigned int, SteamParamStringArray_t*, SteamParamStringArray_t*)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_PublishVideo(EWorkshopVideoProvider, const char*, const char*, const char*, unsigned int, const char*, const char*, ERemoteStoragePublishedFileVisibility, SteamParamStringArray_t*)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_SetUserPublishedFileAction(unsigned __int64, EWorkshopFileAction)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_EnumeratePublishedFilesByUserAction(EWorkshopFileAction, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_EnumeratePublishedWorkshopFiles(EWorkshopEnumerationType, unsigned int, unsigned int, unsigned int, SteamParamStringArray_t*, SteamParamStringArray_t*)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual unsigned __int64 virtual_UGCDownloadToLocation(unsigned __int64, const char*, unsigned int)
	{
		return *(unsigned __int64*)nullptr;
	}

	virtual int virtual_GetLocalFileChangeCount()
	{
		return *(int*)nullptr;
	}

	virtual const char* virtual_GetLocalFileChange(int, ERemoteStorageLocalFileChange*, ERemoteStorageFilePathType*)
	{
		return *(const char**)nullptr;
	}

	virtual bool virtual_BeginFileWriteBatch()
	{
		return *(bool*)nullptr;
	}

	virtual bool virtual_EndFileWriteBatch()
	{
		return *(bool*)nullptr;
	}
};

struct IDPProvider
{
	struct vtbl
	{
		void (__fastcall *Connect)(IDPProvider*, int, const char*);
		bool (__fastcall *IsConnected)(IDPProvider*);
		void (__fastcall *Listen)(IDPProvider*, int, const char*);
		bool (__fastcall *Pump)(IDPProvider*, DP_Event*);
		void (__fastcall *Close)(IDPProvider*);
		void (__fastcall *RequestSessionDetails)(IDPProvider*, int);
		void (__fastcall *AllowJoin)(IDPProvider*, bool);
		void (__fastcall *SetVersion)(IDPProvider*, const char*);
		bool (__fastcall *IsBackendConnected)(IDPProvider*);
		void (__fastcall *Destruct)(IDPProvider*);

		vtbl() = delete;
	};

	IDPProvider() = delete;

	virtual void virtual_Connect(int, const char*)
	{
	}

	virtual bool virtual_IsConnected()
	{
		return *(bool*)nullptr;
	}

	virtual void virtual_Listen(int, const char*)
	{
	}

	virtual bool virtual_Pump(DP_Event*)
	{
		return *(bool*)nullptr;
	}

	virtual void virtual_Close()
	{
	}

	virtual void virtual_RequestSessionDetails(int)
	{
	}

	virtual void virtual_AllowJoin(bool)
	{
	}

	virtual void virtual_SetVersion(const char*)
	{
	}

	virtual bool virtual_IsBackendConnected()
	{
		return *(bool*)nullptr;
	}

	virtual void virtual_Destruct()
	{
	}
};

struct IDPPeer
{
	struct vtbl
	{
		void (__fastcall *Send)(IDPPeer*, DP_Packet*, int);
		DP_Packet* (__fastcall *GetFrontPacket)(IDPPeer*);
		int (__fastcall *HasData)(IDPPeer*);
		void (__fastcall *Disconnect)(IDPPeer*);
		void (__fastcall *GetAddress)(IDPPeer*, char*, unsigned __int64);
		void (__fastcall *Destruct)(IDPPeer*);

		vtbl() = delete;
	};

	int m_packetSentCount;
	int m_packetReceivedCount;

	IDPPeer() = delete;

	virtual void virtual_Send(DP_Packet*, int)
	{
	}

	virtual DP_Packet* virtual_GetFrontPacket()
	{
		return *(DP_Packet**)nullptr;
	}

	virtual int virtual_HasData()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_Disconnect()
	{
	}

	virtual void virtual_GetAddress(char*, unsigned __int64)
	{
	}

	virtual void virtual_Destruct()
	{
	}
};

namespace EEex
{
	enum class ProjectileType : __int32
	{
		Unknown = 1,
		CProjectile = 2,
		CProjectileAmbiant = 4,
		CProjectileArea = 8,
		CProjectileBAM = 16,
		CProjectileChain = 32,
		CProjectileColorSpray = 64,
		CProjectileConeOfCold = 128,
		CProjectileFall = 256,
		CProjectileFireHands = 512,
		CProjectileInstant = 1024,
		CProjectileMulti = 2048,
		CProjectileMushroom = 4096,
		CProjectileNewScorcher = 8192,
		CProjectileScorcher = 16384,
		CProjectileSegment = 32768,
		CProjectileSkyStrike = 65536,
		CProjectileSkyStrikeBAM = 131072,
		CProjectileSpellHit = 262144,
		CProjectileTravelDoor = 524288,
	};

	extern bool bInTrackedResponse;
	extern bool bNoUUID;
	extern bool bStripUUID;
	extern byte CGameSprite_Hit_Roll;
	extern bool Actionbar_SuppressingListeners;
	extern bool AIBase_LuaHook_OnEventTriggerSet_Enabled;
	extern bool Menu_LuaHook_BeforeListRenderingItem_Enabled;
	extern bool Menu_UniversalScrollbarPadCollapsing;
	extern bool Opcode_LuaHook_AfterListsResolved_Enabled;
	extern bool Opcode_LuaHook_DeferredAfterListsResolved_Enabled;
	extern bool Projectile_LuaHook_GlobalMutators_Enabled;
	extern bool Sprite_LuaHook_CheckBlockWeaponHit_Enabled;
	extern bool StutterDetector_Enabled;
	extern int UncapFPS_BusyWaitThreshold;
	extern int UncapFPS_FPSLimit;
	extern bool UncapFPS_FPSLimitEnabled;
	extern bool UncapFPS_FullscreenVRR;
	extern int UncapFPS_LuaGCSteps;
	extern bool UncapFPS_RemoveMiddleMouseScrollMultiplier;

	bool CanAttackWithLeftHand(CGameSprite* pSprite);
	uiItem* CreateTemplateFromCopy(lua_State* L, const char* menuName, const char* templateName, uiItem* pItem);
	void DeepCopy(lua_State* L);
	void DrawSlicedRect(lua_State* L);
	void DrawSlicedRectNum(lua_State* L);
	void DestroyAllTemplates(lua_State* L, const char* menuName);
	void FakeAttackRoll(lua_State* L, CGameSprite* source, CGameSprite* target, CItem* curWeaponIn, int curAttackNum, int leftHand);
	void ForceScrollbarRenderForItemName(lua_State* L);
	const char* FormatPointerAsEngine(uintptr_t ptr);
	int GetExtendedStatValue(CGameSprite* pSprite, int exStatID);
	int GetHighestRefreshRate();
	void GetINIString(lua_State* L, const char* iniPath, const char* section, const char* key, const char* def);
	long long GetMicroseconds();
	void GetProjectileStartingPos(lua_State* L, CProjectile* pProjectile, CGameArea* pArea, CGameAIBase* pSourceObject, CGameObject* pTargetObject, int nTargetPosX, int nTargetPosY, int nHeight);
	CGameSprite* GetSpriteFromUUID(uint64_t uuid);
	void GetTextWidthHeight(lua_State* L, const char* sText, const char* sFont, int nPointSize, bool bUseFontZoom);
	void GetWeaponHitChance(lua_State* L, CGameSprite* source, CGameSprite* target, CItem* curWeaponIn, int curAttackNum, int leftHand);
	void HookIntegrityWatchdogIgnoreRegisters(uintptr_t address, size_t instance, EEex_HookIntegrityWatchdogRegister registers);
	void HookIntegrityWatchdogIgnoreStackRange(uintptr_t address, size_t instance, int lowerBound, int upperBound);
	uiItem* InjectTemplateInstance(lua_State* L, const char* menuName, const char* templateName, int instanceId, int x, int y);
	bool IsDefaultAttackCursor();
	bool IsImmuneToWeapon(CGameSprite* pSprite, CGameSprite* pTarget, byte nWeaponSlot, CItem* pWeapon, int nWeaponAbility);
	bool IsMarshallingCopy();
	bool IsPlayerScript(CAIScript* pScript);
	long MatchObject(lua_State* L, CGameObject* pStartObject, const char* matchChunk, int nNearest, int range, EEex_MatchObjectFlags flags);
	void OnTargetExecutableInitialized();
	void OpenDebugWindow();
	void RegisterSlicedRect(lua_State* L);
	void RegisterTrace(const char* name, uintptr_t functionAddress, int64_t logTimeThreshold);
	void SetINIString(const char* iniPath, const char* section, const char* key, const char* value);
	void SetUIItemExtraScrollbarPad(uiItem* pItem, int nExtraPad);
	void SetUIItemScrollbarPadCollapses(uiItem* pItem, bool bCollapseScrollbarPadWhenHidden);
	void SetUncapFPSEnabled(bool bEnabled);
	void SetVSyncEnabled(bool bEnabled, bool bResetDevice);
	bool ShouldEffectBypassOp120(CGameEffect* pEffect);
	void UpdateLastScrollTime();
	void WriteProfilerHooks();
};

struct ConstCharString
{
	const char* data;

	ConstCharString() = delete;

	char getChar(size_t index)
	{
		return data[index];
	}

	void set(const char* toSet)
	{
		size_t len = strlen(toSet);
		char* newStr = (char*)p_malloc(len + 1);
		memcpy((void*)newStr, toSet, len);
		data = newStr;
	}

	void setL(const char* toSet, size_t neededLen)
	{
		size_t cpyLen = strlen(toSet);
		if (cpyLen > neededLen) {
			cpyLen = neededLen;
		}
		char* newStr = (char*)p_malloc(neededLen);
		memcpy((void*)newStr, toSet, cpyLen);
		if (cpyLen < neededLen) {
			memset((void*)(newStr + cpyLen), 0, neededLen - cpyLen);
		}
		data = newStr;
	}

	void setReference(ConstCharString* other)
	{
		data = other->data;
	}

	void pointTo(uintptr_t toSet)
	{
		data = (const char*)toSet;
	}

	const char* get()
	{
		return data;
	}

	void free()
	{
		p_free((void*)data);
	}
};

struct CharString
{
	char* data;

	CharString() = delete;

	char getChar(size_t index)
	{
		return data[index];
	}

	void setChar(size_t index, char toSet)
	{
		data[index] = toSet;
	}

	void set(const char* toSet)
	{
		size_t len = strlen(toSet);
		char* newStr = (char*)p_malloc(len + 1);
		memcpy((void*)newStr, toSet, len);
		data = newStr;
	}

	void setL(const char* toSet, size_t neededLen)
	{
		size_t cpyLen = strlen(toSet);
		if (cpyLen > neededLen) {
			cpyLen = neededLen;
		}
		char* newStr = (char*)p_malloc(neededLen);
		memcpy((void*)newStr, toSet, cpyLen);
		if (cpyLen < neededLen) {
			memset((void*)(newStr + cpyLen), 0, neededLen - cpyLen);
		}
		data = newStr;
	}

	void write(const char* toSet)
	{
		strcpy(data, toSet);
	}

	void writeL(const char* toSet, size_t neededLen)
	{
		size_t cpyLen = strlen(toSet);
		if (cpyLen > neededLen) {
			cpyLen = neededLen;
		}
		memcpy((void*)data, toSet, cpyLen);
		if (cpyLen < neededLen) {
			memset((void*)(data + cpyLen), 0, neededLen - cpyLen);
		}
	}

	void setReference(CharString* other)
	{
		data = other->data;
	}

	void pointTo(uintptr_t toSet)
	{
		data = (char*)toSet;
	}

	char* get()
	{
		return data;
	}

	void getL(lua_State* L, size_t length)
	{
		char* localCopy = (char*)alloca(length + 1);
		size_t i = 0;
		for (; i < length; ++i) {
			char readVal = data[i];
			if (readVal == '\0') {
				break;
			}
			localCopy[i] = readVal;
		}
		localCopy[i] = '\0';
		lua_pushstring(L, localCopy);
	}

	void free()
	{
		if (data) {
			p_free(data);
		}
	}
};

struct CVidPoly
{
	CVIDPOLY_VERTEX* m_pVertices;
	int m_nVertices;
	_EdgeDescription* m_pET;
	_EdgeDescription* m_pAET;
	void (__fastcall *m_pDrawHLineFunction)(CVidPoly*, void*, int, int, unsigned int, const CRect*, const CPoint*);

	CVidPoly() = delete;
};

struct CTimerWorld
{
	unsigned int m_gameTime;
	unsigned __int8 m_active;
	unsigned __int8 m_nLastPercentage;

	CTimerWorld() = delete;

	typedef void (__thiscall *type_StartTime)(CTimerWorld* pThis);
	static type_StartTime p_StartTime;

	void StartTime()
	{
		p_StartTime(this);
	}
};

struct CString
{
	char* m_pchData;

	CString() = delete;

	typedef void (__thiscall *type_Construct_Overload_String)(CString* pThis, const char* lpsz);
	static type_Construct_Overload_String p_Construct_Overload_String;

	typedef void (__thiscall *type_Construct_Overload_CString)(CString* pThis, const CString* other);
	static type_Construct_Overload_CString p_Construct_Overload_CString;

	typedef void (__thiscall *type_Destruct)(CString* pThis);
	static type_Destruct p_Destruct;

	typedef void (__thiscall *type_MakeUpper)(CString* pThis);
	static type_MakeUpper p_MakeUpper;

	typedef void (__thiscall *type_AssignmentOperator_Overload_String)(const CString* pThis, const char* lpsz);
	static type_AssignmentOperator_Overload_String p_AssignmentOperator_Overload_String;

	typedef void (__thiscall *type_AssignmentOperator_Overload_CString)(const CString* pThis, const CString* other);
	static type_AssignmentOperator_Overload_CString p_AssignmentOperator_Overload_CString;

	typedef void (__cdecl *type_Format)(CString* pThis, const char* pszFormat, ...);
	static type_Format p_Format;

	typedef CString& (__thiscall *type_AdditionAssignmentOperator_Overload_CString)(CString* pThis, const CString* other);
	static type_AdditionAssignmentOperator_Overload_CString p_AdditionAssignmentOperator_Overload_CString;

	typedef CString& (__thiscall *type_AdditionAssignmentOperator_Overload_String)(CString* pThis, const char* other);
	static type_AdditionAssignmentOperator_Overload_String p_AdditionAssignmentOperator_Overload_String;

	void Construct(const char* lpsz)
	{
		p_Construct_Overload_String(this, lpsz);
	}

	void Construct(const CString* other)
	{
		p_Construct_Overload_CString(this, other);
	}

	void Destruct()
	{
		p_Destruct(this);
	}

	void Construct();

	void Construct(const CString& other)
	{
		p_Construct_Overload_CString(this, &other);
	}

	void MakeUpper()
	{
		p_MakeUpper(this);
	}

	void operator=(const char* lpsz) const
	{
		p_AssignmentOperator_Overload_String(this, lpsz);
	}

	void operator=(const CString* other) const
	{
		p_AssignmentOperator_Overload_CString(this, other);
	}

	template<typename... VarArgs>
	void Format(const char* pszFormat, VarArgs... varArgs)
	{
		p_Format(this, pszFormat, varArgs...);
	}

	CString& operator+=(const CString* other)
	{
		return p_AdditionAssignmentOperator_Overload_CString(this, other);
	}

	CString& operator+=(const char* other)
	{
		return p_AdditionAssignmentOperator_Overload_String(this, other);
	}
};

struct CAIId
{
	int m_id;
	CString m_line;
	CString m_start;

	CAIId() = delete;
};

struct CFeedbackEntry
{
	unsigned __int16 feedBackId;
	int int1;
	int int2;
	int int3;
	unsigned int ref1;
	int int4;
	CString stringIn;

	CFeedbackEntry() = delete;
};

struct CNetworkConnectionSettings
{
	unsigned int dwFlags;
	unsigned int dwMaxPlayers;
	CString sPlayerName;

	CNetworkConnectionSettings() = delete;
};

struct CSpawnVar
{
	CString mScope;
	CString mLabel;

	CSpawnVar() = delete;
};

struct CSpawnPointVar : CSpawnVar
{
	CSpawnPointVar() = delete;
};

struct CSoundMixer
{
	CSoundMixerImp* pimpl;

	CSoundMixer() = delete;

	typedef void (__thiscall *type_GetListenPosition)(CSoundMixer* pThis, CPoint* pos, int* posZ);
	static type_GetListenPosition p_GetListenPosition;

	void GetListenPosition(CPoint* pos, int* posZ)
	{
		p_GetListenPosition(this, pos, posZ);
	}
};

struct CRes
{
	struct vtbl
	{
		bool (__fastcall *Parse)(CRes*, void*);
		void (__fastcall *Dump)(CRes*);
		CResRef* (__fastcall *GetResRef)(CRes*, CResRef*);

		vtbl() = delete;
	};

	const char* resref;
	int type;
	view_t view;
	unsigned int nID;
	int zip_id;
	int override_id;
	void* pData;
	unsigned int nSize;
	unsigned int nCount;
	bool bWasMalloced;
	bool bLoaded;

	CRes() = delete;

	typedef void (__thiscall *type_Construct)(CRes* pThis);
	static type_Construct p_Construct;

	typedef void (__thiscall *type_Destruct)(CRes* pThis);
	static type_Destruct p_Destruct;

	typedef void* (__thiscall *type_Demand)(CRes* pThis);
	static type_Demand p_Demand;

	void Construct()
	{
		p_Construct(this);
	}

	void Destruct()
	{
		p_Destruct(this);
	}

	void* Demand()
	{
		return p_Demand(this);
	}

	virtual bool virtual_Parse(void*)
	{
		return *(bool*)nullptr;
	}

	virtual void virtual_Dump()
	{
	}

	virtual CResRef* virtual_GetResRef()
	{
		return *(CResRef**)nullptr;
	}
};

struct CResWorldMap : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CResWorldMap() = delete;
};

struct CResWave : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	int m_bCompressed;
	int m_bIsOgg;
	unsigned int m_nWaveNormalSize;
	unsigned int m_nWaveCompressedSize;
	unsigned __int8* m_pWaveData;
	WAV_Header* m_pWaveFormatEx;

	CResWave() = delete;
};

struct CResWED : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	WED_WedHeader_st* pWEDHeader;
	WED_LayerHeader_st* pLayers;
	WED_PolyHeader_st* pPolyHeader;
	WED_ScreenSectionList* pScreenSectionList;
	WED_PolyList_st* pPolyList;
	WED_PolyPoint_st* pPolyPoints;

	CResWED() = delete;
};

struct CResUI : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	UI_Header_st* pHeader;
	UI_PanelHeader_st* pPanels;
	UI_ControlTableEntry_st* pControlTable;

	CResUI() = delete;
};

struct CResTileSet : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	ResFixedHeader_st* h;

	CResTileSet() = delete;
};

struct CResText : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CString m_string;

	CResText() = delete;
};

struct CResStore : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CResStore() = delete;
};

struct CResSpell : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	Spell_ability_st* pAbilities;
	Item_effect_st* pEffects;
	Spell_Header_st* pHeader;

	CResSpell() = delete;
};

struct CResPng : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CSize sz;
	int texture;

	CResPng() = delete;
};

struct CResPVR : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	int texture;
	int format;
	int filtering;
	CSize size;

	CResPVR() = delete;

	typedef void* (__thiscall *type_Demand)(CResPVR* pThis);
	static type_Demand p_Demand;

	void* Demand()
	{
		return p_Demand(this);
	}
};

struct CResPLT : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8* m_pData;
	PLTHeader_st* m_pHeader;

	CResPLT() = delete;
};

struct CResMosaic : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	void* pUncompressedData;
	unsigned int nUncompressedSize;
	int texture;
	MOSAICHEADERV2* pMosaicHeaderV2;
	MOSAICQUAD* quads;
	mosHeader_st* pMosaicHeader;
	tagRGBQUAD* pPalettes;
	unsigned __int8* m_pData;
	unsigned int* pOffsets;

	CResMosaic() = delete;
};

struct CResItem : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	Item_ability_st* pAbilities;
	Item_effect_st* pEffects;
	Item_Header_st* pHeader;

	CResItem() = delete;
};

struct CResINI : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	int bLoaded;

	CResINI() = delete;
};

struct CResGame : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CResGame() = delete;
};

struct CResFont : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	void* font;

	CResFont() = delete;

	typedef font_t* (__thiscall *type_GetFont)(CResFont* pThis);
	static type_GetFont p_GetFont;

	font_t* GetFont()
	{
		return p_GetFont(this);
	}
};

struct CResEffect : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CResEffect() = delete;
};

struct CResDLG : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CResDLG() = delete;
};

struct CResCell : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	void* pUncompressedData;
	unsigned int nUncompressedSize;
	bamHeader_st* m_pBamHeader;
	BAMHEADERV2* m_pBamHeaderV2;
	MOSAICQUAD* m_pQuads;
	frameTableEntry_st* m_pFrames;
	sequenceTableEntry_st* m_pSequences;
	unsigned __int16* m_pFrameList;
	unsigned __int16 m_nFrameList;
	tagRGBQUAD* m_pPalette;
	int m_bParsing;

	CResCell() = delete;
};

struct CResCRE : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CResCRE() = delete;
};

struct CResCHR : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CResCHR() = delete;
};

struct CResBitmap : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8* m_pDataDecompressed;
	int texture;
	int nColors;
	int nXWords;
	unsigned __int8* m_pData;
	tagBITMAPFILEHEADER* pBitmapFileHeader;
	tagBITMAPINFOHEADER* pBitmapInfoHeader;
	tagRGBQUAD* pColorTable;

	CResBitmap() = delete;
};

struct CResBIO : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CResBIO() = delete;
};

struct CResArea : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	CResArea() = delete;
};

struct CRect : tagRECT
{
	CRect() = delete;

	CRect(int left, int top, int right, int bottom)
	{
		this->left = left;
		this->top = top;
		this->right = right;
		this->bottom = bottom;
	}
};

struct CRainStorm
{
	CRainDrop* m_pRainDrops;
	unsigned __int16 m_nCurrentDensity;
	CRect m_rOldWorldViewPort;
	__int16 m_nWindGustCounter;
	int m_nRainDrops;

	CRainStorm() = delete;
};

struct CSnowStorm
{
	CSnowFlake* m_pSnowFlakes;
	unsigned __int16 m_nCurrentDensity;
	CRect m_rOldWorldViewPort;

	CSnowStorm() = delete;
};

struct CResWebm : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	void* m_pCodec;
	unsigned int m_nFirstFrameTime;
	unsigned int m_nFrameWaitTime;
	bool m_bComplete;
	bool m_bLooping;
	CRect m_rRender;
	int m_texture;
	bool m_bGreyscale;
	bool m_bTiled;
	int m_nTransparent;
	bool m_bUseTone;
	float m_nDeltaX;
	float m_nDeltaY;
	float m_nOffsetX;
	float m_nOffsetY;

	CResWebm() = delete;
};

struct CPoint
{
	int x;
	int y;

	CPoint()
	{
		x = 0;
		y = 0;
	}

	CPoint(int x, int y)
	{
		this->x = x;
		this->y = y;
	}

	CPoint(CPoint* point)
	{
		x = point->x;
		y = point->y;
	}
};

struct CAOEEntry
{
	enum class AOEType : __int32
	{
		AOE_CIRCLE = 0,
		AOE_CONE = 1,
		AOE_RECTANGLE = 2,
		AOE_LINE = 3,
	};

	CAOEEntry::AOEType m_type;
	CPoint m_center;
	CPoint m_radius;
	unsigned int m_color;

	CAOEEntry() = delete;
};

struct CFog
{
	float* densityLast;
	float* densityCurrent;
	float* densityNext;
	int N;
	float dt;
	float diff;
	float visc;
	float force;
	float source;
	int dvel;
	float* u;
	float* v;
	float* u_prev;
	float* v_prev;
	float* dens;
	float* dens_prev;
	bool pointEnabled;
	int pointAmount;
	int pointDuration;
	CPoint pointPos;
	float pointUForce;
	float pointVForce;
	CPoint explosionPos;
	int updateCounter;
	bool fading;
	bool initialized;
	float alpha;
	int contrast;
	unsigned int innerColor;
	unsigned int outerColor;

	CFog() = delete;
};

struct MAP_CHAR_POSITIONS
{
	CPoint ptPos;
	int id;

	MAP_CHAR_POSITIONS() = delete;
};

struct CVIDMODE_RETICLE_DESCRIPTION
{
	CPoint ptCenter;
	__int16 xAxis;
	__int16 yAxis;
	__int16 piePiecePtXOffset;
	__int16 piePiecePtYOffset;
	__int16 piePieceXOffset;
	__int16 piePieceYOffset;
	__int16 xGap;
	__int16 yGap;
	__int16 cursor;

	CVIDMODE_RETICLE_DESCRIPTION() = delete;
};

struct CMarker
{
	unsigned __int8 m_type;
	__int16 m_nReticleCounter;
	unsigned __int8 m_nReticleForceRender;
	unsigned __int8 m_nReticleForceRenderTarget;
	unsigned int m_rgbColor;
	CVIDMODE_RETICLE_DESCRIPTION m_reticleDesc;
	unsigned __int8 m_bTalking;
	unsigned __int8 m_bDoubleSize;

	CMarker() = delete;
};

struct CSpawnPoint
{
	struct vtbl
	{
		void (__fastcall *Destruct)(CSpawnPoint*);

		vtbl() = delete;
	};

	CPoint mLocation;
	int mFacing;

	CSpawnPoint() = delete;

	virtual void virtual_Destruct()
	{
	}
};

struct CPersistantEffect
{
	struct vtbl
	{
		void (__fastcall *Destruct)(CPersistantEffect*);
		void (__fastcall *AIUpdate)(CPersistantEffect*, CGameSprite*, int);
		CPersistantEffect* (__fastcall *Copy)(CPersistantEffect*);

		vtbl() = delete;
	};

	int m_done;
	int m_deleted;
	__int16 m_numDamage;
	__int16 m_persistantType;
	int m_sourceID;
	__int16 m_period;
	__int16 m_periodCounter;
	int m_counter;

	CPersistantEffect() = delete;

	virtual void virtual_Destruct()
	{
	}

	virtual void virtual_AIUpdate(CGameSprite*, int)
	{
	}

	virtual CPersistantEffect* virtual_Copy()
	{
		return *(CPersistantEffect**)nullptr;
	}
};

struct CObject
{
	struct vtbl
	{
		void (__fastcall *Destruct)(CObject*, unsigned int );

		vtbl() = delete;
	};

	CObject() = delete;

	virtual void virtual_Destruct(unsigned int _0)
	{
	}
};

template<class TYPE, class ARG_TYPE>
struct CArray : CObject
{
	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	VariableArray<TYPE>* m_pData;
	int m_nSize;
	int m_nMaxSize;
	int m_nGrowBy;

	CArray() = delete;
};

struct CDWordArray : CObject
{
	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	VariableArray<int>* m_pData;
	int m_nSize;
	int m_nMaxSize;
	int m_nGrowBy;

	CDWordArray() = delete;
};

struct CException : CObject
{
	struct vtbl : CObject::vtbl
	{
		int (__fastcall *GetErrorMessage)(CException*, char*, unsigned int, unsigned int*);

		vtbl() = delete;
	};

	int m_bAutoDelete;
	int m_bReadyForDelete;

	CException() = delete;

	virtual int virtual_GetErrorMessage(char*, unsigned int, unsigned int*)
	{
		return *(int*)nullptr;
	}
};

struct CFileException : CException
{
	struct vtbl : CException::vtbl
	{
		vtbl() = delete;
	};

	int m_cause;
	int m_lOsError;
	CString m_strFileName;

	CFileException() = delete;
};

template<class TYPE, class ARG_TYPE>
struct CList : CObject
{
	struct CNode
	{
		CList::CNode* pNext;
		CList::CNode* pPrev;
		TYPE data;

		CNode() = delete;
	};

	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CList::CNode* m_pNodeHead;
	CList::CNode* m_pNodeTail;
	int m_nCount;
	CList::CNode* m_pNodeFree;
	CPlex* m_pBlocks;
	int m_nBlockSize;

	CList() = delete;
};

struct CMapStringToString : CObject
{
	struct CAssoc
	{
		CMapStringToString::CAssoc* pNext;
		unsigned int nHashValue;
		CString key;
		CString value;

		CAssoc() = delete;
	};

	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CMapStringToString::CAssoc** m_pHashTable;
	unsigned int m_nHashTableSize;
	int m_nCount;
	CMapStringToString::CAssoc* m_pFreeList;
	CPlex* m_pBlocks;
	int m_nBlockSize;

	CMapStringToString() = delete;
};

struct CVoice : CObject
{
	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CSound* m_pSound;
	unsigned int m_nBuffer;
	unsigned int m_nSource;
	int m_nChannel;
	int m_nPriority;
	bool m_bDuckedOthers;

	CVoice() = delete;
};

template<class BASE_CLASS, class T>
struct CTypedPtrList : CObject
{
	struct CNode
	{
		CTypedPtrList::CNode* pNext;
		CTypedPtrList::CNode* pPrev;
		T data;

		CNode() = delete;
	};

	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CTypedPtrList::CNode* m_pNodeHead;
	CTypedPtrList::CNode* m_pNodeTail;
	int m_nCount;
	CTypedPtrList::CNode* m_pNodeFree;
	CPlex* m_pBlocks;
	int m_nBlockSize;

	CTypedPtrList() = delete;

	void Construct(int size)
	{
		((typename Dependent<T, CObList>::type*)this)->Construct(size);
	}

	CTypedPtrList::CNode* AddTail(T newElement)
	{
		#pragma warning(disable:4312)
		return (CTypedPtrList::CNode*)((typename Dependent<T, CObList>::type*)this)->AddTail((void*)newElement);
		#pragma warning(default:4312)
	}

	CTypedPtrList::CNode* Find(T searchValue, CTypedPtrList::CNode* startAfter)
	{
		#pragma warning(disable:4312)
		return (CTypedPtrList::CNode*)((typename Dependent<T, CObList>::type*)this)->Find((void*)searchValue, (typename Dependent<T, CObList>::type::CNode*)startAfter);
		#pragma warning(default:4312)
	}

	T RemoveHead()
	{
		#pragma warning(disable:4302 4311)
		return (T)((typename Dependent<T, CObList>::type*)this)->RemoveHead();
		#pragma warning(default:4302 4311)
	}

	void RemoveAt(CTypedPtrList::CNode* position)
	{
		((typename Dependent<T, CObList>::type*)this)->RemoveAt((typename Dependent<T, CObList>::type::CNode*)position);
	}

	void Destruct()
	{
		((typename Dependent<T, CObList>::type*)this)->Destruct();
	}

	void RemoveAll()
	{
		((typename Dependent<T, CObList>::type*)this)->RemoveAll();
	}
};

template<class BASE_CLASS, class T>
struct CTypedPtrArray : CObject
{
	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	VariableArray<T>* m_pData;
	int m_nSize;
	int m_nMaxSize;
	int m_nGrowBy;

	CTypedPtrArray() = delete;
};

struct CTimer : CObject
{
	struct vtbl : CObject::vtbl
	{
		void (__fastcall *TimerElapsed)(CTimer*);

		vtbl() = delete;
	};

	int bEveryIteration;
	int bOnceOnly;
	int bTimerStarted;
	CWarp* pEngine;
	__POSITION* pos;
	int nTimerInterval;
	int nElaspedTime;

	CTimer() = delete;

	virtual void virtual_TimerElapsed()
	{
	}
};

struct CStringList : CObject
{
	struct CNode
	{
		CStringList::CNode* pNext;
		CStringList::CNode* pPrev;
		CString data;

		CNode() = delete;
	};

	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CStringList::CNode* m_pNodeHead;
	CStringList::CNode* m_pNodeTail;
	int m_nCount;
	CStringList::CNode* m_pNodeFree;
	CPlex* m_pBlocks;
	int m_nBlockSize;

	CStringList() = delete;
};

struct CPtrList : CObject
{
	struct CNode
	{
		CPtrList::CNode* pNext;
		CPtrList::CNode* pPrev;
		void* data;

		CNode() = delete;
	};

	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CPtrList::CNode* m_pNodeHead;
	CPtrList::CNode* m_pNodeTail;
	int m_nCount;
	CPtrList::CNode* m_pNodeFree;
	CPlex* m_pBlocks;
	int m_nBlockSize;

	CPtrList() = delete;
};

struct CMessageHandler
{
	CTypedPtrList<CPtrList,CMessage*> m_messageList;
	unsigned __int8 m_bLastArbitrationLockStatus;

	CMessageHandler() = delete;

	typedef short (__thiscall *type_AddMessage)(CMessageHandler* pThis, CMessage* message, int bForcePassThrough);
	static type_AddMessage p_AddMessage;

	short AddMessage(CMessage* message, int bForcePassThrough)
	{
		return p_AddMessage(this, message, bForcePassThrough);
	}
};

struct CImmunitiesProjectile : CTypedPtrList<CPtrList,long>
{
	struct vtbl : CTypedPtrList<CPtrList,long>::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesProjectile() = delete;
};

struct CImmunitiesSchoolAndSecondary : CTypedPtrList<CPtrList,long>
{
	struct vtbl : CTypedPtrList<CPtrList,long>::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesSchoolAndSecondary() = delete;
};

struct CAICondition
{
	CTypedPtrList<CPtrList,CAITrigger*> m_triggerList;

	CAICondition() = delete;

	typedef int (__thiscall *type_Hold)(CAICondition* pThis, CTypedPtrList<CPtrList,CAITrigger*>* triggerList, CGameAIBase* caller);
	static type_Hold p_Hold;

	typedef int (__thiscall *type_TriggerHolds)(CAICondition* pThis, CAITrigger* pTrigger, CTypedPtrList<CPtrList,CAITrigger*>* triggerList, CGameAIBase* caller);
	static type_TriggerHolds p_TriggerHolds;

	int Hold(CTypedPtrList<CPtrList,CAITrigger*>* triggerList, CGameAIBase* caller)
	{
		return p_Hold(this, triggerList, caller);
	}

	int TriggerHolds(CAITrigger* pTrigger, CTypedPtrList<CPtrList,CAITrigger*>* triggerList, CGameAIBase* caller)
	{
		return p_TriggerHolds(this, pTrigger, triggerList, caller);
	}

	int Override_Hold(CTypedPtrList<CPtrList,CAITrigger*>* triggerList, CGameAIBase* caller);
	int Override_TriggerHolds(CAITrigger* pTrigger, CTypedPtrList<CPtrList,CAITrigger*>* triggerList, CGameAIBase* caller);
};

struct CAIResponseSet
{
	CTypedPtrList<CPtrList,CAIResponse*> m_responseList;
	int m_weightTotal;

	CAIResponseSet() = delete;
};

struct CAIConditionResponse
{
	CAICondition m_condition;
	CAIResponseSet m_responseSet;

	CAIConditionResponse() = delete;
};

struct CChatBuffer
{
	CTypedPtrList<CPtrList,CString*> m_lLabels;
	CTypedPtrList<CPtrList,CString*> m_lMessages;
	int m_nMessageCount;
	int m_nDisplayCount;

	CChatBuffer() = delete;
};

struct CGameButtonList : CTypedPtrList<CPtrList,CButtonData*>
{
	struct vtbl : CTypedPtrList<CPtrList,CButtonData*>::vtbl
	{
		vtbl() = delete;
	};

	int m_nFirstMageSpellIndex;

	CGameButtonList() = delete;
};

struct CImmunitiesAIType : CTypedPtrList<CPtrList,CAIObjectType*>
{
	struct vtbl : CTypedPtrList<CPtrList,CAIObjectType*>::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesAIType() = delete;

	typedef int (__thiscall *type_OnList)(CImmunitiesAIType* pThis, const CAIObjectType* type);
	static type_OnList p_OnList;

	int OnList(const CAIObjectType* type)
	{
		return p_OnList(this, type);
	}
};

struct CImmunitiesWeapon : CTypedPtrList<CPtrList,CWeaponIdentification*>
{
	struct vtbl : CTypedPtrList<CPtrList,CWeaponIdentification*>::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesWeapon() = delete;

	typedef int (__thiscall *type_OnList)(CImmunitiesWeapon* pThis, CWeaponIdentification* type);
	static type_OnList p_OnList;

	int OnList(CWeaponIdentification* type)
	{
		return p_OnList(this, type);
	}
};

struct CPersistantEffectListRegenerated : CTypedPtrList<CPtrList,CPersistantEffect*>
{
	struct vtbl : CTypedPtrList<CPtrList,CPersistantEffect*>::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_nCounter;

	CPersistantEffectListRegenerated() = delete;
};

struct CAIResponse
{
	__int16 m_weight;
	__int16 m_responseNum;
	__int16 m_responseSetNum;
	__int16 m_scriptNum;
	CTypedPtrList<CPtrList,CAIAction*> m_actionList;

	CAIResponse() = delete;
};

struct CWarp : CObject
{
	struct vtbl : CObject::vtbl
	{
		void (__fastcall *InvalidateCursorRect)(CWarp*, const CRect*);
		void (__fastcall *NormalizePanelRect)(CWarp*, unsigned int, CRect*);
		void (__fastcall *RequestPause)(CWarp*);
		void (__fastcall *EngineActivated)(CWarp*);
		void (__fastcall *EngineDeactivated)(CWarp*);
		void (__fastcall *EngineDestroyed)(CWarp*);
		void (__fastcall *EngineInitialized)(CWarp*);
		void (__fastcall *EngineGameInit)(CWarp*);
		void (__fastcall *EngineGameUninit)(CWarp*);
		void (__fastcall *SelectEngine)(CWarp*, CWarp*);
		bool (__fastcall *OnEvent)(CWarp*, SDL_Event*);
		int (__fastcall *GetEngineState)(CWarp*);
		int (__fastcall *CheckSystemKeyCtrl)(CWarp*);
		void (__fastcall *SetSystemKeyCtrl)(CWarp*, unsigned __int8);
		int (__fastcall *GetCtrlKey)(CWarp*);
		int (__fastcall *CheckSystemKeyShift)(CWarp*);
		void (__fastcall *SetSystemKeyShift)(CWarp*, int);
		int (__fastcall *GetShiftKey)(CWarp*);
		int (__fastcall *CheckSystemKeyMenu)(CWarp*);
		void (__fastcall *SetSystemKeyMenu)(CWarp*, int);
		int (__fastcall *CheckSystemKeyCapsLock)(CWarp*);
		void (__fastcall *SetSystemKeyCapsLock)(CWarp*, int);
		int (__fastcall *GetCapsLockKey)(CWarp*);
		int (__fastcall *GetMenuKey)(CWarp*);
		int (__fastcall *CheckMouseMove)(CWarp*);
		void (__fastcall *OnMouseMove)(CWarp*, CPoint);
		int (__fastcall *CheckMouseLButton)(CWarp*);
		void (__fastcall *OnLButtonDblClk)(CWarp*, CPoint);
		void (__fastcall *OnLButtonDown)(CWarp*, CPoint);
		void (__fastcall *OnLButtonUp)(CWarp*, CPoint);
		int (__fastcall *CheckMouseMButton)(CWarp*);
		void (__fastcall *OnMButtonDblClk)(CWarp*, CPoint);
		void (__fastcall *OnMButtonDown)(CWarp*, CPoint);
		void (__fastcall *OnMButtonUp)(CWarp*, CPoint);
		int (__fastcall *CheckMouseRButton)(CWarp*);
		void (__fastcall *OnRButtonDblClk)(CWarp*, CPoint);
		void (__fastcall *OnRButtonDown)(CWarp*, CPoint);
		void (__fastcall *OnRButtonUp)(CWarp*, CPoint);
		int (__fastcall *CheckMouseWheel)(CWarp*);
		void (__fastcall *OnMouseWheel)(CWarp*, int, int, unsigned int, unsigned __int16);
		__int16 (__fastcall *GetNumVirtualKeys)(CWarp*);
		CKeyInfo* (__fastcall *GetVirtualKeys)(CWarp*);
		int* (__fastcall *GetVirtualKeysFlags)(CWarp*);
		void (__fastcall *OnKeyDown)(CWarp*, int);
		void (__fastcall *OnKeyUp)(CWarp*, int);
		void (__fastcall *OnTextInput)(CWarp*, const char*);
		void (__fastcall *WindowResized)(CWarp*, int, int);
		void (__fastcall *OnLowMemory)(CWarp*);
		void (__fastcall *EnableEditKeys)(CWarp*, __int16);
		void (__fastcall *DisableEditKeys)(CWarp*);
		void (__fastcall *ResetControls)(CWarp*);
		void (__fastcall *TimerAsynchronousUpdate)(CWarp*);
		void (__fastcall *TimerSynchronousUpdate)(CWarp*);
		void (__fastcall *TimerUpdate)(CWarp*);
		void (__fastcall *RenderUI)(CWarp*);

		vtbl() = delete;
	};

	CWarp* pLastEngine;
	CTypedPtrList<CPtrList,CTimer*> lTimers;

	CWarp() = delete;

	virtual void virtual_InvalidateCursorRect(const CRect*)
	{
	}

	virtual void virtual_NormalizePanelRect(unsigned int, CRect*)
	{
	}

	virtual void virtual_RequestPause()
	{
	}

	virtual void virtual_EngineActivated()
	{
	}

	virtual void virtual_EngineDeactivated()
	{
	}

	virtual void virtual_EngineDestroyed()
	{
	}

	virtual void virtual_EngineInitialized()
	{
	}

	virtual void virtual_EngineGameInit()
	{
	}

	virtual void virtual_EngineGameUninit()
	{
	}

	virtual void virtual_SelectEngine(CWarp*)
	{
	}

	virtual bool virtual_OnEvent(SDL_Event*)
	{
		return *(bool*)nullptr;
	}

	virtual int virtual_GetEngineState()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_CheckSystemKeyCtrl()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_SetSystemKeyCtrl(unsigned __int8)
	{
	}

	virtual int virtual_GetCtrlKey()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_CheckSystemKeyShift()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_SetSystemKeyShift(int)
	{
	}

	virtual int virtual_GetShiftKey()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_CheckSystemKeyMenu()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_SetSystemKeyMenu(int)
	{
	}

	virtual int virtual_CheckSystemKeyCapsLock()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_SetSystemKeyCapsLock(int)
	{
	}

	virtual int virtual_GetCapsLockKey()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_GetMenuKey()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_CheckMouseMove()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_OnMouseMove(CPoint)
	{
	}

	virtual int virtual_CheckMouseLButton()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_OnLButtonDblClk(CPoint)
	{
	}

	virtual void virtual_OnLButtonDown(CPoint)
	{
	}

	virtual void virtual_OnLButtonUp(CPoint)
	{
	}

	virtual int virtual_CheckMouseMButton()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_OnMButtonDblClk(CPoint)
	{
	}

	virtual void virtual_OnMButtonDown(CPoint)
	{
	}

	virtual void virtual_OnMButtonUp(CPoint)
	{
	}

	virtual int virtual_CheckMouseRButton()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_OnRButtonDblClk(CPoint)
	{
	}

	virtual void virtual_OnRButtonDown(CPoint)
	{
	}

	virtual void virtual_OnRButtonUp(CPoint)
	{
	}

	virtual int virtual_CheckMouseWheel()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_OnMouseWheel(int, int, unsigned int, unsigned __int16)
	{
	}

	virtual __int16 virtual_GetNumVirtualKeys()
	{
		return *(__int16*)nullptr;
	}

	virtual CKeyInfo* virtual_GetVirtualKeys()
	{
		return *(CKeyInfo**)nullptr;
	}

	virtual int* virtual_GetVirtualKeysFlags()
	{
		return *(int**)nullptr;
	}

	virtual void virtual_OnKeyDown(int)
	{
	}

	virtual void virtual_OnKeyUp(int)
	{
	}

	virtual void virtual_OnTextInput(const char*)
	{
	}

	virtual void virtual_WindowResized(int, int)
	{
	}

	virtual void virtual_OnLowMemory()
	{
	}

	virtual void virtual_EnableEditKeys(__int16)
	{
	}

	virtual void virtual_DisableEditKeys()
	{
	}

	virtual void virtual_ResetControls()
	{
	}

	virtual void virtual_TimerAsynchronousUpdate()
	{
	}

	virtual void virtual_TimerSynchronousUpdate()
	{
	}

	virtual void virtual_TimerUpdate()
	{
	}

	virtual void virtual_RenderUI()
	{
	}
};

struct CApplyEffectList : CTypedPtrList<CPtrList,CGameEffect*>
{
	struct vtbl : CTypedPtrList<CPtrList,CGameEffect*>::vtbl
	{
		vtbl() = delete;
	};

	CApplyEffectList() = delete;
};

struct CBounceList : CTypedPtrList<CPtrList,CBounceEntry*>
{
	struct vtbl : CTypedPtrList<CPtrList,CBounceEntry*>::vtbl
	{
		vtbl() = delete;
	};

	CBounceList() = delete;
};

struct CColorEffects : CTypedPtrList<CPtrList,CColorEffect*>
{
	struct vtbl : CTypedPtrList<CPtrList,CColorEffect*>::vtbl
	{
		vtbl() = delete;
	};

	CColorEffects() = delete;
};

struct CColorRanges : CTypedPtrList<CPtrList,CColorRange*>
{
	struct vtbl : CTypedPtrList<CPtrList,CColorRange*>::vtbl
	{
		vtbl() = delete;
	};

	CColorRanges() = delete;
};

struct CCriticalEntryList : CTypedPtrList<CPtrList,CCriticalEntry*>
{
	struct vtbl : CTypedPtrList<CPtrList,CCriticalEntry*>::vtbl
	{
		vtbl() = delete;
	};

	CCriticalEntryList() = delete;
};

struct CGameEffectUsabilityList : CTypedPtrList<CPtrList,CGameEffectUsability*>
{
	struct vtbl : CTypedPtrList<CPtrList,CGameEffectUsability*>::vtbl
	{
		vtbl() = delete;
	};

	CGameEffectUsabilityList() = delete;
};

struct CImmunitiesEffect : CTypedPtrList<CPtrList,CGameEffect*>
{
	struct vtbl : CTypedPtrList<CPtrList,CGameEffect*>::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesEffect() = delete;
};

struct CImmunitiesItemEquipList : CTypedPtrList<CPtrList,CImmunitiesItemEquip*>
{
	struct vtbl : CTypedPtrList<CPtrList,CImmunitiesItemEquip*>::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesItemEquipList() = delete;
};

struct CImmunitiesItemTypeEquipList : CTypedPtrList<CPtrList,CImmunitiesItemTypeEquip*>
{
	struct vtbl : CTypedPtrList<CPtrList,CImmunitiesItemTypeEquip*>::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesItemTypeEquipList() = delete;
};

struct CImmunitiesSchoolAndSecondaryDecrementing : CTypedPtrList<CPtrList,CSchoolAndSecondaryDecrementing*>
{
	struct vtbl : CTypedPtrList<CPtrList,CSchoolAndSecondaryDecrementing*>::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesSchoolAndSecondaryDecrementing() = delete;
};

struct CImmunitiesSpellList : CTypedPtrList<CPtrList,CImmunitySpell*>
{
	struct vtbl : CTypedPtrList<CPtrList,CImmunitySpell*>::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesSpellList() = delete;
};

struct CMemINI : CTypedPtrList<CPtrList,void*>
{
	struct vtbl : CTypedPtrList<CPtrList,void*>::vtbl
	{
		vtbl() = delete;
	};

	CString mFileName;
	CMemINISection* mpLastSection;

	CMemINI() = delete;
};

struct CMemINISection : CTypedPtrList<CPtrList,CMemINIValue*>
{
	struct vtbl : CTypedPtrList<CPtrList,CMemINIValue*>::vtbl
	{
		vtbl() = delete;
	};

	CString mSectionName;

	CMemINISection() = delete;
};

struct CMoveList : CTypedPtrList<CPtrList,CMoveListEntry*>
{
	struct vtbl : CTypedPtrList<CPtrList,CMoveListEntry*>::vtbl
	{
		vtbl() = delete;
	};

	CMoveList() = delete;
};

struct CPersistantEffectList : CTypedPtrList<CPtrList,CPersistantEffect*>
{
	struct vtbl : CTypedPtrList<CPtrList,CPersistantEffect*>::vtbl
	{
		vtbl() = delete;
	};

	CPersistantEffectList() = delete;
};

struct CSpawnList : CTypedPtrList<CPtrList,CSpawn*>
{
	struct vtbl : CTypedPtrList<CPtrList,CSpawn*>::vtbl
	{
		vtbl() = delete;
	};

	CString mSectionAlias;
	int ReceivedFirstSpawnCall;
	unsigned int LastSpawnTime;
	int CheckSpawnTimes;
	unsigned int SpawnTimeOfDay;
	unsigned int mInterval;
	CSpawnVar* pControlVar;

	CSpawnList() = delete;
};

struct CSpawnFile : CTypedPtrList<CPtrList,void*>
{
	struct vtbl : CTypedPtrList<CPtrList,void*>::vtbl
	{
		vtbl() = delete;
	};

	CSpawnList* mpExitList;
	CSpawnList* mpEnterList;
	int m_bInSpawn;

	CSpawnFile() = delete;
};

struct CSoundChannel : CObject
{
	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CTypedPtrList<CPtrList,CSound*> lQueue;
	int m_nVolumeInit;
	int nVolume;
	int nType;
	bool bDucked;
	int m_nDuckingAmount;

	CSoundChannel() = delete;
};

struct CSequenceSoundList : CTypedPtrList<CPtrList,CSequenceSound*>
{
	struct vtbl : CTypedPtrList<CPtrList,CSequenceSound*>::vtbl
	{
		vtbl() = delete;
	};

	__POSITION* m_currentSound;
	int m_soundPlaying;
	int m_channel;

	CSequenceSoundList() = delete;
};

struct CSelectiveWeaponTypeList : CTypedPtrList<CPtrList,CSelectiveWeaponType*>
{
	struct vtbl : CTypedPtrList<CPtrList,CSelectiveWeaponType*>::vtbl
	{
		vtbl() = delete;
	};

	CSelectiveWeaponTypeList() = delete;

	typedef void (__thiscall *type_OverrideWeaponType)(CSelectiveWeaponTypeList* pThis, const CAIObjectType* type, int slot, int itemType, CWeaponIdentification* weapon);
	static type_OverrideWeaponType p_OverrideWeaponType;

	void OverrideWeaponType(const CAIObjectType* type, int slot, int itemType, CWeaponIdentification* weapon)
	{
		p_OverrideWeaponType(this, type, slot, itemType, weapon);
	}
};

struct CSelectiveBonusList : CTypedPtrList<CPtrList,CSelectiveBonus*>
{
	struct vtbl : CTypedPtrList<CPtrList,CSelectiveBonus*>::vtbl
	{
		vtbl() = delete;
	};

	CSelectiveBonusList() = delete;

	typedef int (__thiscall *type_GetBonus)(CSelectiveBonusList* pThis, const CAIObjectType* type);
	static type_GetBonus p_GetBonus;

	int GetBonus(const CAIObjectType* type)
	{
		return p_GetBonus(this, type);
	}
};

struct CPtrArray : CObject
{
	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	VariableArray<void*>* m_pData;
	int m_nSize;
	int m_nMaxSize;
	int m_nGrowBy;

	CPtrArray() = delete;
};

struct CGameDialogEntry : CTypedPtrArray<CPtrArray,CGameDialogReply*>
{
	struct vtbl : CTypedPtrArray<CPtrArray,CGameDialogReply*>::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_dialogText;
	CAICondition m_startCondition;
	int m_picked;
	unsigned int m_conditionPriority;
	unsigned int m_dialogIndex;
	unsigned __int8 m_bDisplayButton;

	CGameDialogEntry() = delete;
};

struct CGameJournal
{
	int IWD_TimeCheat;
	CTypedPtrArray<CPtrArray,CTypedPtrList<CPtrList,CGameJournalEntry*>*> m_aChapters;

	CGameJournal() = delete;
};

struct CImportGame
{
	unsigned __int8 m_bDrizztDead;
	CGameFile* m_pGame;
	unsigned __int8 m_nVersion;
	CTypedPtrArray<CPtrArray,CSavedGamePartyCreature*> m_aPartyCreatures;
	CTypedPtrArray<CPtrArray,CSavedGamePartyCreature*> m_aNonPartyCreatures;
	CTypedPtrArray<CPtrArray,unsigned char*> m_aCreatureData;
	CTypedPtrArray<CPtrArray,unsigned char*> m_aNPCData;
	int m_nGlobalVariables;
	unsigned __int8* m_pGlobalVariables;
	unsigned int m_nPartyGold;
	unsigned int m_nReputation;

	CImportGame() = delete;
};

struct CGameAbilityList : CTypedPtrArray<CPtrArray,CAbilityData*>
{
	struct vtbl : CTypedPtrArray<CPtrArray,CAbilityData*>::vtbl
	{
		vtbl() = delete;
	};

	CGameAbilityList() = delete;
};

struct CSpawnPointArray : CTypedPtrArray<CPtrArray,CSpawnPoint*>
{
	struct vtbl : CTypedPtrArray<CPtrArray,CSpawnPoint*>::vtbl
	{
		vtbl() = delete;
	};

	int mDefaultFacing;

	CSpawnPointArray() = delete;
};

struct CObList : CObject
{
	struct CNode
	{
		CObList::CNode* pNext;
		CObList::CNode* pPrev;
		CObject* data;

		CNode() = delete;
	};

	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CObList::CNode* m_pNodeHead;
	CObList::CNode* m_pNodeTail;
	int m_nCount;
	CObList::CNode* m_pNodeFree;
	CPlex* m_pBlocks;
	int m_nBlockSize;

	CObList() = delete;

	typedef void (__thiscall *type_Construct)(CObList* pThis, int size);
	static type_Construct p_Construct;

	typedef CObject* (__thiscall *type_RemoveHead)(CObList* pThis);
	static type_RemoveHead p_RemoveHead;

	typedef void (__thiscall *type_RemoveAt)(CObList* pThis, CObList::CNode* position);
	static type_RemoveAt p_RemoveAt;

	typedef void (__thiscall *type_Destruct)(CObList* pThis);
	static type_Destruct p_Destruct;

	typedef CObList::CNode* (__thiscall *type_AddTail)(CObList* pThis, void* newElement);
	static type_AddTail p_AddTail;

	typedef CObList::CNode* (__thiscall *type_Find)(CObList* pThis, void* searchValue, CObList::CNode* startAfter);
	static type_Find p_Find;

	typedef void (__thiscall *type_RemoveAll)(CObList* pThis);
	static type_RemoveAll p_RemoveAll;

	void Construct(int size)
	{
		p_Construct(this, size);
	}

	CObject* RemoveHead()
	{
		return p_RemoveHead(this);
	}

	void RemoveAt(CObList::CNode* position)
	{
		p_RemoveAt(this, position);
	}

	void Destruct()
	{
		p_Destruct(this);
	}

	CObList::CNode* AddTail(void* newElement)
	{
		return p_AddTail(this, newElement);
	}

	CObList::CNode* Find(void* searchValue, CObList::CNode* startAfter)
	{
		return p_Find(this, searchValue, startAfter);
	}

	void RemoveAll()
	{
		p_RemoveAll(this);
	}
};

struct CMessage
{
	struct vtbl
	{
		void (__fastcall *Destruct)(CMessage*);
		__int16 (__fastcall *GetCommType)(CMessage*);
		unsigned __int8 (__fastcall *GetMsgType)(CMessage*);
		unsigned __int8 (__fastcall *GetMsgSubType)(CMessage*);
		void (__fastcall *MarshalMessage)(CMessage*, unsigned __int8**, unsigned int*);
		int (__fastcall *UnmarshalMessage)(CMessage*, unsigned __int8*, unsigned int);
		void (__fastcall *Run)(CMessage*);

		vtbl() = delete;
	};

	int m_targetId;
	int m_sourceId;

	CMessage() = delete;

	virtual void virtual_Destruct()
	{
	}

	virtual __int16 virtual_GetCommType()
	{
		return *(__int16*)nullptr;
	}

	virtual unsigned __int8 virtual_GetMsgType()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual unsigned __int8 virtual_GetMsgSubType()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual void virtual_MarshalMessage(unsigned __int8**, unsigned int*)
	{
	}

	virtual int virtual_UnmarshalMessage(unsigned __int8*, unsigned int)
	{
		return *(int*)nullptr;
	}

	virtual void virtual_Run()
	{
	}
};

struct CMessageWeaponImmumityUpdate : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesWeapon m_weaponImmunities;

	CMessageWeaponImmumityUpdate() = delete;
};

struct CMessageVisualEffect : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_nEffectType;
	unsigned __int8 m_nEffectProperty;

	CMessageVisualEffect() = delete;
};

struct CMessageVisibilityMapMove : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_moveOntoList;

	CMessageVisibilityMapMove() = delete;
};

struct CMessageVerbalConstant : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_verbalConstant;
	unsigned __int8 m_overHead;

	CMessageVerbalConstant() = delete;
};

struct CMessageUseItemCharges : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_slotNum;
	__int16 m_nCharges;
	__int16 m_nAbilityNum;

	CMessageUseItemCharges() = delete;
};

struct CMessageUpdateStoredPartyLocations : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bPocketPlane;
	CTypedPtrList<CPtrList,CSavedGameStoredLocation*> m_storedLocations;

	CMessageUpdateStoredPartyLocations() = delete;
};

struct CMessageUpdateReaction : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	static void* VFTable;
	int m_nReaction;

	CMessageUpdateReaction() = delete;

	void Construct(long nReaction, int caller, int target)
	{
		*reinterpret_cast<void**>(this) = VFTable;
		m_sourceId = caller;
		m_targetId = target;
		m_nReaction = nReaction;
	}
};

struct CMessageUpdateMachineState : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	static void* VFTable;
	unsigned int m_dwFlags;

	CMessageUpdateMachineState() = delete;

	void Construct(uint dwFlags, int caller, int target)
	{
		*reinterpret_cast<void**>(this) = VFTable;
		m_sourceId = caller;
		m_targetId = target;
		m_dwFlags = dwFlags;
	}
};

struct CMessageUpdateImmunities : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CImmunitiesAIType m_cImmunitiesAIType;

	CMessageUpdateImmunities() = delete;
};

struct CMessageUnlock : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_dwFlags;

	CMessageUnlock() = delete;
};

struct CMessageTriggerStatus : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_dwFlags;
	unsigned __int16 m_trapDetected;
	unsigned __int16 m_trapActivated;

	CMessageTriggerStatus() = delete;
};

struct CMessageTakeCreatureItems : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_itemType;

	CMessageTakeCreatureItems() = delete;
};

struct CMessageStopFollow : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageStopFollow() = delete;
};

struct CMessageStopEscapeArea : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageStopEscapeArea() = delete;
};

struct CMessageStopActions : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageStopActions() = delete;
};

struct CMessageStaticStart : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bStart;

	CMessageStaticStart() = delete;
};

struct CMessageStaticSequence : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int16 m_bSequence;

	CMessageStaticSequence() = delete;
};

struct CMessageStartSong : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_music;
	unsigned __int8 m_slot;

	CMessageStartSong() = delete;
};

struct CMessageStartScroll : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CString m_sAreaString;
	CPoint m_src;
	CPoint m_dest;
	unsigned __int8 m_speed;

	CMessageStartScroll() = delete;
};

struct CMessageStartFollow : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageStartFollow() = delete;
};

struct CMessageStartCombatMusic : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageStartCombatMusic() = delete;
};

struct CMessageSpritePetrify : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bPetrify;

	CMessageSpritePetrify() = delete;
};

struct CMessageSpriteDeath : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_nDeathType;

	CMessageSpriteDeath() = delete;
};

struct CMessageSpawnPtSpawn : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CPoint m_ptFacingTowards;

	CMessageSpawnPtSpawn() = delete;
};

struct CMessageSpawnPtActivate : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bActivate;

	CMessageSpawnPtActivate() = delete;
};

struct CMessageSetVariable : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CString m_sAreaName;
	CString m_sGlobalName;
	int m_nValue;
	unsigned __int8 m_bIncrement;

	CMessageSetVariable() = delete;
};

struct CMessageSetTimeStop : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_time;

	CMessageSetTimeStop() = delete;
};

struct CMessageSetTarget : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CPoint m_dest;
	CSearchRequest* m_request;
	unsigned __int8 m_frontList;

	CMessageSetTarget() = delete;
};

struct CMessageSetStateOverrideTime : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_time;

	CMessageSetStateOverrideTime() = delete;
};

struct CMessageSetStateOverrideFlag : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_cutSceneMode;

	CMessageSetStateOverrideFlag() = delete;
};

struct CMessageSetSound : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_strref;
	unsigned __int8 m_soundId;

	CMessageSetSound() = delete;
};

struct CMessageSetSequence : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_sequence;

	CMessageSetSequence() = delete;
};

struct CMessageSetPath : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_nPath;
	int* m_pPath;
	__int16 m_currPath;
	CPoint m_currDest;
	int m_position;
	CString m_sAreaString;

	CMessageSetPath() = delete;
};

struct CMessageSetNumTimesTalkedTo : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_nNumTimesTalkedTo;

	CMessageSetNumTimesTalkedTo() = delete;
};

struct CMessageSetInStore : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bState;

	CMessageSetInStore() = delete;
};

struct CMessageSetInDialog : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bState;
	__int16 m_nType;

	CMessageSetInDialog() = delete;
};

struct CMessageSetInCutScene : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_status;

	CMessageSetInCutScene() = delete;
};

struct CMessageSetHappiness : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_happiness;

	CMessageSetHappiness() = delete;
};

struct CMessageSetForceActionPick : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bOpenDoor;

	CMessageSetForceActionPick() = delete;
};

struct CMessageSetFamiliarSummoner : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_bDone;
	int m_nSummoner;

	CMessageSetFamiliarSummoner() = delete;
};

struct CMessageSetDrawPoly : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_time;

	CMessageSetDrawPoly() = delete;
};

struct CMessageSetDirection : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	static void* VFTable;
	CPoint m_face;

	CMessageSetDirection() = delete;

	void Construct(CPoint face, int caller, int target)
	{
		*reinterpret_cast<void**>(this) = VFTable;
		m_sourceId = caller;
		m_targetId = target;
		m_face = face;
	}
};

struct CMessageSetDialogWait : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_wait;
	int m_waitTarget;

	CMessageSetDialogWait() = delete;
};

struct CMessageSetDialogPausing : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bOpenDoor;

	CMessageSetDialogPausing() = delete;
};

struct CMessageSetCurrentActionId : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_face;

	CMessageSetCurrentActionId() = delete;
};

struct CMessageSetCommandPause : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_commandPause;

	CMessageSetCommandPause() = delete;
};

struct CMessageSetBanterBlockTime : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_time;

	CMessageSetBanterBlockTime() = delete;
};

struct CMessageSetBanterBlockFlag : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_cutSceneMode;

	CMessageSetBanterBlockFlag() = delete;
};

struct CMessageSetAreaFlag : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_dFlag;
	int m_bSet;

	CMessageSetAreaFlag() = delete;
};

struct CMessageSetActiveImprisonment : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_active;

	CMessageSetActiveImprisonment() = delete;
};

struct CMessageSetActive : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_active;

	CMessageSetActive() = delete;
};

struct CMessageSetAISpeed : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_nAISpeed;

	CMessageSetAISpeed() = delete;
};

struct CMessageScreenShake : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int16 m_duration;
	char m_magnitudeX;
	char m_magnitudeY;
	unsigned __int8 m_bOverride;

	CMessageScreenShake() = delete;
};

struct CMessageSaveGame : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_nSlot;

	CMessageSaveGame() = delete;
};

struct CMessageResetMorale : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_bMoraleFailure;
	int m_iMoraleLevel;

	CMessageResetMorale() = delete;
};

struct CMessageReputationChange : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_deltaRep;

	CMessageReputationChange() = delete;
};

struct CMessageRemoveReplies : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CString m_name;
	int m_entryIndex;
	int m_marker;
	unsigned int m_nameColor;

	CMessageRemoveReplies() = delete;
};

struct CMessageRemoveItem : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_slotNum;

	CMessageRemoveItem() = delete;
};

struct CMessagePlaySound : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_showText;
	int m_showCircle;
	unsigned __int8 m_soundId;

	CMessagePlaySound() = delete;
};

struct CMessagePartyGold : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_gold;
	unsigned __int8 m_bAdjustment;
	unsigned __int8 m_bFeedback;

	CMessagePartyGold() = delete;
};

struct CMessageNonControlledDialogStart : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CString m_dialogRes;
	int m_NPCId;

	CMessageNonControlledDialogStart() = delete;
};

struct CMessageNonControlledDialogReturn : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_return;

	CMessageNonControlledDialogReturn() = delete;
};

struct CMessageMoveGlobal : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CString m_sArea;
	CPoint m_ptStart;

	CMessageMoveGlobal() = delete;
};

struct CMessageMakeGlobal : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageMakeGlobal() = delete;
};

struct CMessageLoadDialog : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CString m_dialogRes;
	int m_NPCId;
	int m_bItemDialog;

	CMessageLoadDialog() = delete;
};

struct CMessageLeaveParty : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageLeaveParty() = delete;
};

struct CMessageInsertResponse : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CAIResponse m_response;
	int m_checkCurrentResponse;
	int m_clearActions;

	CMessageInsertResponse() = delete;
};

struct CMessageHeartbeat : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageHeartbeat() = delete;
};

struct CMessageForcePosition : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CPoint m_face;

	CMessageForcePosition() = delete;
};

struct CMessageFireSpell : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CString m_dialogRes;
	int m_NPCId;

	CMessageFireSpell() = delete;
};

struct CMessageFireProjectile : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int16 m_projectileType;
	int m_projectileTargetId;
	CPoint m_projectileTarget;
	int m_height;

	CMessageFireProjectile() = delete;
};

struct CMessageFamiliarAdd : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bFamiliarAdd;

	CMessageFamiliarAdd() = delete;
};

struct CMessageFakeExpireCheck : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_nTime;

	CMessageFakeExpireCheck() = delete;
};

struct CMessageFadeColor : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bFadeTo;
	unsigned __int8 m_redFade;
	unsigned __int8 m_greenFade;
	unsigned __int8 m_blueFade;

	CMessageFadeColor() = delete;
};

struct CMessageExploreArea : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CString m_sAreaString;

	CMessageExploreArea() = delete;
};

struct CMessageExitStoreMode : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageExitStoreMode() = delete;
};

struct CMessageExitDialogMode : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	static void* VFTable;
	unsigned __int8 m_bButtonPushed;

	CMessageExitDialogMode() = delete;

	void Construct(byte bButtonPushed, int caller, int target)
	{
		*reinterpret_cast<void**>(this) = VFTable;
		m_sourceId = caller;
		m_targetId = target;
		m_bButtonPushed = bButtonPushed;
	}
};

struct CMessageEscapeArea : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageEscapeArea() = delete;
};

struct CMessageEnterDialogMode : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageEnterDialogMode() = delete;
};

struct CMessageEnterDialog : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_entryNum;
	unsigned __int8 m_newDialog;
	int m_bItemDialog;
	int m_bSuppressName;

	CMessageEnterDialog() = delete;
};

struct CMessageDropPath : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageDropPath() = delete;
};

struct CMessageDoorStatus : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_dwFlags;
	unsigned __int16 m_trapDetected;
	unsigned __int16 m_trapActivated;
	unsigned __int8 m_bOpen;

	CMessageDoorStatus() = delete;
};

struct CMessageDoorOpen : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bOpenDoor;

	CMessageDoorOpen() = delete;
};

struct CMessageDisplayTextRefSend : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_name;
	unsigned int m_text;
	unsigned int m_nameColor;
	unsigned int m_textColor;
	int m_marker;
	unsigned __int8 m_moveToTop;
	unsigned __int8 m_overHead;

	CMessageDisplayTextRefSend() = delete;
};

struct CMessageDisplayTextRefPoint : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_text;
	unsigned int m_textColor;
	CPoint m_point;

	CMessageDisplayTextRefPoint() = delete;
};

struct CMessageDisplayTextRef : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	static void* VFTable;
	unsigned int m_name;
	unsigned int m_text;
	unsigned int m_nameColor;
	unsigned int m_textColor;
	int m_marker;
	unsigned __int8 m_moveToTop;
	unsigned int m_overHead;
	unsigned __int8 m_overrideDialogMode;
	unsigned __int8 m_bPlaySound;

	CMessageDisplayTextRef() = delete;

	void Construct()
	{
		*reinterpret_cast<void**>(this) = VFTable;
	}

	void Construct(uint name, uint text, uint nameColor, uint textColor, int marker, int caller, int target)
	{
		*reinterpret_cast<void**>(this) = VFTable;
		m_targetId = target;
		m_sourceId = caller;
		m_name = name;
		m_text = text;
		m_nameColor = nameColor;
		m_textColor = textColor;
		m_marker = marker;
		m_moveToTop = 0;
		m_overHead = 0;
		m_overrideDialogMode = 0;
		m_bPlaySound = 1;
	}
};

struct CMessageDisplayText : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	static void* VFTable;
	CString m_name;
	CString m_text;
	unsigned int m_nameColor;
	unsigned int m_textColor;
	int m_marker;
	unsigned __int8 m_moveToTop;
	unsigned __int8 m_overHead;
	unsigned __int8 m_overrideDialogMode;

	CMessageDisplayText() = delete;

	void Construct(CString* name, CString* text, uint nameColor, uint textColor, int marker, int caller, int target)
	{
		*reinterpret_cast<void**>(this) = VFTable;
		m_targetId = target;
		m_sourceId = caller;
		m_name.Construct(name);
		m_text.Construct(text);
		m_nameColor = nameColor;
		m_textColor = textColor;
		m_marker = marker;
		m_moveToTop = 0;
		m_overHead = 0;
		m_overrideDialogMode = 0;
	}
};

struct CMessageDisableAI : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int m_bDisable;

	CMessageDisableAI() = delete;
};

struct CMessageCutSceneModeStatus : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_cutSceneMode;

	CMessageCutSceneModeStatus() = delete;
};

struct CMessageCutSceneLite : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_cutSceneMode;

	CMessageCutSceneLite() = delete;
};

struct CMessageContainerStatus : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned int m_dwFlags;
	unsigned __int16 m_trapDetected;
	unsigned __int16 m_trapActivated;

	CMessageContainerStatus() = delete;
};

struct CMessageContainerItems : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int16 m_nItems;
	CItem** m_pItems;

	CMessageContainerItems() = delete;
};

struct CMessageColorUpdate : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CColorRanges m_appliedColorRanges;
	CColorEffects m_appliedColorEffects;

	CMessageColorUpdate() = delete;
};

struct CMessageColorReset : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageColorReset() = delete;
};

struct CMessageClearTriggers : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageClearTriggers() = delete;
};

struct CMessageClearGroupSlot : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_slotNum;

	CMessageClearGroupSlot() = delete;
};

struct CMessageClearDialogOnMachine : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageClearDialogOnMachine() = delete;
};

struct CMessageClearDialogActions : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageClearDialogActions() = delete;
};

struct CMessageClearActions : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CMessageClearActions() = delete;
};

struct CMessageCheckForForcedDialogEnd : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_bOverrideAction;

	CMessageCheckForForcedDialogEnd() = delete;
};

struct CMessageChangeDirection : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_face;

	CMessageChangeDirection() = delete;
};

struct CMessageAnimationChange : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int16 m_animationId;

	CMessageAnimationChange() = delete;
};

struct CMessageAllowDialogInterrupt : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_cutSceneMode;

	CMessageAllowDialogInterrupt() = delete;
};

struct CMessageAddEffect : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	static void* VFTable;
	CGameEffect* m_effect;
	__int16 m_CommType;
	unsigned __int8 m_noSave;

	CMessageAddEffect() = delete;

	void Construct(CGameEffect* effect, bool noSave, short commType, int caller, int target)
	{
		*reinterpret_cast<void**>(this) = VFTable;
		m_sourceId = caller;
		m_targetId = target;
		m_effect = effect;
		m_noSave = noSave;
		m_CommType = commType;
	}
};

struct CMessageAddClairvoyance : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	static void* VFTable;
	CPoint m_ptPosition;
	int m_nDuration;

	CMessageAddClairvoyance() = delete;

	void Construct(int posX, int posY, int duration, int caller, int target)
	{
		*reinterpret_cast<void**>(this) = VFTable;
		m_targetId = target;
		m_sourceId = caller;
		m_ptPosition.x = posX;
		m_ptPosition.y = posY;
		m_nDuration = duration;
	}
};

struct CMemINIValue
{
	struct vtbl
	{
		void (__fastcall *Destruct)(CMemINIValue*);

		vtbl() = delete;
	};

	CString mName;
	CString mValue;

	CMemINIValue() = delete;

	virtual void virtual_Destruct()
	{
	}
};

struct CGameEffectList : CTypedPtrList<CPtrList,CGameEffect*>
{
	struct vtbl : CTypedPtrList<CPtrList,CGameEffect*>::vtbl
	{
		vtbl() = delete;
	};

	__POSITION* m_posNext;
	__POSITION* m_posCurrent;
	int m_newEffect;
	int m_retry;

	CGameEffectList() = delete;

	void Override_Unmarshal(byte* pData, uint nSize, CGameSprite* pSprite, byte version);
};

struct CGameAreaClairvoyanceEntry
{
	CPoint m_position;
	int m_id;
	int m_timeKill;
	unsigned __int8* m_pVisibleTerrainTable;
	int m_charId;
	__int16 m_visRange;
	int* m_pVisMapExploredArea;

	CGameAreaClairvoyanceEntry() = delete;

	void Construct(int posX, int posY, int id, int timeKill, byte* visibleTerrainTable, int charId, short visRange)
	{
		m_position.x = posX;
		m_position.y = posY;
		m_id = id;
		m_timeKill = timeKill;
		m_pVisibleTerrainTable = visibleTerrainTable;
		m_charId = charId;
		m_visRange = visRange;
	}
};

struct CFile : CObject
{
	struct vtbl : CObject::vtbl
	{
		unsigned int (__fastcall *GetPosition)(CFile*);
		CString* (__fastcall *GetFileName)(CFile*, CString*);
		CString* (__fastcall *GetFileTitle)(CFile*, CString*);
		CString* (__fastcall *GetFilePath)(CFile*, CString*);
		void (__fastcall *SetFilePath)(CFile*, const char*);
		int (__fastcall *Open)(CFile*, const char*, unsigned int, CFileException*);
		int (__fastcall *Seek)(CFile*, int, unsigned int);
		void (__fastcall *SetLength)(CFile*, unsigned int);
		unsigned int (__fastcall *GetLength)(CFile*);
		unsigned int (__fastcall *Read)(CFile*, void*, unsigned int);
		unsigned int (__fastcall *Write)(CFile*, const void*, unsigned int);
		void (__fastcall *Abort)(CFile*);
		void (__fastcall *Flush)(CFile*);
		void (__fastcall *Close)(CFile*);
		unsigned int (__fastcall *GetBufferPtr)(CFile*, unsigned int, unsigned int, void**, void**);

		vtbl() = delete;
	};

	unsigned int m_hFile;
	int m_bCloseOnDelete;
	CString m_strFileName;

	CFile() = delete;

	virtual unsigned int virtual_GetPosition()
	{
		return *(unsigned int*)nullptr;
	}

	virtual CString* virtual_GetFileName()
	{
		return *(CString**)nullptr;
	}

	virtual CString* virtual_GetFileTitle()
	{
		return *(CString**)nullptr;
	}

	virtual CString* virtual_GetFilePath()
	{
		return *(CString**)nullptr;
	}

	virtual void virtual_SetFilePath(const char*)
	{
	}

	virtual int virtual_Open(const char*, unsigned int, CFileException*)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_Seek(int, unsigned int)
	{
		return *(int*)nullptr;
	}

	virtual void virtual_SetLength(unsigned int)
	{
	}

	virtual unsigned int virtual_GetLength()
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_Read(void*, unsigned int)
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_Write(const void*, unsigned int)
	{
		return *(unsigned int*)nullptr;
	}

	virtual void virtual_Abort()
	{
	}

	virtual void virtual_Flush()
	{
	}

	virtual void virtual_Close()
	{
	}

	virtual unsigned int virtual_GetBufferPtr(unsigned int, unsigned int, void**, void**)
	{
		return *(unsigned int*)nullptr;
	}
};

struct CContingencyList : CTypedPtrList<CPtrList,CContingency*>
{
	struct vtbl : CTypedPtrList<CPtrList,CContingency*>::vtbl
	{
		vtbl() = delete;
	};

	CContingencyList() = delete;

	typedef void (__thiscall *type_ProcessTrigger)(CContingencyList* pThis, CGameSprite* pSprite, CAITrigger* trigger);
	static type_ProcessTrigger p_ProcessTrigger;

	typedef void (__thiscall *type_Process)(CContingencyList* pThis, CGameSprite* pSprite);
	static type_Process p_Process;

	void ProcessTrigger(CGameSprite* pSprite, CAITrigger* trigger)
	{
		p_ProcessTrigger(this, pSprite, trigger);
	}

	void Process(CGameSprite* pSprite)
	{
		p_Process(this, pSprite);
	}
};

struct CCallbackBase
{
	struct vtbl
	{
		void (__fastcall *Run)(CCallbackBase*, void*, bool, unsigned __int64);
		void (__fastcall *Run_2)(CCallbackBase*, void*);
		int (__fastcall *GetCallbackSizeBytes)(CCallbackBase*);

		vtbl() = delete;
	};

	unsigned __int8 m_nCallbackFlags;
	int m_iCallback;

	CCallbackBase() = delete;

	virtual void virtual_Run(void*, bool, unsigned __int64)
	{
	}

	virtual void virtual_Run_2(void*)
	{
	}

	virtual int virtual_GetCallbackSizeBytes()
	{
		return *(int*)nullptr;
	}
};

template<class BASE_CLASS, class RESULT_CLASS>
struct CCallResult : CCallbackBase
{
	struct vtbl : CCallbackBase::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int64 m_hAPICall;
	BASE_CLASS* m_pObj;
	void (__thiscall *m_Func)(BASE_CLASS*, RESULT_CLASS*, bool);

	CCallResult() = delete;
};

struct CBaldurEngine : CWarp
{
	struct vtbl : CWarp::vtbl
	{
		int (__fastcall *GetSelectedCharacter)(CBaldurEngine*, int);
		int (__fastcall *GetPickedCharacter)(CBaldurEngine*);
		void (__fastcall *SetSelectedCharacter)(CBaldurEngine*, int);
		void (__fastcall *SetPickedCharacter)(CBaldurEngine*, int);
		void (__fastcall *OnPortraitLClick)(CBaldurEngine*, unsigned int);
		void (__fastcall *OnPortraitLDblClick)(CBaldurEngine*, unsigned int);
		void (__fastcall *UpdateContainerStatus)(CBaldurEngine*, int, __int16);
		void (__fastcall *UpdatePersonalItemStatus)(CBaldurEngine*, int);
		void (__fastcall *OnRestButtonClick)(CBaldurEngine*);
		void (__fastcall *UpdateGroundItems)(CBaldurEngine*);
		void (__fastcall *UpdateCursorShape)(CBaldurEngine*, unsigned __int8);
		void (__fastcall *CheckEnablePortraits)(CBaldurEngine*, unsigned int);
		void (__fastcall *CheckEnableLeftPanel)(CBaldurEngine*);
		void (__fastcall *EnablePortrait)(CBaldurEngine*, unsigned int, unsigned int, int);
		void (__fastcall *CancelEngine)(CBaldurEngine*);
		void (__fastcall *UpdateCharacterStatus)(CBaldurEngine*, int);
		void (__fastcall *UpdatePartyGoldStatus)(CBaldurEngine*);
		void (__fastcall *GetChatEditBoxStatus)(CBaldurEngine*, CString*, int*);
		void (__fastcall *SetChatEditBoxStatus)(CBaldurEngine*, const CString*, int);
		int (__fastcall *StopMusic)(CBaldurEngine*);

		vtbl() = delete;
	};

	int m_nSelectedCharacter;
	int m_nPickedCharacter;

	CBaldurEngine() = delete;

	typedef void (__thiscall *type_OnLeftPanelButtonClick)(CBaldurEngine* pThis, uint dwButtonId);
	static type_OnLeftPanelButtonClick p_OnLeftPanelButtonClick;

	void OnLeftPanelButtonClick(uint dwButtonId)
	{
		p_OnLeftPanelButtonClick(this, dwButtonId);
	}

	virtual int virtual_GetSelectedCharacter(int)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_GetPickedCharacter()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_SetSelectedCharacter(int)
	{
	}

	virtual void virtual_SetPickedCharacter(int)
	{
	}

	virtual void virtual_OnPortraitLClick(unsigned int)
	{
	}

	virtual void virtual_OnPortraitLDblClick(unsigned int)
	{
	}

	virtual void virtual_UpdateContainerStatus(int, __int16)
	{
	}

	virtual void virtual_UpdatePersonalItemStatus(int)
	{
	}

	virtual void virtual_OnRestButtonClick()
	{
	}

	virtual void virtual_UpdateGroundItems()
	{
	}

	virtual void virtual_UpdateCursorShape(unsigned __int8)
	{
	}

	virtual void virtual_CheckEnablePortraits(unsigned int)
	{
	}

	virtual void virtual_CheckEnableLeftPanel()
	{
	}

	virtual void virtual_EnablePortrait(unsigned int, unsigned int, int)
	{
	}

	virtual void virtual_CancelEngine()
	{
	}

	virtual void virtual_UpdateCharacterStatus(int)
	{
	}

	virtual void virtual_UpdatePartyGoldStatus()
	{
	}

	virtual void virtual_GetChatEditBoxStatus(CString*, int*)
	{
	}

	virtual void virtual_SetChatEditBoxStatus(const CString*, int)
	{
	}

	virtual int virtual_StopMusic()
	{
		return *(int*)nullptr;
	}
};

struct CDungeonMaster : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	CDungeonMaster() = delete;
};

struct CAIGroup
{
	__int16 m_groupId;
	int m_groupChanged;
	CTypedPtrList<CPtrList,long> m_memberList;

	CAIGroup() = delete;

	typedef void (__thiscall *type_FollowLeader)(CAIGroup* pThis, CPoint target, int additive);
	static type_FollowLeader p_FollowLeader;

	typedef void (__thiscall *type_RemoveFromSearch)(CAIGroup* pThis, CSearchBitmap* search);
	static type_RemoveFromSearch p_RemoveFromSearch;

	typedef void (__thiscall *type_AddToSearch)(CAIGroup* pThis, CSearchBitmap* search);
	static type_AddToSearch p_AddToSearch;

	typedef short* (__thiscall *type_GetFacings)(CAIGroup* pThis, short formationType, short direction);
	static type_GetFacings p_GetFacings;

	typedef CPoint* (__thiscall *type_GetOffsets)(CAIGroup* pThis, short formationType, short direction, byte bFullParty);
	static type_GetOffsets p_GetOffsets;

	void Override_GroupSetTarget(CPoint target, int additive, ushort formationType, CPoint cursor);

	void FollowLeader(CPoint target, int additive)
	{
		p_FollowLeader(this, target, additive);
	}

	void RemoveFromSearch(CSearchBitmap* search)
	{
		p_RemoveFromSearch(this, search);
	}

	void AddToSearch(CSearchBitmap* search)
	{
		p_AddToSearch(this, search);
	}

	short* GetFacings(short formationType, short direction)
	{
		return p_GetFacings(this, formationType, direction);
	}

	CPoint* GetOffsets(short formationType, short direction, byte bFullParty)
	{
		return p_GetOffsets(this, formationType, direction, bFullParty);
	}
};

template<class T, size_t size>
struct Array
{
	T data[size];

	T get(size_t index)
	{
		if (index >= size) {
			return (T)NULL;
		}
		return data[index];
	}

	T* getReference(size_t index)
	{
		if (index >= size) {
			return NULL;
		}
		return &data[index];
	}

	void set(size_t index, T value)
	{
		if (index >= size) {
			return;
		}
		data[index] = value;
	}

	operator T*()
	{
		return &data[0];
	}
};

struct uiItem
{
	struct _0A5EADEB267267A94C63017B515625F5
	{
		int number;
		uiVariant* opacity;

		_0A5EADEB267267A94C63017B515625F5() = delete;
	};

	struct _13E96802200DAB756100C5AB368DB92B
	{
		void* res;
		SDL_Rect subtitle;
		int transparent;
		unsigned int background;
		int loop;
		uiVariant* queuedMovie;

		_13E96802200DAB756100C5AB368DB92B() = delete;
	};

	struct _45FC254E826E1E5956A8D2788726F65F
	{
		uiVariant* icon;
		uiVariant* count;
		uiVariant* usages;
		uiVariant* highlight;
		uiVariant* tint;

		_45FC254E826E1E5956A8D2788726F65F() = delete;
	};

	struct _4946BC3D17F012FD9CC3C9FDD82441E0
	{
		const char* bam;
		const char* function;
		uiVariant* hide;
		int top;
		int held;
		int dragging;
		int contentHeight;
		int respectConstraints;
		int clunkyScroll;
		int skipReset;

		_4946BC3D17F012FD9CC3C9FDD82441E0() = delete;
	};

	struct _4959571BDA7D489FCFEDF69329F8266E
	{
		const char* originalText;
		uiVariant* text;
		const char* font;
		int point;
		int useFontZoom;
		uiVariant* color;
		int upper;
		int lower;
		uiVariant* shadow;
		uiVariant* showhighlight;

		_4959571BDA7D489FCFEDF69329F8266E() = delete;
	};

	struct _4C203C387716D01082498DACB41399B7
	{
		int type;

		_4C203C387716D01082498DACB41399B7() = delete;
	};

	struct _8A51C7FF018A4306C85DE9340521FB39
	{
		uiVariant* resref;
		uiVariant* sequence;
		uiVariant* sequenceonce;
		uiVariant* frame;
		uiVariant* greyscale;
		uiVariant* usealpha;
		int scaletoclip;

		_8A51C7FF018A4306C85DE9340521FB39() = delete;
	};

	struct _905E477E9435B578709F2EDD4AB7B899
	{
		int resname;
		uiVariant* resref;
		SDL_Rect area;

		_905E477E9435B578709F2EDD4AB7B899() = delete;
	};

	struct _963B439F020813D7ED3A81429D8078FE
	{
		const char* var;
		int maxlines;
		int maxchars;
		uiVariant* placeholder;
		int cursor;
		int selectStart;
		int selectEnd;

		_963B439F020813D7ED3A81429D8078FE() = delete;
	};

	struct _96B95F28ABCE29D7D738BA1CD69F57FB
	{
		const char* originalText;
		uiVariant* text;
		uiVariant* force;
		int position;
		int forceTop;

		_96B95F28ABCE29D7D738BA1CD69F57FB() = delete;
	};

	struct _A19BF0B6DAB4A2FF8E62B36D75AA2152
	{
		uiItem* item;

		_A19BF0B6DAB4A2FF8E62B36D75AA2152() = delete;
	};

	struct _C1BA66ABC8CCF52AAD2E3448FA680077
	{
		uiVariant* resref;
		int respectClipping;

		_C1BA66ABC8CCF52AAD2E3448FA680077() = delete;
	};

	struct _C8A93AF0AF7C7AF6124E2393E434D1C5
	{
		uiVariant* portrait;
		uiVariant* paperdoll;
		int encumbrance;
		int colorDisplay;
		int frameTimes;
		const char* toggle;
		const char* on;
		const char* highlightGroup;
		uiVariant* clickable;
		uiVariant* actionBar;
		const char* sound;

		_C8A93AF0AF7C7AF6124E2393E434D1C5() = delete;
	};

	struct _CE8FEC2A11F811612C7C6BC48695A123
	{
		uiVariant* percent;
		uiVariant* color;
		uiVariant* fullColor;

		_CE8FEC2A11F811612C7C6BC48695A123() = delete;
	};

	struct _FAE0BB34C53242E6C8AEC0DB137B25DC
	{
		const char* position;
		uiVariant* settings;
		int palette;
		const char* background;
		int right;

		_FAE0BB34C53242E6C8AEC0DB137B25DC() = delete;
	};

	struct _FD255DD00B1EE4F266BE3111F1762698
	{
		int table;
		int printrow;
		int rowheight;
		int rowwidth;
		uiVariant* rowbackground;
		int dynamicHeight;
		uiColumn* columns;
		int category;
		int showHighlight;
		int seperator;
		int selected;
		int height;
		uiVariant* color;
		int currentRow;

		_FD255DD00B1EE4F266BE3111F1762698() = delete;
	};

	uiItemType type;
	uiMenu* menu;
	const char* name;
	int instanceId;
	const char* templateName;
	Marker areaSrc;
	SDL_Rect area;
	SDL_Rect pad;
	int enabled;
	int ignoreEvents;
	int ha;
	int va;
	uiVariant* alpha;
	uiVariant* fill;
	int useOverlayTint;
	Array<int,3> overlayTint;
	uiItem::_4959571BDA7D489FCFEDF69329F8266E text;
	uiItem::_A19BF0B6DAB4A2FF8E62B36D75AA2152 uiTemplate;
	uiItem::_8A51C7FF018A4306C85DE9340521FB39 bam;
	uiItem::_905E477E9435B578709F2EDD4AB7B899 bmp;
	uiItem::_FD255DD00B1EE4F266BE3111F1762698 list;
	uiItem::_4946BC3D17F012FD9CC3C9FDD82441E0 scrollbar;
	uiItem::_FAE0BB34C53242E6C8AEC0DB137B25DC slider;
	uiItem::_963B439F020813D7ED3A81429D8078FE edit;
	uiItem::_C1BA66ABC8CCF52AAD2E3448FA680077 mosaic;
	uiItem::_13E96802200DAB756100C5AB368DB92B movie;
	uiItem::_C8A93AF0AF7C7AF6124E2393E434D1C5 button;
	uiItem::_4C203C387716D01082498DACB41399B7 map;
	uiItem::_CE8FEC2A11F811612C7C6BC48695A123 progressBar;
	uiItem::_45FC254E826E1E5956A8D2788726F65F slot;
	uiItem::_0A5EADEB267267A94C63017B515625F5 rectangle;
	int action;
	int actionDbl;
	int actionAlt;
	int actionDrag;
	int actionEnter;
	int actionExit;
	int actionUpdate;
	int actionSimpleDrag;
	int actionSimpleDrop;
	int actionHold;
	int actionScroll;
	int framesHeld;
	uiItem::_96B95F28ABCE29D7D738BA1CD69F57FB tooltip;
	uiVariant* glow;
	uiVariant* pulse;
	uiItem* next;

	uiItem() = delete;
};

struct stbrp_context
{
	int width;
	int height;
	int align;
	int init_mode;
	int heuristic;
	int num_nodes;
	stbrp_node* active_head;
	stbrp_node* free_head;
	Array<stbrp_node,2> extra;

	stbrp_context() = delete;
};

struct _BB972E60500CC126FD974613927DE0B4
{
	bool enabled;
	int t;
	unsigned int fb;
	Array<int,4> zoomSrc;
	Array<int,4> zoomDst;
	int defaultFbo;

	_BB972E60500CC126FD974613927DE0B4() = delete;
};

struct _2E5EFE1E426AFE93300464D67A75FAD3
{
	Array<texture_t,512> textures;
	Array<program_t,9> programs;
	Array<vertex_t,2097120> verts;
	Array<drawCmd_t,8192> cmds;
	Array<vec4_t,4> projections;
	bool useShaders;
	bool has_pvrtc;
	bool has_s3tc;
	bool has_atc;
	drawCmd_t user;
	vertex_t v;
	Array<drawState_t,4> stateStack;
	int stateStackTop;
	_7A482BBA0D1D34ED5A2E6984BF7642B3 viewport;
	vec4_t vertScale;
	vec4_t zoom;
	int n;
	SDL_Rect scissor;
	drawState_t hwState;
	drawState_t force;
	_BB972E60500CC126FD974613927DE0B4 pp;
	unsigned int uploadFormat;
	int uploadType;
	const char* extensions;
	const char* versionstring;
	int majorVersion;
	int minorVersion;
	int sortStart;
	float blurAmount;
	DepthLockState depthLockState;
	int height;

	_2E5EFE1E426AFE93300464D67A75FAD3() = delete;
};

typedef _2E5EFE1E426AFE93300464D67A75FAD3 gl_t;

struct _E3958E369F0C9F787F3E14F852D69D7E
{
	bool enabled;
	int t;
	Array<int,4> zoomSrc;
	Array<int,4> zoomDst;

	_E3958E369F0C9F787F3E14F852D69D7E() = delete;
};

struct _73171CE4E72A650487C4601426896B7A
{
	void* d3dDll;
	void* d3dxDll;
	IDirect3D9* (__fastcall *D3DCreate)(unsigned int);
	HRESULT* (__fastcall *D3DXCreateEffect)(IDirect3DDevice9*, const void*, unsigned int, const _D3DXMACRO*, ID3DXInclude*, unsigned int, ID3DXEffectPool*, ID3DXEffect**, ID3DXBuffer**);
	IDirect3D9* d3dObject;
	IDirect3DDevice9* d3dDevice;
	_D3DPRESENT_PARAMETERS_ d3dpp;
	Array<texture_t_DX,512> textures;
	Array<program_t,18> programs;
	d3dvertex_t* vertScratch;
	IDirect3DVertexBuffer9* verts;
	Array<drawCmd_t,8192> cmds;
	Array<vec4_t,4> projections;
	drawCmd_t user;
	d3dvertex_t v;
	Array<drawState_t,4> stateStack;
	int stateStackTop;
	_7A482BBA0D1D34ED5A2E6984BF7642B3 viewport;
	vec4_t vertScale;
	vec4_t zoom;
	int n;
	SDL_Rect scissor;
	drawState_t hwState;
	drawState_t force;
	_E3958E369F0C9F787F3E14F852D69D7E pp;
	_D3DFORMAT uploadFormat;
	int sortStart;
	float blurAmount;
	bool forceReset;
	DepthLockState depthLockState;
	Array<samplerState_t,2> samplerStates;
	IDirect3DVertexDeclaration9* dxVertexDecl;

	_73171CE4E72A650487C4601426896B7A() = delete;
};

typedef _73171CE4E72A650487C4601426896B7A d3d_t;

struct glyphHashTable_t
{
	int numElements;
	Array<glyphHashEntry_t,32749> table;

	glyphHashTable_t() = delete;
};

struct font_t
{
	Array<char,64> name;
	int space;
	stbtt_fontinfo fontInfo;
	sheet* fontSheets;
	stbrp_context* packingContext;
	stbrp_node* packingNodes;
	int numFontSizes;
	int currentSheetIndex;
	int numGlyphMaps;
	int maxNumGlyphMaps;
	glyphmap_t* newGlyphMapping;
	int* pointSizeToGlyphIndexMapping;
	line_metric* newLineMetrics;
	char* fileBuffer;
	int metricTopMax;
	int metricBottomMax;
	int metricRight;
	glyphHashTable_t glyphHashTable;
	glyphAdvance_t* glyphAdvance;

	font_t() = delete;
};

struct SDL_VideoDevice
{
	struct _B384F519FE8089F07030757CCCD746CE
	{
		int red_size;
		int green_size;
		int blue_size;
		int alpha_size;
		int depth_size;
		int buffer_size;
		int stencil_size;
		int double_buffer;
		int accum_red_size;
		int accum_green_size;
		int accum_blue_size;
		int accum_alpha_size;
		int stereo;
		int multisamplebuffers;
		int multisamplesamples;
		int accelerated;
		int major_version;
		int minor_version;
		int flags;
		int profile_mask;
		int share_with_current_context;
		int release_behavior;
		int framebuffer_srgb_capable;
		int retained_backing;
		int driver_loaded;
		Array<char,256> driver_path;
		void* dll_handle;

		_B384F519FE8089F07030757CCCD746CE() = delete;
	};

	const char* name;
	int (__fastcall *VideoInit)(SDL_VideoDevice*);
	void (__fastcall *VideoQuit)(SDL_VideoDevice*);
	int (__fastcall *GetDisplayBounds)(SDL_VideoDevice*, SDL_VideoDisplay*, SDL_Rect*);
	int (__fastcall *GetDisplayDPI)(SDL_VideoDevice*, SDL_VideoDisplay*, float*, float*, float*);
	void (__fastcall *GetDisplayModes)(SDL_VideoDevice*, SDL_VideoDisplay*);
	int (__fastcall *SetDisplayMode)(SDL_VideoDevice*, SDL_VideoDisplay*, SDL_DisplayMode*);
	int (__fastcall *CreateWindowA)(SDL_VideoDevice*, SDL_Window*);
	int (__fastcall *CreateWindowFrom)(SDL_VideoDevice*, SDL_Window*, const void*);
	void (__fastcall *SetWindowTitle)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *SetWindowIcon)(SDL_VideoDevice*, SDL_Window*, SDL_Surface*);
	void (__fastcall *SetWindowPosition)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *SetWindowSize)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *SetWindowMinimumSize)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *SetWindowMaximumSize)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *ShowWindow)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *HideWindow)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *RaiseWindow)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *MaximizeWindow)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *MinimizeWindow)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *RestoreWindow)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *SetWindowBordered)(SDL_VideoDevice*, SDL_Window*, SDL_bool);
	void (__fastcall *SetWindowFullscreen)(SDL_VideoDevice*, SDL_Window*, SDL_VideoDisplay*, SDL_bool);
	int (__fastcall *SetWindowGammaRamp)(SDL_VideoDevice*, SDL_Window*, const unsigned __int16*);
	int (__fastcall *GetWindowGammaRamp)(SDL_VideoDevice*, SDL_Window*, wchar_t*);
	void (__fastcall *SetWindowGrab)(SDL_VideoDevice*, SDL_Window*, SDL_bool);
	void (__fastcall *DestroyWindow)(SDL_VideoDevice*, SDL_Window*);
	int (__fastcall *CreateWindowFramebuffer)(SDL_VideoDevice*, SDL_Window*, unsigned int*, void**, int*);
	int (__fastcall *UpdateWindowFramebuffer)(SDL_VideoDevice*, SDL_Window*, const SDL_Rect*, int);
	void (__fastcall *DestroyWindowFramebuffer)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *OnWindowEnter)(SDL_VideoDevice*, SDL_Window*);
	SDL_ShapeDriver shape_driver;
	SDL_bool (__fastcall *GetWindowWMInfo)(SDL_VideoDevice*, SDL_Window*, SDL_SysWMinfo*);
	int (__fastcall *GL_LoadLibrary)(SDL_VideoDevice*, const char*);
	void* (__fastcall *GL_GetProcAddress)(SDL_VideoDevice*, const char*);
	void (__fastcall *GL_UnloadLibrary)(SDL_VideoDevice*);
	void* (__fastcall *GL_CreateContext)(SDL_VideoDevice*, SDL_Window*);
	int (__fastcall *GL_MakeCurrent)(SDL_VideoDevice*, SDL_Window*, void*);
	void (__fastcall *GL_GetDrawableSize)(SDL_VideoDevice*, SDL_Window*, int*, int*);
	int (__fastcall *GL_SetSwapInterval)(SDL_VideoDevice*, int);
	int (__fastcall *GL_GetSwapInterval)(SDL_VideoDevice*);
	void (__fastcall *GL_SwapWindow)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *GL_DeleteContext)(SDL_VideoDevice*, void*);
	void (__fastcall *PumpEvents)(SDL_VideoDevice*);
	void (__fastcall *SuspendScreenSaver)(SDL_VideoDevice*);
	void (__fastcall *StartTextInput)(SDL_VideoDevice*);
	void (__fastcall *StopTextInput)(SDL_VideoDevice*);
	void (__fastcall *SetTextInputRect)(SDL_VideoDevice*, SDL_Rect*);
	SDL_bool (__fastcall *HasScreenKeyboardSupport)(SDL_VideoDevice*);
	void (__fastcall *ShowScreenKeyboard)(SDL_VideoDevice*, SDL_Window*);
	void (__fastcall *HideScreenKeyboard)(SDL_VideoDevice*, SDL_Window*);
	SDL_bool (__fastcall *IsScreenKeyboardShown)(SDL_VideoDevice*, SDL_Window*);
	int (__fastcall *SetClipboardText)(SDL_VideoDevice*, const char*);
	char* (__fastcall *GetClipboardText)(SDL_VideoDevice*);
	SDL_bool (__fastcall *HasClipboardText)(SDL_VideoDevice*);
	int (__fastcall *ShowMessageBox)(SDL_VideoDevice*, const SDL_MessageBoxData*, int*);
	int (__fastcall *SetWindowHitTest)(SDL_Window*, SDL_bool);
	SDL_bool suspend_screensaver;
	int num_displays;
	SDL_VideoDisplay* displays;
	SDL_Window* windows;
	SDL_Window* grabbed_window;
	unsigned __int8 window_magic;
	unsigned int next_object_id;
	char* clipboard_text;
	SDL_VideoDevice::_B384F519FE8089F07030757CCCD746CE gl_config;
	SDL_Window* current_glwin;
	void* current_glctx;
	unsigned int current_glwin_tls;
	unsigned int current_glctx_tls;
	void* driverdata;
	SDL_GLDriverData* gl_data;
	SDL_EGL_VideoData* egl_data;
	SDL_PrivateGLESData* gles_data;
	void (__fastcall *free)(SDL_VideoDevice*);

	SDL_VideoDevice() = delete;
};

struct SDL_PixelFormat
{
	unsigned int format;
	SDL_Palette* palette;
	unsigned __int8 BitsPerPixel;
	unsigned __int8 BytesPerPixel;
	Array<unsigned __int8,2> padding;
	unsigned int Rmask;
	unsigned int Gmask;
	unsigned int Bmask;
	unsigned int Amask;
	unsigned __int8 Rloss;
	unsigned __int8 Gloss;
	unsigned __int8 Bloss;
	unsigned __int8 Aloss;
	unsigned __int8 Rshift;
	unsigned __int8 Gshift;
	unsigned __int8 Bshift;
	unsigned __int8 Ashift;
	int refcount;
	SDL_PixelFormat* next;

	SDL_PixelFormat() = delete;
};

struct SDL_MessageBoxColorScheme
{
	Array<SDL_MessageBoxColor,5> colors;

	SDL_MessageBoxColorScheme() = delete;
};

template<size_t length>
struct LCharString
{
	Array<char,length> data;

	LCharString() = delete;

	char getChar(size_t index)
	{
		if (index >= length) {
			return NULL;
		}
		return data[index];
	}

	void setChar(size_t index, char toSet)
	{
		if (index >= length) {
			return;
		}
		data[index] = toSet;
	}

	void set(const char* toSet)
	{
		size_t cpyLen = strlen(toSet);
		if (cpyLen > length) {
			cpyLen = length;
		}
		memcpy((void*)&data, toSet, cpyLen);
		if (cpyLen < length) {
			memset((void*)&data[cpyLen], 0, length - cpyLen);
		}
	}

	void get(lua_State* L)
	{
		char* localCopy = (char*)alloca(length + 1);
		size_t i = 0;
		for (; i < length; ++i) {
			char readVal = data[i];
			if (readVal == '\0') {
				break;
			}
			localCopy[i] = readVal;
		}
		localCopy[i] = '\0';
		lua_pushstring(L, localCopy);
	}

	operator char*()
	{
		return data;
	}
};

struct CResBinary : CRes
{
	struct vtbl : CRes::vtbl
	{
		vtbl() = delete;
	};

	LCharString<4> m_resVersion;

	CResBinary() = delete;
};

#pragma pack(push, 1)
struct CAreaVariable
{
	LCharString<32> m_name;
	unsigned __int16 m_type;
	unsigned __int16 m_resRefType;
	unsigned int m_dWValue;
	int m_intValue;
	long double m_floatValue;
	LCharString<32> m_stringValue;

	CAreaVariable() = delete;
};
#pragma pack(pop)

struct CVariable : CAreaVariable
{
	CVariable() = delete;

	typedef void (__thiscall *type_Construct)(CVariable* pThis);
	static type_Construct p_Construct;

	void Construct()
	{
		p_Construct(this);
	}
};

struct CMessageSetVariableAll : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CString m_sAreaName;
	CVariable m_variable;

	CMessageSetVariableAll() = delete;
};

struct DP_Player
{
	unsigned int id;
	LCharString<32> name;
	LCharString<32> remoteAddr;
	int sessionId;
	unsigned int flags;
	void* batton;
	IDPPeer* peer;
	bool in_game;

	DP_Player() = delete;
};

struct SteamUGCQueryCompleted_t
{
	unsigned __int64 m_handle;
	EResult m_eResult;
	unsigned int m_unNumResultsReturned;
	unsigned int m_unTotalMatchingResults;
	bool m_bCachedData;
	LCharString<256> m_rgchNextCursor;

	SteamUGCQueryCompleted_t() = delete;
};

struct SteamUGCDetails_t
{
	unsigned __int64 m_nPublishedFileId;
	EResult m_eResult;
	EWorkshopFileType m_eFileType;
	unsigned int m_nCreatorAppID;
	unsigned int m_nConsumerAppID;
	LCharString<129> m_rgchTitle;
	LCharString<8000> m_rgchDescription;
	unsigned __int64 m_ulSteamIDOwner;
	unsigned int m_rtimeCreated;
	unsigned int m_rtimeUpdated;
	unsigned int m_rtimeAddedToUserList;
	ERemoteStoragePublishedFileVisibility m_eVisibility;
	bool m_bBanned;
	bool m_bAcceptedForUse;
	bool m_bTagsTruncated;
	LCharString<1025> m_rgchTags;
	unsigned __int64 m_hFile;
	unsigned __int64 m_hPreviewFile;
	LCharString<260> m_pchFileName;
	int m_nFileSize;
	int m_nPreviewFileSize;
	LCharString<256> m_rgchURL;
	unsigned int m_unVotesUp;
	unsigned int m_unVotesDown;
	float m_flScore;
	unsigned int m_unNumChildren;
	unsigned __int64 m_ulTotalFilesSize;

	SteamUGCDetails_t() = delete;
};

struct SteamUGCRequestUGCDetailsResult_t
{
	SteamUGCDetails_t m_details;
	bool m_bCachedData;

	SteamUGCRequestUGCDetailsResult_t() = delete;
};

struct SDL_TextInputEvent
{
	unsigned int type;
	unsigned int timestamp;
	unsigned int windowID;
	LCharString<32> text;

	SDL_TextInputEvent() = delete;
};

struct SDL_TextEditingEvent
{
	unsigned int type;
	unsigned int timestamp;
	unsigned int windowID;
	LCharString<32> text;
	int start;
	int length;

	SDL_TextEditingEvent() = delete;
};

union SDL_Event
{
	SDL_EventType type;
	SDL_CommonEvent common;
	SDL_WindowEvent window;
	SDL_KeyboardEvent key;
	SDL_TextEditingEvent edit;
	SDL_TextInputEvent text;
	SDL_MouseMotionEvent motion;
	SDL_MouseButtonEvent button;
	SDL_MouseWheelEvent wheel;
	SDL_JoyAxisEvent jaxis;
	SDL_JoyBallEvent jball;
	SDL_JoyHatEvent jhat;
	SDL_JoyButtonEvent jbutton;
	SDL_JoyDeviceEvent jdevice;
	SDL_ControllerAxisEvent caxis;
	SDL_ControllerButtonEvent cbutton;
	SDL_ControllerDeviceEvent cdevice;
	SDL_AudioDeviceEvent adevice;
	SDL_QuitEvent quit;
	SDL_UserEvent user;
	SDL_SysWMEvent syswm;
	SDL_TouchFingerEvent tfinger;
	SDL_MultiGestureEvent mgesture;
	SDL_DollarGestureEvent dgesture;
	SDL_DropEvent drop;
	Array<unsigned __int8,56> padding;

	SDL_Event() = delete;
};

typedef void** (*type_bsearch)(void* key, void* base, size_t num, size_t width, void* func);
extern type_bsearch p_bsearch;

typedef int (*type_CompareCResByTypeThenName)(const CRes* a, const CRes* b);
extern type_CompareCResByTypeThenName p_CompareCResByTypeThenName;

typedef void (__cdecl *type_dimmDump)(CRes* pRes);
extern type_dimmDump p_dimmDump;

typedef CRes* (__cdecl *type_dimmGetResObject)(const CResRef* cResRef, int nType, bool createIfNotExists);
extern type_dimmGetResObject p_dimmGetResObject;

typedef const char* (__cdecl *type_dimmResolveFileName)(const char* fileName);
extern type_dimmResolveFileName p_dimmResolveFileName;

typedef void (__cdecl *type_dimmServiceFromMemory)(CRes* pRes, void* pData, int nSize, bool useTempOverride, bool makeCopy);
extern type_dimmServiceFromMemory p_dimmServiceFromMemory;

typedef float (__cdecl *type_DrawTransformFromScreenH)(float h);
extern type_DrawTransformFromScreenH p_DrawTransformFromScreenH;

typedef float (__cdecl *type_DrawTransformFromScreenW)(float w);
extern type_DrawTransformFromScreenW p_DrawTransformFromScreenW;

typedef float (__cdecl *type_DrawTransformToScreenH)(float h);
extern type_DrawTransformToScreenH p_DrawTransformToScreenH;

typedef float (__cdecl *type_DrawTransformToScreenW)(float w);
extern type_DrawTransformToScreenW p_DrawTransformToScreenW;

typedef uiMenu* (*type_findMenu)(const char* name, int panel, int state);
extern type_findMenu p_findMenu;

typedef bool (__cdecl *type_popupActive)();
extern type_popupActive p_popupActive;

typedef int (*type_rand)();
extern type_rand p_rand;

typedef void (*type_restoreMenuStack)();
extern type_restoreMenuStack p_restoreMenuStack;

typedef void (*type_saveMenuStack)();
extern type_saveMenuStack p_saveMenuStack;

typedef SDL_VideoDisplay* (*type_SDL_GetDisplayForWindow)(SDL_Window* window);
extern type_SDL_GetDisplayForWindow p_SDL_GetDisplayForWindow;

typedef int (*type_SDL_GetKeyFromName)(const char* name);
extern type_SDL_GetKeyFromName p_SDL_GetKeyFromName;

typedef char* (__cdecl *type_SDL_GetKeyName)(int key);
extern type_SDL_GetKeyName p_SDL_GetKeyName;

typedef SDL_WindowFlags (*type_SDL_GetWindowFlags)(SDL_Window* window);
extern type_SDL_GetWindowFlags p_SDL_GetWindowFlags;

typedef SDL_Window* (*type_SDL_GetWindowFromID)(uint id);
extern type_SDL_GetWindowFromID p_SDL_GetWindowFromID;

typedef int (*type_SDL_GL_SetSwapInterval)(int interval);
extern type_SDL_GL_SetSwapInterval p_SDL_GL_SetSwapInterval;

typedef void (*type_stopEditCapture)();
extern type_stopEditCapture p_stopEditCapture;

typedef uint (*type_strtoul)(const char* str, char** endptr, int base);
extern type_strtoul p_strtoul;

typedef bool (__cdecl *type_uiIsHidden)();
extern type_uiIsHidden p_uiIsHidden;

typedef bool (__cdecl *type_uiIsMenuOnStack)(CString* sMenu);
extern type_uiIsMenuOnStack p_uiIsMenuOnStack;

typedef void (*type_uiKillCapture)();
extern type_uiKillCapture p_uiKillCapture;

typedef void (*type_uiLoadMenu)(CResText* menuRes);
extern type_uiLoadMenu p_uiLoadMenu;

typedef uint (*type_applycolor)(uint c, uint t);
extern type_applycolor p_applycolor;

typedef int (__cdecl *type_BGGetPrivateProfileInt)(const char* section, const char* key, int default_value);
extern type_BGGetPrivateProfileInt p_BGGetPrivateProfileInt;

typedef int (*type_Chitin_GetSectionCallback)(lua_State* L);
extern type_Chitin_GetSectionCallback p_Chitin_GetSectionCallback;

typedef int (__cdecl *type_DecodeUTF8Char)(char** str);
extern type_DecodeUTF8Char p_DecodeUTF8Char;

typedef uint (*type_DrawAlpha)(uint alpha);
extern type_DrawAlpha p_DrawAlpha;

typedef void (*type_DrawBegin)(DrawMode mode);
extern type_DrawBegin p_DrawBegin;

typedef void (*type_DrawBeginScaled)(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh);
extern type_DrawBeginScaled p_DrawBeginScaled;

typedef void (*type_DrawBindTexture)(int texture);
extern type_DrawBindTexture p_DrawBindTexture;

typedef void (*type_DrawBlendFunc)(DrawBlend src, DrawBlend dst);
extern type_DrawBlendFunc p_DrawBlendFunc;

typedef void (*type_DrawClear)();
extern type_DrawClear p_DrawClear;

typedef uint (*type_DrawColor)(uint color);
extern type_DrawColor p_DrawColor;

typedef void (*type_DrawColorTone)(DrawTone tone);
extern type_DrawColorTone p_DrawColorTone;

typedef void (*type_DrawDisable)(DrawFeature f);
extern type_DrawDisable p_DrawDisable;

typedef void (*type_DrawEnable)(DrawFeature f);
extern type_DrawEnable p_DrawEnable;

typedef void (*type_DrawEnd)();
extern type_DrawEnd p_DrawEnd;

typedef void (*type_DrawEndScaled)();
extern type_DrawEndScaled p_DrawEndScaled;

typedef void (*type_drawLetters)(int X, int Y, int W, const SDL_Rect* rClip, const letter_t* letters, int nletters, int horizontalAlignment, font_t* font, int pointSize, int cursorPosition, int cursor, int selectionStart, int selectionEnd, int nLines, bool inlineColor, int indent, float fOffsetX, float fOffsetY);
extern type_drawLetters p_drawLetters;

typedef bool (__cdecl *type_drawMenu)(uiMenu* m, const SDL_Rect* window);
extern type_drawMenu p_drawMenu;

typedef void (*type_DrawOrtho11Begin)();
extern type_DrawOrtho11Begin p_DrawOrtho11Begin;

typedef void (*type_DrawOrtho11End)();
extern type_DrawOrtho11End p_DrawOrtho11End;

typedef void (*type_DrawPopState)();
extern type_DrawPopState p_DrawPopState;

typedef void (*type_DrawPushState)();
extern type_DrawPushState p_DrawPushState;

typedef void (*type_DrawQuad)(const CRect* rDest, const CRect* rClip);
extern type_DrawQuad p_DrawQuad;

typedef void (*type_DrawReadPixels_DX)(int x, int y, int width, int height, byte* pixels);
extern type_DrawReadPixels_DX p_DrawReadPixels_DX;

typedef void (*type_DrawReadPixels_GL)(int x, int y, int width, int height, byte* pixels);
extern type_DrawReadPixels_GL p_DrawReadPixels_GL;

typedef void (*type_drawSlice)(const SDL_Rect* dr, const SDL_Rect* r, const SDL_Rect* rClip, float scaleX, float scaleY, bool unused);
extern type_drawSlice p_drawSlice;

typedef void (*type_drawSliceSide)(const SDL_Rect* dr, const SDL_Rect* r, const SDL_Rect* rClip, float scaleX, float scaleY, bool wide);
extern type_drawSliceSide p_drawSliceSide;

typedef void (*type_DrawTexCoord)(int s, int t);
extern type_DrawTexCoord p_DrawTexCoord;

typedef bool (__cdecl *type_drawTop)(const SDL_Rect* window);
extern type_drawTop p_drawTop;

typedef void (__cdecl *type_DrawTransformToScreen)(SDL_Rect* w, SDL_Rect* s);
extern type_DrawTransformToScreen p_DrawTransformToScreen;

typedef void (*type_DrawVertex)(int x, int y);
extern type_DrawVertex p_DrawVertex;

typedef bool (__cdecl *type_eventMenu)(uiMenu* pMenu, SDL_Event* pEvent, SDL_Rect* pWindow);
extern type_eventMenu p_eventMenu;

typedef void (*type_fadeSounds)();
extern type_fadeSounds p_fadeSounds;

typedef void (__cdecl *type_fontAddTempGlyph)(font_t* font, int glyph, int pointSize, glyphmap_t* glyphMapping);
extern type_fontAddTempGlyph p_fontAddTempGlyph;

typedef int (__cdecl *type_fontGetGlyphIndex)(font_t* font, int glyph);
extern type_fontGetGlyphIndex p_fontGetGlyphIndex;

typedef glyphmap_t* (__cdecl *type_fontGetGlyphMap)(font_t* font, int pointSize);
extern type_fontGetGlyphMap p_fontGetGlyphMap;

typedef int (__cdecl *type_fontGetKernAdvance)(font_t* font, int glyphIndex1, int glyphIndex2);
extern type_fontGetKernAdvance p_fontGetKernAdvance;

typedef bool (__cdecl *type_fontIsCommandLetter)(char c);
extern type_fontIsCommandLetter p_fontIsCommandLetter;

typedef size_t (*type_fwrite)(const void* buffer, size_t size, size_t count, FILE* stream);
extern type_fwrite p_fwrite;

typedef int (*type_l_log_print)(lua_State* L);
extern type_l_log_print p_l_log_print;

typedef _iobuf* (__cdecl *type_OpenIniFile)(const char* path, const char* mode);
extern type_OpenIniFile p_OpenIniFile;

typedef int (*type_panic)(lua_State* L);
extern type_panic p_panic;

typedef void (*type_SDL_Delay)(uint ms);
extern type_SDL_Delay p_SDL_Delay;

typedef SDL_Keymod (*type_SDL_GetModState)();
extern type_SDL_GetModState p_SDL_GetModState;

typedef uint (*type_SDL_GetTicks)();
extern type_SDL_GetTicks p_SDL_GetTicks;

typedef void (__cdecl *type_SDL_Log)(const char* fmt, ...);
extern type_SDL_Log p_SDL_Log;

typedef int (__cdecl *type_SDL_ShowSimpleMessageBox)(uint flags, const char* title, const char* message, SDL_Window* window);
extern type_SDL_ShowSimpleMessageBox p_SDL_ShowSimpleMessageBox;

typedef void (*type_SearchThreadMain)();
extern type_SearchThreadMain p_SearchThreadMain;

typedef int (__cdecl *type_stbtt_FindGlyphIndex)(stbtt_fontinfo* info, int unicode_codepoint);
extern type_stbtt_FindGlyphIndex p_stbtt_FindGlyphIndex;

typedef void (*type_uiDrawSlicedRect)(int rectNum, const SDL_Rect* bounds, int alpha, const SDL_Rect* rClip);
extern type_uiDrawSlicedRect p_uiDrawSlicedRect;

typedef int (*type_uiExecLuaInt)(int id);
extern type_uiExecLuaInt p_uiExecLuaInt;

typedef void (__cdecl *type_uiHandleTooltip)();
extern type_uiHandleTooltip p_uiHandleTooltip;

typedef bool (*type_uiPop)(const char* name);
extern type_uiPop p_uiPop;

typedef bool (*type_uiPush)(const char* name);
extern type_uiPush p_uiPush;

typedef void (*type_uiSetHidden)(bool bHidden);
extern type_uiSetHidden p_uiSetHidden;

typedef int (*type_uiVariantAsInt)(uiVariant* var);
extern type_uiVariantAsInt p_uiVariantAsInt;

typedef char* (__cdecl *type_va)(const char* format, ...);
extern type_va p_va;

typedef int (__cdecl *type_wordwrap)(letter_t* letters, int maxletters, int* numletters, const char* text, int width, font_t* font, int pointSize, int pointIndex, int maxLines, int* lastLineHeight, adjustmentData_t* adjustData, int indent);
extern type_wordwrap p_wordwrap;

typedef float (*type_XScreenToZoomed)(float x);
extern type_XScreenToZoomed p_XScreenToZoomed;

typedef float (*type_YScreenToZoomed)(float y);
extern type_YScreenToZoomed p_YScreenToZoomed;

extern char** p_afxPchNil;
extern _35F126B06FBEF93EF81BE920E2D7EDF1* p_capture;
extern bool* p_fingerDown;
extern uiMenu** p_g_backgroundMenu;
extern RendererType* p_g_drawBackend;
extern Array<keyword,124>* p_g_keywords;
extern lua_State** p_g_lua;
extern uiMenu** p_g_overlayMenu;
extern CBaldurChitin** p_g_pBaldurChitin;
extern int* p_menuLength;
extern Array<uiMenu,256>* p_menus;
extern CResText** p_menuSrc;
extern Array<uiMenu*,256>* p_menuStack;
extern int* p_nextStackMenuIdx;
extern int* p_numMenus;
extern CTypedPtrArray<CPtrArray,CRes*>* p_resources;
extern _0E5B34B6ACBB54D058261B16827425C7* p_tooltip;
extern _E0F28929DE512A6510251329DBCD9F43* p_transition;
extern ConstArray<ushort,1765>* p_yy_action;
extern ConstArray<ushort,329>* p_yy_default;
extern ConstArray<byte,1765>* p_yy_lookahead;
extern ConstArray<short,122>* p_yy_reduce_ofst;
extern ConstArray<short,174>* p_yy_shift_ofst;
extern ConstArray<_D98D369160A0DDA2B95F5D0F301081BB,157>* p_yyRuleInfo;
extern _73171CE4E72A650487C4601426896B7A* p_d3d;
extern Array<letter_t,262144>* p_g_letters;
extern _2E5EFE1E426AFE93300464D67A75FAD3* p_gl;
extern GLint (__cdecl **p_glGetUniformLocation)(GLuint program, const GLchar* name);
extern void (__cdecl **p_glUniform1i)(GLint location, GLint v0);
extern Array<char,16>* p_lang;
extern int* p_optionsHaveChanged;
extern Array<slicedRect,6>* p_slicedRects;

struct CVisualEffectBase
{
	unsigned int m_nTimedEventOffset;
	unsigned int m_nTimedEventCount;
	unsigned int m_nTriggeredEventOffset;
	unsigned int m_nTriggeredEventCount;
	unsigned int m_nTargetType;
	int m_nSpeed;
	int m_nDuration;
	CPoint m_ptStartDeltaV;
	int m_nDeltaVDec;
	int m_nHeight;
	unsigned int m_flags;
	Array<unsigned int,100> m_extra;

	CVisualEffectBase() = delete;
};

struct CVisibilityMapTreeNode
{
	CPoint m_relativePos;
	unsigned __int16 m_nRange;
	Array<__int16,3> m_aChildren;
	__int16 m_parent;

	CVisibilityMapTreeNode() = delete;
};

struct CVisibilityMap
{
	static Array<byte,8>* p_m_SSToVSTable;
	unsigned __int16* m_pMap;
	int m_nMapSize;
	__int16 m_nWidth;
	__int16 m_nHeight;
	unsigned __int8 m_bOutDoor;
	CSearchBitmap* m_pSearchMap;
	Array<int,15> m_aCharacterIds;
	CVisibilityMapTreeNode** m_pVisMapTrees;
	CVisibilityMapEllipse* m_pVisMapEllipses;

	CVisibilityMap() = delete;

	byte Override_AddCharacter(CPoint* pos, int charId, byte* pVisibleTerrainTable, byte visualRange, int* pRemovalTable);
	int Override_IsCharacterIdOnMap(int charId);
	void Override_RemoveCharacter(CPoint* ptOldPos, int charId, byte* pVisibleTerrainTable, byte visualRange, int* pRemovalTable, byte bRemoveCharId);
	void Override_UpDate(CPoint* ptOldPos, CPoint* ptNewPos, int charId, byte* pVisibleTerrainTable, byte visualRange, int* pRemovalTable, byte bForceUpdate);
};

struct CVidPalette
{
	static Array<byte,7>* p_m_SuppressTintMasks;
	static Array<uint,256>* p_RANGE_COLORS;
	unsigned __int64 m_nAUCounter;
	unsigned __int64 m_nAUCounterBase;
	tagRGBQUAD* m_pPalette;
	int m_nEntries;
	unsigned int rgbGlobalTint;
	unsigned __int16 m_nType;
	unsigned __int8 m_bPaletteOwner;
	int m_bSubRangesCalculated;
	Array<unsigned __int8,7> m_rangeColors;

	CVidPalette() = delete;

	typedef int (__thiscall *type_GetAdd)(CVidPalette* pThis, CVIDPALETTE_COLOR* rgbInv, CVIDIMG_PALETTEAFFECT* pAffectArgs, int* nShiftBack, uint dwFlags);
	static type_GetAdd p_GetAdd;

	typedef int (__thiscall *type_GetLight)(CVidPalette* pThis, CVIDPALETTE_COLOR* rgbLight, CVIDIMG_PALETTEAFFECT* pAffectArgs, uint dwFlags);
	static type_GetLight p_GetLight;

	typedef int (__thiscall *type_GetReservedEntries)(CVidPalette* pThis, uint dwFlags);
	static type_GetReservedEntries p_GetReservedEntries;

	typedef int (__thiscall *type_GetTint)(CVidPalette* pThis, CVIDPALETTE_COLOR* rgbTint, CVIDIMG_PALETTEAFFECT* pAffectArgs, int* nShiftBack, int* nMaxValue, uint dwFlags);
	static type_GetTint p_GetTint;

	typedef void (__thiscall *type_SetAUCounter)(CVidPalette* pThis);
	static type_SetAUCounter p_SetAUCounter;

	int GetAdd(CVIDPALETTE_COLOR* rgbInv, CVIDIMG_PALETTEAFFECT* pAffectArgs, int* nShiftBack, uint dwFlags)
	{
		return p_GetAdd(this, rgbInv, pAffectArgs, nShiftBack, dwFlags);
	}

	int GetLight(CVIDPALETTE_COLOR* rgbLight, CVIDIMG_PALETTEAFFECT* pAffectArgs, uint dwFlags)
	{
		return p_GetLight(this, rgbLight, pAffectArgs, dwFlags);
	}

	int GetReservedEntries(uint dwFlags)
	{
		return p_GetReservedEntries(this, dwFlags);
	}

	int GetTint(CVIDPALETTE_COLOR* rgbTint, CVIDIMG_PALETTEAFFECT* pAffectArgs, int* nShiftBack, int* nMaxValue, uint dwFlags)
	{
		return p_GetTint(this, rgbTint, pAffectArgs, nShiftBack, nMaxValue, dwFlags);
	}

	void SetAUCounter()
	{
		p_SetAUCounter(this);
	}

	void Override_RealizeResource3d(uint* pDestPalette, uint dwFlags, CVIDIMG_PALETTEAFFECT* pAffectArgs, uint nTransVal);
};

struct CVIDIMG_PALETTEAFFECT
{
	unsigned int rgbTintColor;
	unsigned int rgbAddColor;
	unsigned int rgbLightColor;
	Array<unsigned int*,7> pRangeTints;
	Array<unsigned __int8,8> aRangeTintPeriods;
	Array<unsigned int*,7> pRangeAdds;
	Array<unsigned __int8,8> aRangeAddPeriods;
	Array<unsigned int*,7> pRangeLights;
	Array<unsigned __int8,7> aRangeLightPeriods;
	unsigned __int8 suppressTints;

	CVIDIMG_PALETTEAFFECT() = delete;
};

struct CVidImage
{
	CVidPalette m_cPalette;
	CVIDIMG_PALETTEAFFECT mPaletteAffects;

	CVidImage() = delete;
};

struct CVidTile : CVidImage
{
	CResTile* pRes;
	unsigned int m_dwFlags;

	CVidTile() = delete;

	void Override_RenderTexture(int nTextureId, CRect* rDest, int x, int y, uint dwFlags);
};

struct CTlkTable
{
	CMapStringToString m_mapTokens;
	unsigned __int8 m_currentGender;
	CTlkFileOverride m_override;
	Array<CFileView*,2> m_tlkFiles;
	unsigned int* m_engineStrings;
	unsigned int m_nEngineStrings;
	unsigned int m_nEngineStringBase;

	CTlkTable() = delete;

	typedef byte (__thiscall *type_Fetch)(CTlkTable* pThis, uint strId, STR_RES* strRes, int ignoreSTRREFON);
	static type_Fetch p_Fetch;

	byte Fetch(uint strId, STR_RES* strRes, int ignoreSTRREFON)
	{
		return p_Fetch(this, strId, strRes, ignoreSTRREFON);
	}
};

struct CSteam
{
	struct SubscribedItems
	{
		Array<unsigned __int64,16> vecPublished;
		int curSubscribed;
		int numSubscribed;

		SubscribedItems() = delete;
	};

	bool m_isSteamConnected;
	CSteamID m_SteamID;
	CCallResult<CSteam,CreateItemResult_t> m_CreateItemCompleted;
	CCallResult<CSteam,SteamUGCQueryCompleted_t> m_PublishedQueryCompleted;
	CCallResult<CSteam,SubmitItemUpdateResult_t> m_SubmitItemUpdateCompleted;
	int m_RemainingPublished;
	int m_CurPagePublished;
	CString m_PublishingName;
	CString m_PublishingDir;
	int m_CloudState;
	CCallResult<CSteam,SteamUGCRequestUGCDetailsResult_t> m_RequestUGCDetailsCompleted;
	CSteam::SubscribedItems m_Subscribed;
	unsigned __int64 m_nUploadId;
	ISteamRemoteStorage* m_RemoteStorage;
	ISteamUGC* m_UGC;
	ISteamUserStats* m_UserStats;
	void (*logger)(const char*, ...);

	CSteam() = delete;
};

struct CSoundMixerImp
{
	ALCcontext_struct* alContext;
	ALCdevice_struct* alDevice;
	Array<float,3> pos;
	int bMixerInitialized;
	int bStreamPlaying;
	int m_bMusicInitialized;
	int bInPositionUpdate;
	int bInSoundUpdate;
	int bInQueueUpdate;
	int bInLoopingUpdate;
	unsigned int m_dwEAXProperties;
	CSoundProperties m_soundProperties;
	int m_nNumSongs;
	int m_nLastSong;
	int m_nCurrentSong;
	int m_nQuietMusicVolume;
	unsigned __int64 m_nActiveArea;
	int m_nDuckingOn;
	CDWordArray m_aMusicSlots;
	Array<unsigned __int8,10001> m_tSqrtTable;
	int nMaxVoices;
	CTypedPtrList<CPtrList,CVoice*> lVoices;
	CTypedPtrList<CPtrList,CSound*> lWaiting;
	CTypedPtrList<CPtrList,CSound*> lLooping;
	CTypedPtrArray<CPtrArray,CSoundChannel*> aChannels;
	int nMaxChannels;
	int nGlobalVolume;
	int nPanRange;
	int nXCoordinate;
	int nYCoordinate;
	int nZCoordinate;
	CTypedPtrList<CPtrList,CMusicPosition*> m_lMusicPositions;

	CSoundMixerImp() = delete;
};

struct CSearchRequest
{
	unsigned __int8 m_serviceState;
	unsigned __int8 m_collisionDelay;
	int m_collisionSearch;
	unsigned __int8 m_sourceSide;
	unsigned __int8 m_nPartyIds;
	unsigned __int8 m_nTargetIds;
	unsigned __int8 m_nTargetPoints;
	int m_removeSelf;
	unsigned __int8 m_frontList;
	CSearchBitmap* m_searchBitmap;
	Array<unsigned __int8,16> m_terrainTable;
	int m_pathSmooth;
	int m_exclusiveTargetPoints;
	int m_sourceId;
	tagPOINT m_sourcePt;
	int* m_partyIds;
	int* m_targetIds;
	tagPOINT* m_targetPoints;
	int m_minNodes;
	int m_maxNodes;
	int m_minNodesBack;
	int m_maxNodesBack;
	int m_bBump;
	__int16 m_searchRc;
	__int16 m_nPath;
	int* m_pPath;

	CSearchRequest() = delete;
};

struct CScreenMovies : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	int m_nEngineState;
	CStringList* m_pMovies;
	int m_nMovieIndex;
	CString m_sSelectedMovie;

	CScreenMovies() = delete;
};

struct CScreenConnection : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	int m_bCtrlKeyDown;
	int m_bShiftKeyDown;
	int m_bCapsLockKeyOn;
	int m_nProtocol;
	int m_nSessionIndex;
	_GUID m_guidSession;
	unsigned int m_dwLastSessionRefresh;
	int m_nEnumServiceProvidersCountDown;
	int m_bStartedCountDown;
	unsigned __int8 m_bFirstRender;
	unsigned __int8 m_bEliminateInitialize;
	unsigned __int8 m_bEMSwapped;
	unsigned __int8 m_bEMValue;
	unsigned __int8 m_bEMWaiting;
	unsigned __int8 m_nEMEvent;
	unsigned __int8 m_nEMEventStage;
	int m_nErrorState;
	unsigned int m_strErrorText;
	int m_nNumErrorButtons;
	Array<unsigned int,3> m_strErrorButtonText;
	int m_bAllowInput;
	unsigned __int8 m_bEnumeratingAsynchronous;
	unsigned __int8 m_bJoinWaiting;
	unsigned __int8 m_bJoinComplete;
	unsigned __int8 m_nJoinEvent;
	int m_nJoinErrorCode;
	unsigned __int8 m_bJoinReturnValue;
	int m_nWaitingForProviderNumber;
	int m_nWaitingForProviderCount;

	CScreenConnection() = delete;
};

struct CResRef
{
	Array<unsigned __int8,8> m_resRef;

	typedef void (__thiscall *type_CopyToString)(CResRef* pThis, CString* str);
	static type_CopyToString p_CopyToString;

	typedef bool (__thiscall *type_EqualsString)(const CResRef* pThis, const char* pName);
	static type_EqualsString p_EqualsString;

	void get(lua_State* L)
	{
		char* localCopy = (char*)alloca(sizeof(m_resRef) + 1);
		size_t i = 0;
		for (; i < sizeof(m_resRef); ++i) {
			char readVal = m_resRef[i];
			if (readVal == '\0') {
				break;
			}
			localCopy[i] = readVal;
		}
		localCopy[i] = '\0';
		lua_pushstring(L, localCopy);
	}

	void set(const char* newVal)
	{
		size_t i = 0;
		for (; i < sizeof(m_resRef); ++i) {
			char readVal = newVal[i];
			if (readVal >= 97 && readVal <= 122) {
				readVal -= 32;
			}
			m_resRef[i] = readVal;
			if (readVal == '\0') {
				break;
			}
		}
		for (; i < sizeof(m_resRef); ++i) {
			m_resRef[i] = '\0';
		}
	}

	CResRef(const char* chars)
	{
		set(chars);
	}

	CResRef()
	{
		memset(m_resRef, 0, 8);
	}

	void copy(CResRef* newVal)
	{
		*reinterpret_cast<__int64*>(&m_resRef) = *reinterpret_cast<__int64*>(newVal);
	}

	void toNullTerminatedStr(char* nullTerminatedStr)
	{
		size_t i = 0;
		for (; i < sizeof(m_resRef); ++i) {
			const char readVal = m_resRef[i];
			if (readVal == '\0') {
				break;
			}
			nullTerminatedStr[i] = readVal;
		}
		nullTerminatedStr[i] = '\0';
	}

	void CopyToString(CString* str)
	{
		p_CopyToString(this, str);
	}

	bool operator==(const char* pName) const
	{
		return p_EqualsString(this, pName);
	}
};

struct CAIScript
{
	CResRef cResRef;
	CTypedPtrList<CPtrList,CAIConditionResponse*> m_caList;

	CAIScript() = delete;

	typedef void (__thiscall *type_Construct_Overload_Manual)(CAIScript* pThis, CResRef cNewResRef, int playerscript);
	static type_Construct_Overload_Manual p_Construct_Overload_Manual;

	typedef void (__thiscall *type_Destruct)(CAIScript* pThis);
	static type_Destruct p_Destruct;

	void Construct(CResRef cNewResRef, int playerscript)
	{
		p_Construct_Overload_Manual(this, cNewResRef, playerscript);
	}

	void Destruct()
	{
		p_Destruct(this);
	}
};

struct CAbilityId
{
	__int16 m_itemType;
	__int16 m_itemNum;
	__int16 m_abilityNum;
	CResRef m_res;
	unsigned __int8 m_targetType;
	unsigned __int8 m_targetCount;
	unsigned int m_toolTip;

	CAbilityId() = delete;

	typedef void (__thiscall *type_Construct)(CAbilityId* pThis);
	static type_Construct p_Construct;

	void Construct()
	{
		p_Construct(this);
	}
};

struct CButtonData
{
	CResRef m_icon;
	unsigned int m_name;
	CResRef m_launcherIcon;
	unsigned int m_launcherName;
	__int16 m_count;
	CAbilityId m_abilityId;
	unsigned __int8 m_bDisabled;
	unsigned __int8 m_bDisplayCount;

	CButtonData() = delete;

	typedef void (__thiscall *type_Construct)(CButtonData* pThis);
	static type_Construct p_Construct;

	void Construct()
	{
		p_Construct(this);
	}
};

struct CGameDialogSprite
{
	CResRef m_file;
	CTypedPtrArray<CPtrArray,CGameDialogEntry*> m_dialogEntries;
	CTypedPtrArray<CPtrArray,CGameDialogEntry*> m_dialogEntriesOrdered;
	int m_characterIndex;
	int m_talkerIndex;
	unsigned int m_currentEntryIndex;
	int m_waitingForResponse;
	int m_responseMarker;
	unsigned int m_playerColor;
	CString m_playerName;
	int m_dialogFreezeCounter;
	int m_dialogFreezeMultiplayer;
	unsigned int m_dWFlags;
	int m_bPlayedStartSound;
	int m_bItemDialog;
	int m_bSuppressName;
	int m_UpdateTime;

	CGameDialogSprite() = delete;

	typedef void (__thiscall *type_EndDialog)(CGameDialogSprite* pThis);
	static type_EndDialog p_EndDialog;

	typedef void (__thiscall *type_ResetDialogStates)(CGameDialogSprite* pThis);
	static type_ResetDialogStates p_ResetDialogStates;

	void EndDialog()
	{
		p_EndDialog(this);
	}

	void ResetDialogStates()
	{
		p_ResetDialogStates(this);
	}
};

struct CMessageAddVVCInternal : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_res;

	CMessageAddVVCInternal() = delete;
};

struct CMessageChangeStoreMarkup : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_sStore;
	unsigned int m_buy;
	unsigned int m_sell;

	CMessageChangeStoreMarkup() = delete;
};

struct CMessageCleanAir : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_resref;
	CResRef m_table;

	CMessageCleanAir() = delete;
};

struct CMessageDreamScriptResRef : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_cResRefDialog;

	CMessageDreamScriptResRef() = delete;
};

struct CMessageFamiliarRemoveResRef : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_resRef;
	unsigned __int8 m_nAlignment;
	unsigned __int8 m_nLevel;

	CMessageFamiliarRemoveResRef() = delete;
};

struct CMessageForceRandomEncounter : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_cRes;
	CString m_sEntryPoint;

	CMessageForceRandomEncounter() = delete;
};

struct CMessagePlaySoundRef : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_cResSound;
	unsigned __int8 m_nChannel;
	unsigned __int8 m_bPositioned;
	int m_bSendToMe;

	CMessagePlaySoundRef() = delete;
};

struct CMessageRemoveVVCInternal : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_res;
	unsigned __int8 m_level;

	CMessageRemoveVVCInternal() = delete;
};

struct CMessageSetAreaScript : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_script;
	__int16 m_nSlot;

	CMessageSetAreaScript() = delete;
};

struct CMessageSetCampaign : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_campaign;

	CMessageSetCampaign() = delete;
};

struct CMessageSetCurrentArea : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_cResRefDialog;

	CMessageSetCurrentArea() = delete;
};

struct CMessageSetDialogResRef : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_cResRefDialog;

	CMessageSetDialogResRef() = delete;
};

struct CMessageSetMusic : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_sArea;
	unsigned int m_music;
	unsigned __int8 m_slot;

	CMessageSetMusic() = delete;
};

struct CMessageSetPortraitLarge : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_cResRefDialog;

	CMessageSetPortraitLarge() = delete;
};

struct CMessageSetPortraitSmall : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_cResRefDialog;

	CMessageSetPortraitSmall() = delete;
};

struct CMessageSetRestEncounterProbability : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_sArea;
	unsigned __int8 m_prob;
	unsigned __int8 m_bDayProb;

	CMessageSetRestEncounterProbability() = delete;
};

struct CMessageSetWorldmap : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_worldmap;

	CMessageSetWorldmap() = delete;
};

struct CMessageSetWorldmapAreaFlag : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_area;
	int m_value;
	int m_setreset;

	CMessageSetWorldmapAreaFlag() = delete;
};

struct CMessageStartTextScreen : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_screen;

	CMessageStartTextScreen() = delete;
};

struct CMessageStartVEF : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_res;
	CString m_sAreaString;
	CPoint m_start;
	CPoint m_target;
	__int16 m_height;

	CMessageStartVEF() = delete;

	typedef void (__thiscall *type_Construct)(CMessageStartVEF* pThis, const CResRef* ref, const CString* area, const CPoint* start, const CPoint targetPt, short height, int caller, int target);
	static type_Construct p_Construct;

	void Construct(const CResRef* ref, const CString* area, const CPoint* start, const CPoint targetPt, short height, int caller, int target)
	{
		p_Construct(this, ref, area, start, targetPt, height, caller, target);
	}
};

struct CMessageStaticPalette : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_res;

	CMessageStaticPalette() = delete;
};

struct CMessageStoreDemand : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_store;

	CMessageStoreDemand() = delete;
};

struct CMessageStoreRelease : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_store;

	CMessageStoreRelease() = delete;
};

struct CMessageStoreRemoveItem : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_store;
	CResRef m_itemId;
	unsigned int m_flags;

	CMessageStoreRemoveItem() = delete;
};

struct CMessageStoreReplaceItem : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_store;
	CResRef m_oldItem;
	CResRef m_newItem;

	CMessageStoreReplaceItem() = delete;
};

struct CMessageUpdateScript : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_resref;
	__int16 m_level;

	CMessageUpdateScript() = delete;
};

template<class RES_CLASS, int RES_ID>
struct CResHelper
{
	RES_CLASS* pRes;
	CResRef cResRef;

	CResHelper() = delete;

	typedef void (__thiscall *type_SetResRef)(CResHelper* pThis, const CResRef* cNewResRef, int bSetAutoRequest, int bWarningIfMissing);
	static type_SetResRef p_SetResRef;

	void Construct()
	{
		pRes = nullptr;
		new (&cResRef) CResRef{};
	}

	void Destruct()
	{
		pRes = nullptr;
	}

	void SetResRef(const CResRef* cNewResRef, int bSetAutoRequest, int bWarningIfMissing)
	{
		static_assert(
			(std::is_same<RES_CLASS,CResCRE>::value && RES_ID == 1009),
			"Unbound template use"
		);
		p_SetResRef(this, cNewResRef, bSetAutoRequest, bWarningIfMissing);
	}
};

struct CVidMosaic : CVidImage, CResHelper<CResMosaic,1004>
{
	CVidMosaic() = delete;
};

struct C2DArray : CResHelper<CResText,1012>
{
	VariableArray<CString>* m_pNamesX;
	VariableArray<CString>* m_pNamesY;
	VariableArray<CString>* m_pArray;
	CString m_default;
	__int16 m_nSizeX;
	__int16 m_nSizeY;

	C2DArray() = delete;

	typedef void (__thiscall *type_Construct)(C2DArray* pThis);
	static type_Construct p_Construct;

	typedef void (__thiscall *type_Destruct)(C2DArray* pThis);
	static type_Destruct p_Destruct;

	typedef const CString* (__thiscall *type_GetAtCStringLabels)(const C2DArray* pThis, const CString* nX, const CString* nY);
	static type_GetAtCStringLabels p_GetAtCStringLabels;

	typedef void (__thiscall *type_Load)(C2DArray* pThis, const CResRef* res);
	static type_Load p_Load;

	void Construct()
	{
		p_Construct(this);
	}

	void Destruct()
	{
		p_Destruct(this);
	}

	int FindColumnLabel(const char* sLabel) const
	{
		EngineVal<CString> sLabelUppercase { sLabel };
		sLabelUppercase->MakeUpper();

		const auto sSearchingForLabel = reinterpret_cast<const unsigned char*>(sLabelUppercase->m_pchData);

		for (int x = 0; x < this->m_nSizeX; ++x)
		{
			const auto sExistingLabel = reinterpret_cast<const unsigned char*>(this->m_pNamesX->getReference(x)->m_pchData);

			if (_mbscmp(sExistingLabel, sSearchingForLabel) == 0)
			{
				return x;
			}
		}

		return -1;
	}

	int FindRowLabel(const char* sLabel) const
	{
		EngineVal<CString> sLabelUppercase { sLabel };
		sLabelUppercase->MakeUpper();

		const auto sSearchingForLabel = reinterpret_cast<const unsigned char*>(sLabelUppercase->m_pchData);

		for (int y = 0; y < this->m_nSizeY; ++y)
		{
			const auto sExistingLabel = reinterpret_cast<const unsigned char*>(this->m_pNamesY->getReference(y)->m_pchData);

			if (_mbscmp(sExistingLabel, sSearchingForLabel) == 0)
			{
				return y;
			}
		}

		return -1;
	}

	const CString* GetAt(int x, int y) const
	{
		if (x >= 0 && x < this->m_nSizeX && y >= 0 && y < this->m_nSizeY)
		{
			return this->m_pArray->getReference(y * this->m_nSizeX + x);
		}
		return &this->m_default;
	}

	const CString* GetAt(const char* nX, const char* nY) const
	{
		const int nColumnIndex = this->FindColumnLabel(nX);
		if (nColumnIndex == -1) return &this->m_default;

		const int nRowIndex = this->FindRowLabel(nY);
		if (nRowIndex == -1) return &this->m_default;

		return this->GetAt(nColumnIndex, nRowIndex);
	}

	const CString* GetAt(const CString* nX, const CString* nY) const
	{
		return p_GetAtCStringLabels(this, nX, nY);
	}

	void Load(const CResRef* res)
	{
		p_Load(this, res);
	}
};

struct CAIIdList : CResHelper<CResText,1008>
{
	struct vtbl
	{
		void (__fastcall *Destruct)(CAIIdList*);

		vtbl() = delete;
	};

	CString m_fileName;
	CTypedPtrList<CPtrList,CAIId*> m_idList;
	int m_faster;
	VariableArray<CAIId*>* m_pIdArray;
	int m_nArray;

	CAIIdList() = delete;

	typedef void (__thiscall *type_Construct_Overload_Default)(CAIIdList* pThis);
	static type_Construct_Overload_Default p_Construct_Overload_Default;

	typedef void (__thiscall *type_Destruct)(CAIIdList* pThis);
	static type_Destruct p_Destruct;

	typedef void (__thiscall *type_LoadList_Overload_Resref)(CAIIdList* pThis, CResRef id, int faster);
	static type_LoadList_Overload_Resref p_LoadList_Overload_Resref;

	typedef CAIId* (__thiscall *type_Find_Overload_ID)(CAIIdList* pThis, int id);
	static type_Find_Overload_ID p_Find_Overload_ID;

	void Construct()
	{
		p_Construct_Overload_Default(this);
	}

	void Destruct()
	{
		p_Destruct(this);
	}

	void LoadList(CResRef id, int faster)
	{
		p_LoadList_Overload_Resref(this, id, faster);
	}

	CAIId* Find(int id)
	{
		return p_Find_Overload_ID(this, id);
	}

	virtual void virtual_Destruct()
	{
	}
};

struct CAIScriptFile
{
	__int16 m_parseMode;
	int m_lineNumber;
	CAIScript* m_curScript;
	CAIResponseSet* m_curResponseSet;
	CAICondition* m_curCondition;
	CAIResponse* m_curResponse;
	CString m_errors;
	CFile m_file;
	CString source;
	CString m_decompiledText;
	CAIIdList m_actions;
	CAIIdList m_triggers;
	CAIIdList m_objects;

	CAIScriptFile() = delete;

	typedef void (__thiscall *type_Construct)(CAIScriptFile* pThis);
	static type_Construct p_Construct;

	typedef void (__thiscall *type_Destruct)(CAIScriptFile* pThis);
	static type_Destruct p_Destruct;

	typedef void (__thiscall *type_ParseConditionalString)(CAIScriptFile* pThis, CString* data);
	static type_ParseConditionalString p_ParseConditionalString;

	typedef CAIObjectType* (__thiscall *type_ParseObjectType)(CAIScriptFile* pThis, CAIObjectType* result, CString* input);
	static type_ParseObjectType p_ParseObjectType;

	typedef void (__thiscall *type_ParseResponseString)(CAIScriptFile* pThis, CString* data);
	static type_ParseResponseString p_ParseResponseString;

	void Construct()
	{
		p_Construct(this);
	}

	void Destruct()
	{
		p_Destruct(this);
	}

	void ParseConditionalString(CString* data)
	{
		p_ParseConditionalString(this, data);
	}

	CAIObjectType* ParseObjectType(CAIObjectType* result, CString* input)
	{
		return p_ParseObjectType(this, result, input);
	}

	void ParseResponseString(CString* data)
	{
		p_ParseResponseString(this, data);
	}
};

struct CSound : CObject, CResHelper<CResWave,4>
{
	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CSoundImp* pimpl;

	CSound() = delete;

	typedef void (__thiscall *type_Construct)(CSound* pThis);
	static type_Construct p_Construct;

	typedef void (__thiscall *type_Destruct)(CSound* pThis);
	static type_Destruct p_Destruct;

	void Construct()
	{
		p_Construct(this);
	}

	void Destruct()
	{
		p_Destruct(this);
	}
};

struct CWeather
{
	unsigned __int8 m_bOverCast;
	unsigned __int16 m_nLightningFreq;
	unsigned __int16 m_nCurrentWeather;
	unsigned __int16 m_nWeatherLevel;
	unsigned int m_nWeatherEndTime;
	unsigned int m_nWeatherStageEndTime;
	unsigned int m_nWeatherDuration;
	unsigned int m_nLastTimeChecked;
	unsigned __int16 m_nWindLevel;
	unsigned int m_rgbCurrentOverCastColor;
	unsigned int m_nDurationCounter;
	CSnowStorm m_snowStorm;
	CRainStorm m_rainStorm;
	CFog m_fog;
	CSound m_sndRain;
	CSound m_sndWind;
	unsigned __int8 m_bWindOn;
	unsigned __int8 m_bUpgrading;
	unsigned int m_nNextTimeToStartChecking;
	unsigned int m_nWindVolumeLevel;
	unsigned int m_nRainVolumeLevel;
	unsigned __int8 m_bReInitialize;

	CWeather() = delete;
};

struct STR_RES
{
	CString szText;
	CSound cSound;

	STR_RES() = delete;

	void Construct()
	{
		szText.Construct();
		cSound.Construct();
	}

	void Destruct()
	{
		cSound.Destruct();
		szText.Destruct();
	}
};

struct CSoundImp : CObject, CResHelper<CResWave,4>
{
	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CSound* m_pParent;
	int m_bPositionedSound;
	int m_dwBufferSize;
	int m_dwFrequency;
	int m_nBufferFormat;
	int m_nRange;
	int m_nRangeVolume;
	int m_nXCoordinate;
	int m_nYCoordinate;
	int m_nZCoordinate;
	int m_nPan;
	int m_nVolume;
	bool m_bSoundInitialized;
	int m_nChannel;
	int m_nPriority;
	int m_nLooping;
	int m_nPitchVariance;
	int m_nVolumeVariance;
	bool m_b3DPositionning;
	unsigned int m_nSource;
	unsigned int m_nBuffer;
	bool m_bFireForget;
	unsigned __int64 m_nArea;
	int m_dwOverrideFlags;
	bool m_bSoundIsntDucked;

	CSoundImp() = delete;
};

struct CVidBitmap : CVidImage, CResHelper<CResBitmap,1>
{
	__int16 m_nBitCount;
	CString m_szResFileName;

	CVidBitmap() = delete;

	typedef void (__thiscall *type_Construct)(CVidBitmap* pThis);
	static type_Construct p_Construct;

	typedef void (__thiscall *type_Destruct)(CVidBitmap* pThis);
	static type_Destruct p_Destruct;

	typedef int (__thiscall *type_GetPixelColor)(CVidBitmap* pThis, tagRGBQUAD* color, int x, int y);
	static type_GetPixelColor p_GetPixelColor;

	typedef byte (__thiscall *type_GetPixelValueOrZero)(CVidBitmap* pThis, int x, int y);
	static type_GetPixelValueOrZero p_GetPixelValueOrZero;

	typedef void (__thiscall *type_SetResRef)(CVidBitmap* pThis, const CResRef* cNewResRef, int bSetAutoRequest, int bWarningIfMissing);
	static type_SetResRef p_SetResRef;

	void Construct()
	{
		p_Construct(this);
	}

	void Destruct()
	{
		p_Destruct(this);
	}

	int GetPixelColor(tagRGBQUAD* color, int x, int y)
	{
		return p_GetPixelColor(this, color, x, y);
	}

	byte GetPixelValue(int x, int y)
	{
		return p_GetPixelValueOrZero(this, x, y);
	}

	void SetResRef(const CResRef* cNewResRef, int bSetAutoRequest, int bWarningIfMissing)
	{
		p_SetResRef(this, cNewResRef, bSetAutoRequest, bWarningIfMissing);
	}
};

struct CScreenAI : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	CVidBitmap m_bmpScreen;
	C2DArray m_tSplashScreens;
	__int16 m_nSplashScreen;
	int m_nSplashTimer;
	int m_bInteractiveDemoQuit;
	unsigned __int8 m_nBmpDraw;
	Array<CKeyInfo,5> m_pVirtualKeys;
	Array<int,5> m_pVirtualKeysFlags;
	unsigned __int8 m_bCtrlKeyDown;

	CScreenAI() = delete;
};

struct CSearchBitmap
{
	CVidBitmap m_resSearch;
	unsigned __int8* m_pDynamicCost;
	unsigned __int8* m_snapshotDynamicCost;
	const unsigned __int8* m_snapshotTerrainTable;
	CSize m_GridSquareDimensions;
	CGameArea* m_pArea;
	unsigned __int8 m_sourceSide;
	unsigned __int8 m_snapshotPersonalSpace;

	CSearchBitmap() = delete;

	typedef byte (__thiscall *type_GetCost)(CSearchBitmap* pThis, CPoint* point, byte* terrainTable, byte snapshotPersonalSpace, ushort* nTableIndex, int bCheckBump);
	static type_GetCost p_GetCost;

	typedef byte (__thiscall *type_GetLOSCost)(CSearchBitmap* pThis, CPoint* point, byte* terrainTable, short* nTableIndex, byte bVisibilityOutDoor);
	static type_GetLOSCost p_GetLOSCost;

	typedef CPoint* (__thiscall *type_GetNearestOpenSquare)(CSearchBitmap* pThis, CPoint* pResult, CPoint cPoint, byte* terrainTable, byte snapshotPersonalSpace, short facing);
	static type_GetNearestOpenSquare p_GetNearestOpenSquare;

	typedef short (__thiscall *type_GetStructureHeight)(CSearchBitmap* pThis, short nTableIndex);
	static type_GetStructureHeight p_GetStructureHeight;

	byte GetCost(CPoint* point, byte* terrainTable, byte snapshotPersonalSpace, ushort* nTableIndex, int bCheckBump)
	{
		return p_GetCost(this, point, terrainTable, snapshotPersonalSpace, nTableIndex, bCheckBump);
	}

	byte GetLOSCost(CPoint* point, byte* terrainTable, short* nTableIndex, byte bVisibilityOutDoor)
	{
		return p_GetLOSCost(this, point, terrainTable, nTableIndex, bVisibilityOutDoor);
	}

	CPoint* GetNearestOpenSquare(CPoint* pResult, CPoint cPoint, byte* terrainTable, byte snapshotPersonalSpace, short facing)
	{
		return p_GetNearestOpenSquare(this, pResult, cPoint, terrainTable, snapshotPersonalSpace, facing);
	}

	short GetStructureHeight(short nTableIndex)
	{
		return p_GetStructureHeight(this, nTableIndex);
	}

	void Lua_GetNearestOpenSquare(lua_State* L, int x, int y, byte* terrainTable, byte snapshotPersonalSpace, short facing)
	{
		CPoint result;
		GetNearestOpenSquare(&result, CPoint{x, y}, terrainTable, snapshotPersonalSpace, facing);
		lua_pushinteger(L, result.x);
		lua_pushinteger(L, result.y);
	}
};

struct CVidMode
{
	static byte* p_NUM_FADE_FRAMES;
	static ushort* p_SCREENWIDTH;
	static ushort* p_SCREENHEIGHT;
	int m_nPrintFile;
	int m_nPointerNumber;
	unsigned int m_dwCursorRenderFlags;
	unsigned int m_dwRedMask;
	unsigned int m_dwGreenMask;
	unsigned int m_dwBlueMask;
	unsigned __int8 m_bFadeTo;
	unsigned __int8 m_nFade;
	SDL_Window* m_pWindow;
	void* m_glContext;
	CVidBitmap m_circle;
	int nWidth;
	int nHeight;
	bool bRedrawEntireScreen;
	bool bHardwareMouseCursor;
	CVidCell* pPointerVidCell;
	CVidCell* pTooltipVidCell;
	unsigned __int8 m_bPrintScreen;
	unsigned int nTickCount;
	float m_fInputScale;
	unsigned int rgbGlobalTint;
	unsigned __int8 m_nGammaCorrection;
	unsigned __int8 m_nBrightnessCorrection;
	int m_nScreenScrollY;
	int m_nScreenScrollX;
	int m_nMobileOverlayShiftY;
	int nRShift;
	int nGShift;
	int nBShift;
	tagRGBQUAD rgbTint;
	int bPointerEnabled;
	CRect rPointerStorage;
	CRect m_rLockedRect;
	CVidCell* m_lastCursor;
	int m_lastCursorFrame;
	int m_lastCursorSequence;
	int m_lastCursorNumber;
	unsigned int m_lastCursorFlags;
	unsigned int m_lastCursorResId;
	SDL_Cursor* m_hwCursor;
	SDL_Surface* m_hwCursorSurface;
	int nVRamSurfaces;
	CVidBitmap m_rgbMasterBitmap;

	CVidMode() = delete;

	typedef void (*type_FillRect3d)(const CRect* rDest, const CRect* rClip, uint rgbaColor);
	static type_FillRect3d p_FillRect3d;

	typedef uint (__thiscall *type_ApplyBrightnessContrast)(CVidMode* pThis, uint rgb);
	static type_ApplyBrightnessContrast p_ApplyBrightnessContrast;

	typedef void (__thiscall *type_Flip)(CVidMode* pThis, int bRenderCursor);
	static type_Flip p_Flip;

	static void FillRect3d(const CRect* rDest, const CRect* rClip, uint rgbaColor)
	{
		p_FillRect3d(rDest, rClip, rgbaColor);
	}

	uint ApplyBrightnessContrast(uint rgb)
	{
		return p_ApplyBrightnessContrast(this, rgb);
	}

	void Flip(int bRenderCursor)
	{
		p_Flip(this, bRenderCursor);
	}
};

struct CVidCell : CVidImage, CResHelper<CResCell,1000>
{
	struct vtbl
	{
		int (__fastcall *FrameAdvance)(CVidCell*);
		int (__fastcall *Render)(CVidCell*, unsigned int*, int, int, int, const CRect*, unsigned int, const CPoint*);
		int (__fastcall *Render_2)(CVidCell*, int, int, const CRect*, CVidPoly*, int, unsigned int, int);
		void (__fastcall *StoreBackground)(CVidCell*, int, int, const CRect*, CRect*, unsigned __int8);
		int (__fastcall *GetFrame)(CVidCell*);

		vtbl() = delete;
	};

	__int16 m_nCurrentFrame;
	unsigned __int16 m_nCurrentSequence;
	int m_nAnimType;
	int m_bPaletteChanged;
	frameTableEntry_st* m_pFrame;
	unsigned __int8 m_bShadowOn;

	CVidCell() = delete;

	typedef int (__thiscall *type_GetCurrentCenterPoint)(CVidCell* pThis, CPoint* ptReference);
	static type_GetCurrentCenterPoint p_GetCurrentCenterPoint;

	typedef int (__thiscall *type_GetCurrentFrameSize)(CVidCell* pThis, CSize* frameSize);
	static type_GetCurrentFrameSize p_GetCurrentFrameSize;

	int GetCurrentCenterPoint(CPoint* ptReference)
	{
		return p_GetCurrentCenterPoint(this, ptReference);
	}

	int GetCurrentFrameSize(CSize* frameSize)
	{
		return p_GetCurrentFrameSize(this, frameSize);
	}

	virtual int virtual_FrameAdvance()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_Render(unsigned int*, int, int, int, const CRect*, unsigned int, const CPoint*)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_Render_2(int, int, const CRect*, CVidPoly*, int, unsigned int, int)
	{
		return *(int*)nullptr;
	}

	virtual void virtual_StoreBackground(int, int, const CRect*, CRect*, unsigned __int8)
	{
	}

	virtual int virtual_GetFrame()
	{
		return *(int*)nullptr;
	}
};

struct CVidCellFont : CVidCell
{
	struct vtbl : CVidCell::vtbl
	{
		vtbl() = delete;
	};

	CVidCellFont() = delete;
};

struct CPortraitIcon
{
	int icon;
	int frame;
	CVidCell bam;

	CPortraitIcon() = delete;
};

struct CInfButtonSettings
{
	int m_bEnabled;
	int m_bShowIcon;
	int m_bOverrideRender;
	int m_nButtonFrame;
	int m_nButtonSelectedFrame;
	CVidCell m_vcIcon;
	CVidCell m_vcLauncherIcon;
	int m_bSelectable;
	int m_bSelected;
	int m_bHighlighted;
	int m_itemCount;
	int m_itemCharge;
	int m_bGreyOut;

	CInfButtonSettings() = delete;
};

struct CVidFont : CResHelper<CResFont,1034>
{
	CVidCellFont* vidCellFont;
	unsigned int foreground;
	unsigned int tintcolor;
	int pointSize;
	int zoom;

	CVidFont() = delete;

	typedef void (__thiscall *type_Construct)(CVidFont* pThis);
	static type_Construct p_Construct;

	typedef void (__thiscall *type_Destruct)(CVidFont* pThis);
	static type_Destruct p_Destruct;

	typedef int (__thiscall *type_GetStringHeight)(CVidFont* pThis, const CString* text, int w);
	static type_GetStringHeight p_GetStringHeight;

	typedef int (__thiscall *type_GetStringLength)(CVidFont* pThis, const CString* str, int w);
	static type_GetStringLength p_GetStringLength;

	typedef int (__thiscall *type_RenderTextWrap)(CVidFont* pThis, const char* text, int x, int y, int w, int h, CRect* rClip, int halign, int valign, bool shadow, bool backgroundRect);
	static type_RenderTextWrap p_RenderTextWrap;

	typedef void (__thiscall *type_SetResRef)(CVidFont* pThis, const CResRef* cNewResRef, int bSetAutoRequest);
	static type_SetResRef p_SetResRef;

	void Construct()
	{
		p_Construct(this);
	}

	void Destruct()
	{
		p_Destruct(this);
	}

	int GetStringHeight(const CString* text, int w)
	{
		return p_GetStringHeight(this, text, w);
	}

	int GetStringLength(const CString* str, int w)
	{
		return p_GetStringLength(this, str, w);
	}

	int RenderTextWrap(const char* text, int x, int y, int w, int h, CRect* rClip, int halign, int valign, bool shadow, bool backgroundRect)
	{
		return p_RenderTextWrap(this, text, x, y, w, h, rClip, halign, valign, shadow, backgroundRect);
	}

	void SetResRef(const CResRef* cNewResRef, int bSetAutoRequest)
	{
		p_SetResRef(this, cNewResRef, bSetAutoRequest);
	}
};

struct CScreenCreateChar : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	C2DArray m_kitList;
	CImportGame m_importGame;
	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	int m_bCtrlKeyDown;
	int m_bShiftKeyDown;
	int m_bCapsLockKeyOn;
	CScreenCreateCharStep m_nFirstStep;
	CScreenCreateCharStep m_nCurrentStep;
	CScreenCreateCharStep m_nNextStep;
	int m_nGameSprite;
	int m_nExtraProficiencySlots;
	int m_nExtraAbilityPoints;
	int m_nExtraSpells;
	int m_nExtraSkillPoints;
	int m_nBasePickPockets;
	int m_nBaseOpenLocks;
	int m_nBaseDetectTraps;
	int m_nBaseMoveSilently;
	int m_nBaseHideInShadows;
	int m_nBaseDetectIllusion;
	int m_nBaseSetTraps;
	unsigned __int8 m_nMinSTR;
	unsigned __int8 m_nMinDEX;
	unsigned __int8 m_nMinCON;
	unsigned __int8 m_nMinINT;
	unsigned __int8 m_nMinWIS;
	unsigned __int8 m_nMinCHR;
	unsigned __int8 m_nMaxSTR;
	unsigned __int8 m_nMaxDEX;
	unsigned __int8 m_nMaxCON;
	unsigned __int8 m_nMaxINT;
	unsigned __int8 m_nMaxWIS;
	unsigned __int8 m_nMaxCHR;
	unsigned __int8 m_nPreviousMin;
	unsigned __int8 m_nPreviousMax;
	int m_nMaxProficiencySlots;
	__POSITION* m_nCurrentPortrait;
	CStringList* m_pAppearancePortraits;
	CPtrList m_lPopupStack;
	int m_nEngineState;
	int m_nCharacterSlot;
	int m_nTopHatedRace;
	unsigned __int8 m_nPickRange;
	unsigned __int8 m_nMemorySTR;
	unsigned __int8 m_nMemorySTRExtra;
	unsigned __int8 m_nMemoryDEX;
	unsigned __int8 m_nMemoryCON;
	unsigned __int8 m_nMemoryINT;
	unsigned __int8 m_nMemoryWIS;
	unsigned __int8 m_nMemoryCHR;
	int m_nMemoryExtra;
	int m_nPortraitSmallIndex;
	int m_nPortraitMediumIndex;
	CStringList* m_pPortraits;
	int m_nCustomSoundSetIndex;
	int m_nCustomSoundIndex;
	int m_nCharacterIndex;
	int m_nPrerollTopIndex;
	CStringList* m_pCharacters;
	int m_bImported;
	CStringList* m_pSounds;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontStnSml;
	CVidFont m_preLoadFontTool;
	unsigned __int8 m_nCurrentSpellLevel;
	int m_nExtraMageSpells;
	CCreatureFileHeader* m_pOldBaseStats;
	CDerivedStats* m_pOldDerivedStats;
	int m_nOldConHPBonus;
	unsigned __int8 m_nCurrentSpellLevelChoice;
	unsigned __int8 m_nCurrentSpellLevelChoiceMax;
	unsigned __int16 m_nImportedCharHPs;
	unsigned __int16 m_nImportedCharConBonus;
	unsigned __int8 m_nImportedDualClass;
	unsigned int m_nImportedDualKit;
	int m_nImportedDualReactivated;
	unsigned __int8 m_byImportedCharVersion;
	__int16 m_nSelectedSpecialistSpells;
	__int16 m_nMemorizedSpecialistSpells;
	int m_nTotalKits;
	unsigned __int16 m_nHatedRaces;
	importStateType m_importState;
	unsigned int m_strDefaultHelpString;
	unsigned __int8 m_bUpdatedHelp;
	unsigned int m_strCurrentHelpString;
	int m_bGaveExtraXP;
	int m_nExtraXP;
	CString m_sImportCharName;
	int m_nErrorState;
	unsigned int m_strErrorText;
	int m_nNumErrorButtons;
	Array<unsigned int,3> m_strErrorButtonText;
	Array<int,9> m_OldMageSpells;
	Array<int,7> m_OldPriestSpells;
	CTypedPtrArray<CPtrArray,__int8> m_aBaseProficiencySlots;
	CCreatureFileHeader* m_pTempBaseStats;
	CDerivedStats* m_pTempDerivedStats;
	Array<int,7> m_storedSkillPoints;
	int m_bAddInactiveAbilities;
	CStringList* m_szCharInfoStorage;
	int m_nSpellcasterLevel;
	int m_nNumLevelUpAbilities;
	unsigned __int8 m_nCurrentAbilityLevelChoice;
	int m_bFinishedAbilitySelection;
	CGameAbilityList* m_lstLevelUpAbilitiesList;
	Array<unsigned __int8,24> m_lstSelectedAbility;
	unsigned __int8 m_nSelectedAbilityInd;
	int m_nDualClass;
	int m_nSpecialization;

	CScreenCreateChar() = delete;
};

struct CScreenCreateParty : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,5> m_pVirtualKeys;
	int m_bCtrlKeyDown;
	Array<int,5> m_pVirtualKeysFlags;
	int m_nEngineState;
	int m_firstCall;
	CVidFont m_preloadFontStnSml;
	int m_nCharacterSlot;

	CScreenCreateParty() = delete;
};

struct CScreenDLC : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	int m_bExitProgram;
	CPtrList m_lPopupStack;
	unsigned int m_dwErrorTextId;
	unsigned int m_dwErrorState;
	int m_nNumErrorButtons;
	Array<unsigned int,3> m_strErrorButtonText;
	CTypedPtrList<CPtrList,CGameOptions*> m_lOptionsStack;
	int m_bSpriteMirror;
	unsigned __int8 m_bCtrlKeyDown;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontStnSml;
	int m_nNumDLC;
	int m_nCurrentDLC;
	int m_nDlcState;

	CScreenDLC() = delete;
};

struct CScreenLoad : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,5> m_pVirtualKeys;
	Array<int,5> m_pVirtualKeysFlags;
	unsigned __int8 m_bCtrlKeyDown;
	int m_nTopGameSlot;
	int m_nNumGameSlots;
	int m_nEngineState;
	CTypedPtrArray<CPtrArray,CSaveGameSlot*> m_aGameSlots;
	int m_nCurrentGameSlot;
	unsigned int m_strErrorText;
	Array<unsigned int,3> m_strErrorButtonText;
	int m_nNumErrorButtons;
	CPtrList m_lPopupStack;
	int m_nMaxSlotNumber;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontStnSml;
	int m_bHideSoA;
	int m_bHideToB;

	CScreenLoad() = delete;
};

struct CScreenMap : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	static CScreenMap::vtbl* VFTable;
	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	CPtrList m_lPopupStack;
	__int16 m_nLastPicked;
	int m_nErrorState;
	unsigned int m_strErrorText;
	int m_nNumErrorButtons;
	Array<unsigned int,3> m_strErrorButtonText;
	unsigned __int8 m_bSelectWorldOnUp;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontTool;
	CVidFont m_preLoadFontStnSml;
	unsigned int m_noteStrref;
	int m_bShiftKeyDown;
	int m_bCapsLockKeyOn;
	unsigned __int8 m_bCtrlKeyDown;
	int m_nClairvoyanceCaster;
	int m_nClairvoyanceDuration;
	unsigned __int8 m_bClairvoyanceCastInBlack;
	int m_nScrollState;
	unsigned int m_nTimeLButtonHeld;
	CRect m_HoldArea;
	bool m_bDisplayExploredMap;
	CVidMosaic m_vmMap;
	unsigned int m_mapTint;
	CGameArea* m_pArea;
	CRect m_rViewPort;
	Array<MAP_CHAR_POSITIONS,6> m_charPositions;
	unsigned __int16 m_nCharInArea;
	int m_nCharactersChanged;
	unsigned int m_nUserNoteId;
	CRect m_rMap;

	CScreenMap() = delete;

	void Override_CenterViewPort(CPoint* ptPoint);
	void Override_OnLButtonDblClk(CPoint cPoint);
};

struct CScreenMultiPlayer : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	int m_bCtrlKeyDown;
	int m_bShiftKeyDown;
	int m_bCapsLockKeyOn;
	CPtrList m_lPopupStack;
	int m_nModifiedCharacterSlot;
	int m_nEngineState;
	int m_nChatMessageCount;
	int m_nPermissionsChatMessageCount;
	int m_nKickPlayerSlot;
	int m_nCharacterSlot;
	unsigned __int8 m_bMultiplayerStartup;
	int m_bLastLockAllowInput;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontStnSml;
	CVidFont m_preLoadFontTool;
	unsigned __int8 m_bSentGameDemand;
	Array<CString,6> m_playerNames;
	Array<CString,6> m_characterNames;
	Array<CString,6> m_characterPortrait;

	CScreenMultiPlayer() = delete;
};

struct CScreenOptions : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	int m_bExitProgram;
	CPtrList m_lPopupStack;
	unsigned int m_dwErrorTextId;
	unsigned int m_dwErrorState;
	int m_nNumErrorButtons;
	Array<unsigned int,3> m_strErrorButtonText;
	CTypedPtrList<CPtrList,CGameOptions*> m_lOptionsStack;
	int m_bSpriteMirror;
	unsigned __int8 m_bCtrlKeyDown;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontStnSml;
	unsigned __int8 m_bFullScreenOptions;
	unsigned __int8 m_bReQuietSound;
	int m_nTopKeymap;
	int m_nSelectedKeymap;
	int m_nNumKeymapEntries;
	int m_nKeymapEditIndex;
	char* m_cKeymapEditSection;
	char* m_cKeymapEditConflictSection;
	char* m_cKeymapEditConflictKey;
	int m_nKeymapEditConflictIndex;
	char m_cKeymapEditConflictValue;
	int m_bPauseState;
	int m_nEngineState;

	CScreenOptions() = delete;
};

struct CScreenSave : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	int m_bQuitGameSave;
	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	int m_bShiftKeyDown;
	int m_bCapsLockKeyOn;
	int m_nTopGameSlot;
	int m_nNumGameSlots;
	int m_nEngineState;
	CTypedPtrArray<CPtrArray,CSaveGameSlot*> m_aGameSlots;
	CPtrList m_lPopupStack;
	unsigned int m_strErrorText;
	Array<unsigned int,3> m_strErrorButtonText;
	int m_nNumErrorButtons;
	int m_nCurrentGameSlot;
	int m_nMaxSlotNumber;
	unsigned __int8 m_bCtrlKeyDown;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontStnSml;
	int m_bPauseState;

	CScreenSave() = delete;
};

struct CScreenStart : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	int m_bStartMusic;
	int m_bExitProgram;
	Array<CKeyInfo,5> m_pVirtualKeys;
	int m_bCtrlKeyDown;
	Array<int,5> m_pVirtualKeysFlags;
	unsigned __int8 m_bMovieOn;
	int m_nEngineState;
	int m_firstCall;
	CPtrList m_lPopupStack;
	int m_nErrorState;
	unsigned int m_strErrorText;
	int m_nNumErrorButtons;
	Array<unsigned int,4> m_strErrorButtonText;
	int m_bPlayEndCredits;
	int m_bSplashScreens;
	int m_bNeedCDCheck;
	int m_nCurrentDLC;
	int m_nNumDLC;
	int m_nLastImageUpdate;
	int m_nDlcState;
	CVidFont m_preloadFontStnSml;

	CScreenStart() = delete;
};

struct CCacheStatus
{
	int m_nDrawnBars;
	int m_nScreensDrawn;
	int m_bDemandedResources;
	int m_bTravelScreen;
	int m_nProgressBarCaption;
	int m_nParchmentCaption;
	unsigned int m_dwLastUpdateTickCount;
	int m_nTimeToNewHint;
	int m_nCurrentHint;
	int m_nCurrentHintRef;
	int m_bWaiting;
	CVidFont m_vidFont;
	CVidFont m_initialsFont;
	CVidFont m_parchmentFont;
	CVidMosaic m_titleBar;
	CVidCell m_skullAnimating;
	CVidCell m_progressBar;
	int m_nAnimationFrame;
	int m_nAnimationDirection;
	int m_bActivateEngine;

	CCacheStatus() = delete;
};

struct CInfToolTip : CVidCell
{
	struct vtbl : CVidCell::vtbl
	{
		vtbl() = delete;
	};

	CString m_sText;
	CRect m_rSource;
	int m_bUseSourceRect;
	CVidFont m_textFont;
	CSound m_openSnd;

	CInfToolTip() = delete;
};

struct CInfCursor
{
	int bVisible;
	CVidCell vcCursors;
	CVidCell vcArrow;
	CVidCell vcCustom;
	CInfToolTip vcToolTip;
	unsigned int nAnimationCounter;
	int nAnimationSpeed;
	int nCurrentCursor;
	int nDirection;
	int nState;
	unsigned __int8 bAnimatingCustom;

	CInfCursor() = delete;

	typedef void (__thiscall *type_SetCursor)(CInfCursor* pThis, int nNewCursor, byte bForce, int nPointerNumber);
	static type_SetCursor p_SetCursor;

	void SetCursor(int nNewCursor, byte bForce, int nPointerNumber)
	{
		p_SetCursor(this, nNewCursor, bForce, nPointerNumber);
	}
};

struct CGameFile : CResHelper<CResGame,1013>
{
	CGameFile() = delete;
};

struct CGameDialogReply
{
	unsigned int m_flags;
	unsigned int m_replyText;
	unsigned int m_journalEntry;
	CAICondition m_condition;
	CAIResponse m_response;
	CResRef m_nextDialog;
	unsigned int m_nextEntryIndex;
	__POSITION* m_displayPosition;
	int m_removeIfPicked;
	unsigned __int8 m_displayListId;
	CString m_conditionString;
	int m_needToParseCondition;
	CString m_responseString;
	int m_needToParseResponse;
	int m_bracketedActions;

	CGameDialogReply() = delete;
};

struct CAbilityData
{
	CResRef m_icon;
	unsigned int m_name;
	CString m_effect;
	int m_nMinLevel;
	int m_nMaxLevel;
	int m_nNumAllowed;
	CString m_sPrereq;
	CString m_sExcludedBy;
	CString m_sAlignmentRestriction;

	CAbilityData() = delete;
};

struct CAreaFileHeader
{
	CResRef m_areaName;
	unsigned int m_lastSaved;
	unsigned int m_flags;
	CResRef m_areaEdgeNorth;
	unsigned int m_flagsEdgeNorth;
	CResRef m_areaEdgeEast;
	unsigned int m_flagsEdgeEast;
	CResRef m_areaEdgeSouth;
	unsigned int m_flagsEdgeSouth;
	CResRef m_areaEdgeWest;
	unsigned int m_flagsEdgeWest;
	unsigned __int16 m_areaType;
	unsigned __int16 m_rainProbability;
	unsigned __int16 m_snowProbability;
	unsigned __int16 m_fogProbability;
	unsigned __int16 m_lightningProbability;
	unsigned __int8 m_waterAlpha;
	unsigned __int8 m_unused;

	CAreaFileHeader() = delete;
};

struct CAreaFileProjectileObject
{
	CResRef m_resref;
	unsigned int m_effectListOffset;
	unsigned __int16 m_effectListCount;
	unsigned __int16 m_projectileID;
	__int16 m_nDelayCount;
	__int16 m_nRepetitionCount;
	unsigned __int16 m_posX;
	unsigned __int16 m_posY;
	unsigned __int16 m_posZ;
	unsigned __int8 m_targetType;
	__int8 m_portraitNum;

	CAreaFileProjectileObject() = delete;
};

struct CAreaFileStaticObject
{
	LCharString<32> m_scriptName;
	unsigned __int16 m_posX;
	unsigned __int16 m_posY;
	unsigned int m_timeOfDayVisible;
	CResRef m_resref;
	unsigned int m_nSequence;
	unsigned int m_dwFlags;
	__int16 m_height;
	unsigned __int16 m_translucency;
	unsigned __int16 m_startFrameRange;
	unsigned __int8 m_probability;
	unsigned __int8 m_period;
	CResRef m_paletteResref;
	unsigned __int16 m_sizeX;
	unsigned __int16 m_sizeY;

	CAreaFileStaticObject() = delete;
};

struct CCriticalEntry
{
	CResRef m_res;
	int m_hitOrMiss;
	int m_slot;
	int m_attackType;
	int m_itemType;
	int m_bonus;

	CCriticalEntry() = delete;
};

struct CImmunitiesItemEquip
{
	CResRef m_res;
	unsigned int m_error;
	CGameEffect* m_pEffect;

	CImmunitiesItemEquip() = delete;
};

struct CImmunitySpell
{
	CResRef m_res;
	unsigned int m_error;
	int m_item;

	CImmunitySpell() = delete;
};

struct CMoveListEntry
{
	int m_nSpiteIndex;
	CResRef m_rAreaRes;
	CPoint m_ptDest;
	CPoint m_ptSource;
	unsigned __int8 m_nFacing;
	int m_nDelay;

	CMoveListEntry() = delete;
};

struct CCreatureFileKnownSpell
{
	CResRef m_knownSpellId;
	unsigned __int16 m_spellLevel;
	unsigned __int16 m_magicType;

	CCreatureFileKnownSpell() = delete;
};

struct CGameStatsRes : CObject
{
	struct vtbl : CObject::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_cResRef;
	__int16 m_nTimesUsed;

	CGameStatsRes() = delete;
};

struct WED_LayerHeader_st
{
	unsigned __int16 nTilesAcross;
	unsigned __int16 nTilesDown;
	CResRef rrTileSet;
	unsigned __int16 nNumUniqueTiles;
	unsigned __int16 nLayerFlags;
	unsigned int nOffsetToTileData;
	unsigned int nOffsetToTileList;

	WED_LayerHeader_st() = delete;
};

struct UI_PanelHeader_st
{
	unsigned int nPanelID;
	unsigned __int16 x;
	unsigned __int16 y;
	unsigned __int16 nWidth;
	unsigned __int16 nHeight;
	unsigned __int16 nType;
	unsigned __int16 nControls;
	CResRef refMosaic;
	unsigned __int16 nFirstControl;
	unsigned __int16 wFlags;

	UI_PanelHeader_st() = delete;
};

struct Spell_ability_st
{
	unsigned __int16 type;
	unsigned __int16 quickSlotType;
	CResRef quickSlotIcon;
	unsigned __int8 actionType;
	unsigned __int8 actionCount;
	unsigned __int16 range;
	unsigned __int16 minCasterLevel;
	unsigned __int16 speedFactor;
	unsigned __int16 timesPerDay;
	unsigned __int16 damageDice;
	unsigned __int16 damageDiceCount;
	unsigned __int16 damageDiceBonus;
	unsigned __int16 damageType;
	unsigned __int16 effectCount;
	unsigned __int16 startingEffect;
	unsigned __int16 maxUsageCount;
	unsigned __int16 usageFlags;
	unsigned __int16 missileType;

	Spell_ability_st() = delete;
};

#pragma pack(push, 1)
struct Spell_Header_st
{
	unsigned int nFileType;
	unsigned int nFileVersion;
	unsigned int genericName;
	unsigned int identifiedName;
	CResRef usedUpItemID;
	unsigned int itemFlags;
	unsigned __int16 itemType;
	unsigned int notUsableBy;
	unsigned __int16 castingAnimationType;
	unsigned __int8 minLevelRequired;
	unsigned __int8 school;
	unsigned __int8 minSTRRequired;
	unsigned __int8 secondaryType;
	unsigned __int8 minSTRBonusRequired;
	unsigned __int8 notUsableBy2a;
	unsigned __int8 minINTRequired;
	unsigned __int8 notUsableBy2b;
	unsigned __int8 minDEXRequired;
	unsigned __int8 notUsableBy2c;
	unsigned __int8 minWISRequired;
	unsigned __int8 notUsableBy2d;
	unsigned __int16 minCONRequired;
	unsigned __int16 minCHRRequired;
	unsigned int spellLevel;
	unsigned __int16 maxStackable;
	CResRef itemIcon;
	unsigned __int16 loreValue;
	CResRef groundIcon;
	unsigned int baseWeight;
	unsigned int genericDescription;
	unsigned int identifiedDescription;
	CResRef descriptionPicture;
	unsigned int attributes;
	unsigned int abilityOffset;
	unsigned __int16 abilityCount;
	unsigned int effectsOffset;
	unsigned __int16 castingStartingEffect;
	unsigned __int16 castingEffectCount;

	Spell_Header_st() = delete;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct Item_effect_st
{
	unsigned __int16 effectID;
	unsigned __int8 targetType;
	unsigned __int8 spellLevel;
	int effectAmount;
	unsigned int dwFlags;
	unsigned __int16 durationType;
	unsigned int duration;
	unsigned __int8 probabilityUpper;
	unsigned __int8 probabilityLower;
	CResRef res;
	unsigned int numDice;
	unsigned int diceSize;
	unsigned int savingThrow;
	int saveMod;
	unsigned int special;

	Item_effect_st() = delete;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct Item_ability_st
{
	unsigned __int16 type;
	unsigned __int8 quickSlotType;
	unsigned __int8 largeDamageDice;
	CResRef quickSlotIcon;
	unsigned __int8 actionType;
	unsigned __int8 actionCount;
	unsigned __int16 range;
	unsigned __int8 launcherType;
	unsigned __int8 largeDamageDiceCount;
	unsigned __int8 speedFactor;
	unsigned __int8 largeDamageDiceBonus;
	__int16 thac0Bonus;
	unsigned __int8 damageDice;
	unsigned __int8 school;
	unsigned __int8 damageDiceCount;
	unsigned __int8 secondaryType;
	__int16 damageDiceBonus;
	unsigned __int16 damageType;
	unsigned __int16 effectCount;
	unsigned __int16 startingEffect;
	unsigned __int16 maxUsageCount;
	unsigned __int16 usageFlags;
	unsigned int abilityFlags;
	unsigned __int16 missileType;
	Array<unsigned __int16,6> attackProbability;

	Item_ability_st() = delete;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct Item_Header_st
{
	unsigned int nFileType;
	unsigned int nFileVersion;
	unsigned int genericName;
	unsigned int identifiedName;
	CResRef usedUpItemID;
	unsigned int itemFlags;
	unsigned __int16 itemType;
	unsigned int notUsableBy;
	LCharString<2> animationType;
	unsigned __int16 minLevelRequired;
	unsigned __int16 minSTRRequired;
	unsigned __int8 minSTRBonusRequired;
	unsigned __int8 notUsableBy2a;
	unsigned __int8 minINTRequired;
	unsigned __int8 notUsableBy2b;
	unsigned __int8 minDEXRequired;
	unsigned __int8 notUsableBy2c;
	unsigned __int8 minWISRequired;
	unsigned __int8 notUsableBy2d;
	unsigned __int8 minCONRequired;
	unsigned __int8 proficiencyType;
	unsigned __int16 minCHRRequired;
	unsigned int baseValue;
	unsigned __int16 maxStackable;
	CResRef itemIcon;
	unsigned __int16 loreValue;
	CResRef groundIcon;
	unsigned int baseWeight;
	unsigned int genericDescription;
	unsigned int identifiedDescription;
	CResRef descriptionPicture;
	unsigned int attributes;
	unsigned int abilityOffset;
	unsigned __int16 abilityCount;
	unsigned int effectsOffset;
	unsigned __int16 equipedStartingEffect;
	unsigned __int16 equipedEffectCount;

	Item_Header_st() = delete;
};
#pragma pack(pop)

struct CWorldMapLinks
{
	unsigned int m_nArea;
	LCharString<32> m_entryPoint;
	unsigned int m_nDistanceScale;
	unsigned int m_dwLinkFlags;
	CResRef m_resRandomEncounterArea0;
	CResRef m_resRandomEncounterArea1;
	CResRef m_resRandomEncounterArea2;
	CResRef m_resRandomEncounterArea3;
	CResRef m_resRandomEncounterArea4;
	unsigned int m_nEncounterProbability;
	Array<unsigned int,32> nUnused;

	CWorldMapLinks() = delete;
};

struct CWorldMapData
{
	CResRef m_resMosaic;
	unsigned int m_nWidth;
	unsigned int m_nHeight;
	unsigned int m_nMapID;
	unsigned int m_strTitle;
	unsigned int m_nStartCenteredOnX;
	unsigned int m_nStartCenteredOnY;
	unsigned int m_nAreas;
	unsigned int m_nAreasOffset;
	unsigned int m_nOffsetToLinks;
	unsigned int m_nLinks;
	CResRef m_resAreaIcons;
	unsigned int m_dwFlags;
	Array<unsigned int,31> nUnused;

	CWorldMapData() = delete;
};

struct CWorldMapArea
{
	CResRef m_resCurrentArea;
	CResRef m_resOriginalArea;
	LCharString<32> m_strName;
	unsigned int m_dwFlags;
	unsigned int m_sequence;
	unsigned int m_mapLocationX;
	unsigned int m_mapLocationY;
	unsigned int m_strLabel;
	unsigned int m_strAreaName;
	CResRef m_resAreaLoadMosaic;
	unsigned int m_nNorthEdgeStartingLink;
	unsigned int m_nNorthEdgeCount;
	unsigned int m_nWestEdgeStartingLink;
	unsigned int m_nWestEdgeCount;
	unsigned int m_nSouthEdgeStartingLink;
	unsigned int m_nSouthEdgeCount;
	unsigned int m_nEastEdgeStartingLink;
	unsigned int m_nEastEdgeCount;
	Array<unsigned int,32> nUnused;

	CWorldMapArea() = delete;
};

struct CWorldMap
{
	CResRef m_cResRef;
	CWorldMapHeader m_cHeader;
	CWorldMapData* m_pData;
	CWorldMapArea** m_ppAreas;
	CWorldMapLinks** m_ppLinks;

	CWorldMap() = delete;
};

struct CVVCHashEntry
{
	CResRef m_name;
	unsigned __int16 m_priority;
	unsigned int m_renderType;
	unsigned int m_renderMask;

	CVVCHashEntry() = delete;
};

struct CVEFVidCellBase
{
	CResRef m_cVidCellRef;
	CResRef m_cShadowVidCellRef;
	unsigned int m_bltFlags;
	unsigned int m_bltInfo;
	unsigned int m_bltFlagsExtra;
	unsigned int m_bltInfoExtra;
	CPoint m_offset;
	unsigned int m_offsetFlags;
	int m_animationSpeed;
	int m_numDirections;
	int m_direction;
	unsigned int m_directionFlags;
	CResRef m_cNewPaletteRef;
	int m_height;
	CPoint m_glowSize;
	unsigned int m_glowIntensity;
	int m_nDuration;
	CResRef m_cVVCResRes;
	int m_nStartSequence;
	int m_nLoopSequence;
	int m_nCurrentSequence;
	unsigned int m_sequenceFlags;
	CResRef m_cStartSoundRef;
	CResRef m_cLoopSoundRef;
	CResRef m_cAlphaBamRef;
	int m_nEndSequence;
	CResRef m_cEndSoundRef;
	Array<unsigned int,84> m_extra;

	CVEFVidCellBase() = delete;
};

struct CVEFEvent
{
	int m_nTimeFrame;
	unsigned int m_dwFlags;
	int m_nRepeatRate;
	unsigned int m_nResType;
	CResRef m_res;
	unsigned int m_specialFlags;
	Array<unsigned int,49> m_pad;

	CVEFEvent() = delete;
};

struct CTiledObject
{
	int m_nWedIndex;
	CResWED* m_pResWed;
	unsigned __int16 m_wAIState;
	unsigned __int16 m_wRenderState;
	__POSITION* m_posAreaList;
	CResRef m_resId;

	CTiledObject() = delete;
};

struct CStoreFileSpell
{
	CResRef m_spell;
	unsigned int m_cost;

	CStoreFileSpell() = delete;
};

struct CStoreFileItem
{
	CResRef m_itemId;
	unsigned __int16 m_wear;
	Array<unsigned __int16,3> m_usageCount;
	unsigned int m_dynamicFlags;
	unsigned int m_nInStock;
	unsigned int m_nStoreFlags;

	CStoreFileItem() = delete;
};

struct CStoreFileHeader
{
	unsigned int m_nStoreType;
	unsigned int m_strName;
	unsigned int m_nStoreFlags;
	unsigned int m_nBuyMarkUp;
	unsigned int m_nSellMarkDown;
	unsigned int m_nAdditionalMarkDown;
	unsigned __int16 m_nStealDifficulty;
	unsigned __int16 m_nMaxItems;
	CResRef m_script;
	unsigned int m_nbuyTypesOffset;
	unsigned int m_nbuyTypesCount;
	unsigned int m_nInventoryOffset;
	unsigned int m_nInventoryCount;
	unsigned int m_nLore;
	unsigned int m_nIdentifyCost;
	CResRef m_resRumor;
	unsigned int m_drinkOffset;
	unsigned int m_drinkCount;
	CResRef m_resDonation;
	unsigned int m_nInnFlags;
	unsigned int m_nRoomCostPeasant;
	unsigned int m_nRoomCostMerchant;
	unsigned int m_nRoomCostNoble;
	unsigned int m_nRoomCostRoyal;
	unsigned int m_spellOffset;
	unsigned int m_spellCount;
	unsigned int m_rouletMaxBet;
	unsigned int m_crapsMaxBet;
	unsigned int m_wheelMaxBet;
	unsigned int m_rouletWinChance;
	unsigned int m_crapsWinChance;
	unsigned int m_wheelWinChance;
	unsigned int m_rouletWinAmount;
	unsigned int m_crapsWinAmount;
	unsigned int m_wheelWinAmount;

	CStoreFileHeader() = delete;
};

struct CStoreFileDrinks
{
	CResRef m_icon;
	unsigned int m_strName;
	unsigned int m_nCost;
	unsigned int m_nRumorChance;

	CStoreFileDrinks() = delete;
};

struct CStore
{
	CResRef m_resRef;
	CStoreFileHeader m_header;
	CTypedPtrList<CPtrList,CStoreFileItem*> m_lInventory;
	unsigned int* m_pBuyTypes;
	unsigned int m_nBuyTypes;
	CStoreFileDrinks* m_pDrinks;
	unsigned int m_nDrinks;
	CStoreFileSpell* m_pSpells;
	unsigned int m_nSpells;
	LCharString<8> m_pVersion;
	int m_bLocalCopy;

	CStore() = delete;
};

struct CSpell : CResHelper<CResSpell,1006>
{
	CSpell() = delete;

	typedef void (__thiscall *type_Construct)(CSpell* pThis, CResRef res);
	static type_Construct p_Construct;

	void Construct(CResRef res)
	{
		p_Construct(this, res);
	}
};

struct CSequenceSound
{
	CResRef m_sound;
	int m_offset;

	CSequenceSound() = delete;
};

struct CScreenWorldMap : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	unsigned __int8 m_bCtrlKeyDown;
	unsigned __int8 m_bShiftKeyDown;
	int m_bCapsLockKeyOn;
	CPtrList m_lPopupStack;
	CSize m_mapSize;
	int m_nEngineState;
	CPoint m_ptMapView;
	CVidMosaic m_vmMap;
	CVidCell m_vcAreas;
	CVidCell m_vcMarker;
	CVidFont m_vfLabel;
	Array<tagRGBQUAD,256> m_aPalette;
	unsigned int m_wAreaForeground;
	unsigned int m_nHighlightArea;
	unsigned int m_nSelectedArea;
	int m_bSelectedReachable;
	int m_bOverSelectedArea;
	CPoint m_ptMapStartMousePos;
	CPoint m_ptMapStartView;
	int m_bMapDragging;
	CGameArea* m_pCurrentArea;
	int m_nLeaderSprite;
	CList<unsigned long,unsigned long*>* m_pPath;
	int m_nLeavingEdge;
	unsigned int m_nCurrentLink;
	CResRef m_cResCurrentArea;
	CArray<CRect,CRect*> m_aAreaRect;
	CArray<CRect,CRect*> m_aAreaMarker;
	CUIControlTextDisplay* m_pChatDisplay;
	int m_nChatMessageCount;
	unsigned __int8 m_bInControl;
	unsigned __int8 m_bClickedArea;
	int m_nCurrentSong;
	unsigned int m_nToolTip;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontTool;
	unsigned __int8 m_nScrollState;
	CResRef m_rForceRandomEncounter;
	CString m_sForcedEncounterEntry;
	int m_bFontDropShadow;

	CScreenWorldMap() = delete;
};

struct CScreenWorld : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	int m_nStupidMovieWait;
	int m_bProtagonistInStartArea;
	int m_nProtagonistMoveMax;
	int m_bWaitToRender;
	SDL_Event flickEvent;
	int m_bIgnoreDisplayTextTop;
	int nCounter;
	int m_boredCount;
	int m_bored;
	int m_playerShutdown;
	int m_bShiftKeyDown;
	int m_bMenuKeyDown;
	int m_bCtrlKeyDown;
	int m_bCapsLockKeyOn;
	unsigned __int8 m_bPaused;
	unsigned __int8 m_bHardPaused;
	unsigned __int8 m_bHostOnlyPaused;
	unsigned __int8 m_bVisualPaused;
	unsigned __int8 m_bFirstRender;
	int m_bPausedBeforePickParty;
	int m_bCheatKeys;
	int m_bMButtonDown;
	int m_bMButtonDragged;
	int m_bSetStartViewCenter;
	CPoint m_ptStartViewCenter;
	__int16 m_sequence;
	unsigned __int8 m_facing;
	unsigned __int8 m_bloodLevel;
	unsigned __int16 m_castingGlow;
	unsigned __int8 m_hitEffect;
	__int16 m_renderText;
	int m_newText;
	CVidFont m_vidFont;
	CVidFont m_vidFont2;
	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	CGameDialogSprite m_internalLoadedDialog;
	CGameDialogSprite* m_pCurrentDialog;
	CPoint m_dialogStartPos;
	CResRef m_dialogStartArea;
	int m_dialogPausing;
	CRect m_newViewSize;
	int m_bForceViewSize;
	unsigned __int8 m_waitingOnResize;
	unsigned __int8 m_storeText;
	CString m_consoleText;
	int m_nTopContainerRow;
	int m_nTopGroupRow;
	unsigned __int8 m_bForceDitherToggledOn;
	CWeather m_WeatherController;
	int m_scrollLockId;
	__int16 m_nResponseMarker;
	int m_bBlockStepDialog;
	int m_interactionIndex;
	int m_interactionTarget;
	CString m_interactionString;
	int m_interactionCounter;
	int m_interactionForce;
	int m_interactionTime;
	int m_lastInteractionIndex;
	unsigned __int8 m_bSetNightOnActivate;
	unsigned __int8 m_bSetDayOnActivate;
	int m_ambianceForce;
	unsigned int m_deltaTime;
	int m_nChatMessageCount;
	CResRef m_movie;
	unsigned __int8 m_bInControlOfDialog;
	unsigned __int8 m_bInControlOfStore;
	int m_bGameOverPanel;
	CResRef m_movieDelay;
	int m_autoPauseId;
	unsigned int m_autoPauseRef;
	unsigned int m_autoPauseColor;
	unsigned int m_autoPauseName;
	int m_nStoreChatMessageCount;
	int m_nPickPartyRemoveCharacterId;
	Array<int,10> m_aPickPartyCharacter;
	int m_nPickPartyNumCharacters;
	unsigned int m_strErrorText;
	Array<unsigned int,3> m_strErrorButtonText;
	unsigned int m_nDialogPanelOnStartDialog;
	unsigned __int8 m_bDialogPressedAButton;
	unsigned __int8 m_bEndMajorEventListenToJoin;
	unsigned __int8 m_bEndMajorEventPauseStatus;
	unsigned __int8 m_bChapterTransitionPending;
	int m_nChapterTransition;
	CResRef m_szChapterTransitionResRef;
	unsigned __int8 m_bTextScreenTransitionPending;
	CResRef m_szTextScreenTransitionResRef;
	unsigned __int8 m_bMoviePending;
	CResRef m_szMovieResRef;
	unsigned __int8 m_bPendingMapWorld;
	int m_idPendingMapWorldController;
	__int16 m_nPendingMapWorldDirection;
	unsigned __int8 m_bRestPending;
	unsigned __int8 m_bRestRenting;
	unsigned __int8 m_bRestMovie;
	int m_nRestHP;
	int m_nRestGP;
	int m_nBattleCryTimeOut;
	CTypedPtrList<CPtrList,CDeathSound*> m_deathSoundList;
	int m_nPartySizeCheckStartDelay;
	unsigned __int8 m_bPlayEndCredits;
	unsigned __int8 m_bPendingReformParty;
	unsigned __int8 m_bLeaveAreaLuaPanicPending;
	unsigned int m_ulLeaveAreaLuaPanicTimer;
	CPoint m_ptLeaveAreaLuaPanicLocation;
	__int16 m_nLeaveAreaLuaPanicDirection;
	CString m_sLeaveAreaLuaPanicAreaName;
	CString m_sLeaveAreaLuaPanicParchment;
	unsigned int m_dwPausedTickCount;
	unsigned int m_dwLastDialogTickCount;
	int m_lastAmbiance;
	int m_comingOutOfDialog;
	unsigned __int8 m_nAutoHideInterface;
	unsigned __int8 m_nAutoUnhideInterface;
	CRect m_rCurrViewPort;
	int m_bLeftPanel;
	int m_bRightPanel;
	unsigned __int8 m_bCheckRestrict;
	CTypedPtrList<CPtrList,long> m_otherTalkers;
	int m_nInteractionBlockCnt;
	int m_bInteractionBlock;
	int m_nStateOverride;
	int m_nStateOverrideCnt;
	int m_nBlackOutCountDown;
	int m_nCutSceneDeadZoneCountDown;
	int m_nContainerOutline;
	int m_tutorialWaitTimer;
	int m_bPausedBeforeStore;
	int m_nPauseMessageUpdate;
	unsigned int m_deathStrRef;
	int m_bHighlightEnabled;
	float m_fPanStorage;
	int m_bViewingContainer;
	int m_bInDialog;
	int m_bDead;
	int m_bInCommand;
	int m_bPickingParty;
	int m_bAutoZooming;
	float m_fPreviousZoom;
	float m_fTargetZoom;
	CRect m_rPreviousViewPort;
	CPoint m_ptPreviousView;
	CPoint m_ptTarget;
	int m_nZoomCurStep;
	CRect m_rOriginalViewPort;
	CPoint m_ptOriginalView;
	float m_fOriginalZoom;
	int* m_storedGroup;
	int m_nStoredGroupMembers;

	CScreenWorld() = delete;

	typedef int (__thiscall *type_TogglePauseGame)(CScreenWorld* pThis, byte visualPause, byte bSendMessage, int idPlayerPause, byte bLogPause, byte bRequireHostUnpause);
	static type_TogglePauseGame p_TogglePauseGame;

	int TogglePauseGame(byte visualPause, byte bSendMessage, int idPlayerPause, byte bLogPause, byte bRequireHostUnpause)
	{
		return p_TogglePauseGame(this, visualPause, bSendMessage, idPlayerPause, bLogPause, bRequireHostUnpause);
	}

	void Override_EndDialog(byte bForceExecution, byte fullEnd);
	void Override_ResetZoom();
	void Override_StartScroll(CPoint dest, short speed);
	void Override_ZoomToMap(bool bOverwriteOriginal);
};

struct CScreenWizSpell : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	int m_nSpellLevel;
	int m_bMultiPlayerViewable;
	int m_nMemorizedSpellIndex;
	unsigned __int8 m_bCtrlKeyDown;
	int m_bMagePage;
	unsigned __int8 m_nContingencyMaxLevel;
	unsigned __int8 m_nContingencyMaxSpells;
	__int16 m_bContingencyRestrictTarget;
	CBaldurEngine* m_pOldEngine;
	CResRef m_refContingencyResRef;
	int m_bControlled;
	int m_bPauseState;
	int m_bContingency;
	CResRef m_resEraseSpell;

	CScreenWizSpell() = delete;
};

struct CScreenStoreItem
{
	CResRef m_cResSpell;
	CItem* m_pItem;
	int m_bSelected;
	int m_bEnabled;
	int m_nSlot;
	int m_nValue;
	int m_nSingleValue;
	unsigned int m_nCount;
	unsigned int m_nMaxCount;
	unsigned int m_nStoreCount;

	CScreenStoreItem() = delete;
};

struct CScreenPriestSpell : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	int m_nSpellLevel;
	CResRef m_cResCurrentSpell;
	int m_nErrorState;
	unsigned int m_strErrorText;
	int m_nNumErrorButtons;
	Array<unsigned int,3> m_strErrorButtonText;
	int m_bMultiPlayerViewable;
	int m_nMemorizedSpellIndex;
	unsigned __int8 m_bCtrlKeyDown;
	int m_nEngineState;
	int m_bPriestPage;
	int m_bPauseState;
	int m_bControlled;

	CScreenPriestSpell() = delete;
};

struct CScreenJournal : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	int m_bShiftKeyDown;
	int m_bCapsLockKeyOn;
	unsigned __int8 m_bCtrlKeyDown;
	CResRef m_oldMosaic;
	CResRef m_oldFont;
	unsigned int m_rgbOldText;
	unsigned int m_rgbOldBackground;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontTool;
	int m_bPauseState;

	CScreenJournal() = delete;
};

struct CScreenInventory : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	CItem* m_pTempItem;
	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	unsigned __int8 m_bCtrlKeyDown;
	CPoint m_cLastMousePosition;
	int m_nTopGroundItem;
	Array<int,6> m_nGroundPile;
	Array<int,6> m_bGroundPileQueried;
	int m_nErrorState;
	unsigned int m_strErrorText;
	int m_nNumErrorButtons;
	int m_nLastSwapPortrait;
	unsigned int m_dwLastSwapButton;
	int m_bMultiPlayerViewable;
	CResRef m_cCheckLearnSpellRes;
	int m_nCheckLearnSpellCountDown;
	int m_bDroppedItemInHand;
	unsigned __int8 m_bPauseWarningDisplayed;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontStnSml;
	CVidFont m_preLoadFontTool;
	unsigned int m_stSpellsDisabled;
	int m_bLearnSpellFailed;
	unsigned int m_strLearnSpellFailedReason;
	int m_bPauseState;

	CScreenInventory() = delete;
};

struct CScreenCharacter : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	CPtrList m_lPopupStack;
	unsigned __int8 m_nDualClass;
	CStringList* m_pScripts;
	int m_nScriptIndex;
	int m_nErrorState;
	int m_nCharacterIndex;
	CStringList* m_pCharacters;
	int m_bMultiPlayerViewable;
	int m_bMultiPlayerModifyable;
	__POSITION* m_nCurrentPortrait;
	CStringList* m_pAppearancePortraits;
	CStringList* m_pPortraits;
	int m_nCustomSoundSetIndex;
	int m_nCustomSoundIndex;
	CResRef m_cResPortraitSmall;
	CResRef m_cResPortraitLarge;
	Array<unsigned __int8,7> m_aColor;
	CString m_sScript;
	Array<int,11> m_bSmartScriptFlags;
	CString m_sNewScript;
	CResRef m_cResPortraitSmallTemp;
	CResRef m_cResPortraitMediumTemp;
	unsigned int m_nSpecialization;
	CStringList* m_pSounds;
	CResRef m_cResSoundSet;
	CCreatureFileHeader* m_pTempBaseStats;
	CDerivedStats* m_pTempDerivedStats;
	CTypedPtrList<CPtrList,CResRef*> m_lstMageSpells;
	int m_bShiftKeyDown;
	int m_bCapsLockKeyOn;
	unsigned __int8 m_bCtrlKeyDown;
	CString m_sExportName;
	int m_bAddInactiveAbilities;
	Array<int,9> m_OldMageSpells;
	Array<int,7> m_OldPriestSpells;
	int m_bPauseState;
	int m_bIsLevelingUp;
	int m_bIsCharGenMenu;

	CScreenCharacter() = delete;
};

struct CScreenChapter : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,5> m_pVirtualKeys;
	Array<int,5> m_pVirtualKeysFlags;
	unsigned __int8 m_bCtrlKeyDown;
	int m_nChapter;
	int m_nDream;
	CResRef m_cResText;
	CList<unsigned long,unsigned long*>* m_pTextList;
	CTypedPtrList<CPtrList,CResRef*> m_bmpList;
	int m_nBmpFlip;
	int m_nCurrBmp;
	int m_nParagraph;
	int m_nLine;
	CSound m_cVoiceSound;
	int m_bStartSound;
	int m_nEngineState;
	CResRef m_cResPower;
	int m_nSongCountDown;
	CVidFont m_preLoadFontRealms;
	int m_bMPRemoveTextScreen;
	int m_nCustomSong;
	int m_waitingForNetwork;
	CWarp* m_destinationEngine;

	CScreenChapter() = delete;
};

struct CSavedGameStoredLocation
{
	CResRef m_areaName;
	unsigned __int16 m_xPos;
	unsigned __int16 m_yPos;

	CSavedGameStoredLocation() = delete;
};

struct CSavedGamePartyCreature
{
	unsigned __int16 m_wFlags;
	unsigned __int16 m_portraitId;
	unsigned int m_creatureOffset;
	unsigned int m_creatureSize;
	CResRef m_creatureResRef;
	unsigned int m_creatureFacing;
	CResRef m_areaName;
	unsigned __int16 m_posX;
	unsigned __int16 m_posY;
	unsigned __int16 m_posViewX;
	unsigned __int16 m_posViewY;
	unsigned __int16 m_nModalState;
	__int16 m_nHappiness;
	Array<int,24> m_nNumberOfTimesInteractedWith;
	Array<__int16,4> m_quickWeaponsItemNum;
	Array<__int16,4> m_quickWeaponsAbilityNum;
	Array<CResRef,3> m_quickSpellsSpellId;
	Array<__int16,3> m_quickItemsItemNum;
	Array<__int16,3> m_quickItemsAbilityNum;
	LCharString<32> m_name;
	unsigned int m_numberTimesTalkedTo;
	unsigned int m_strStrongestKillName;
	unsigned int m_nStrongestKillXPValue;
	unsigned int m_nPreviousTimeWithParty;
	unsigned int m_nJoinPartyTime;
	unsigned __int8 m_bWithParty;
	Array<__int8,2> m_pad1;
	char m_cFirstResSlot;
	unsigned int m_nChapterKillsXPValue;
	unsigned int m_nChapterKillsNumber;
	unsigned int m_nGameKillsXPValue;
	unsigned int m_nGameKillsNumber;
	Array<CResRef,4> m_lSpellStatsName;
	Array<__int16,4> m_lSpellStatsCount;
	Array<CResRef,4> m_lWeaponStatsName;
	Array<__int16,4> m_lWeaponStatsCount;
	CResRef m_secondarySounds;

	CSavedGamePartyCreature() = delete;
};

struct CSaveGameSlot
{
	CString m_sFileName;
	CString m_sSlotName;
	CResBitmap m_cResScreenShot;
	CResBitmap m_cBmpResPortrait0;
	CResBitmap m_cBmpResPortrait1;
	CResBitmap m_cBmpResPortrait2;
	CResBitmap m_cBmpResPortrait3;
	CResBitmap m_cBmpResPortrait4;
	CResBitmap m_cBmpResPortrait5;
	CResRef m_cResPortrait;
	CString m_sCharacterName;
	unsigned int m_nTime;
	int m_nChapter;
	CString m_sChapter;

	CSaveGameSlot() = delete;
};

struct CRuleTables
{
	C2DArray m_tReactionModCharisma;
	C2DArray m_tReactionModReputation;
	C2DArray m_tReputationMod;
	CAIIdList m_lNoDecodeList;
	C2DArray m_tProficiencySlots;
	C2DArray m_tProficiencySlotsMax;
	C2DArray m_tSkillPointsRace;
	C2DArray m_tSkillPointsDex;
	C2DArray m_tSkillPointsBard;
	C2DArray m_tSkillPointsRanger;
	C2DArray m_tSkillPointsShaman;
	C2DArray m_tAbilityRaceReq;
	C2DArray m_tAbilityRaceAdj;
	C2DArray m_tAbilityClassReq;
	C2DArray m_tAbilityClassMod;
	C2DArray m_tAbilityDualClassSrcReq;
	C2DArray m_tAbilityDualClassDstReq;
	C2DArray m_tSavingThrowPriest;
	C2DArray m_tSavingThrowWarrior;
	C2DArray m_tSavingThrowWizard;
	C2DArray m_tSavingThrowRogue;
	C2DArray m_tSavingThrowDwarfHalfling;
	C2DArray m_tSavingThrowGnome;
	C2DArray m_tSavingThrowMonk;
	C2DArray m_tClassHitPointsTables;
	C2DArray m_tHitPointsCONBonus;
	C2DArray m_tStartingGold;
	C2DArray m_tTHAC0;
	C2DArray m_tMaxSpellsPriest;
	C2DArray m_tMaxSpellsPriestPaladin;
	C2DArray m_tMaxSpellsPriestRanger;
	C2DArray m_tMaxSpellsMage;
	C2DArray m_tMaxSpellsMageBard;
	C2DArray m_tMaxSpellsMageSorcerer;
	C2DArray m_tMaxSpellsMageDragonDisciple;
	C2DArray m_tMaxSpellsShaman;
	C2DArray m_tMaxSpellsPriestWISBonus;
	C2DArray m_tMaxSpellsPriestDruid;
	C2DArray m_tKnownSpellsSorcerer;
	C2DArray m_tKnownSpellsShaman;
	C2DArray m_tBackstabMultiplier;
	C2DArray m_tSneakAttack;
	C2DArray m_tCripplingStrike;
	C2DArray m_tExperienceLevels;
	C2DArray m_tLayOnHandsAmount;
	CAIIdList m_lInstantActions;
	CAIIdList m_lAllowWhileSleepingActions;
	C2DArray m_tMonsterSummon1;
	C2DArray m_tMonsterSummon2;
	C2DArray m_tMonsterSummon3;
	C2DArray m_tAnimalSummon1;
	C2DArray m_tAnimalSummon2;
	C2DArray m_tStrengthMod;
	C2DArray m_tStrengthModExtra;
	C2DArray m_tIntoxicationMod;
	C2DArray m_tFatigueMod;
	C2DArray m_tEffectText;
	C2DArray m_tPlayerInteraction;
	C2DArray m_tNumSpells;
	C2DArray m_tToolTips;
	C2DArray m_tStartArea;
	C2DArray m_tStartPos;
	C2DArray m_tSparkleColors;
	C2DArray m_tMonths;
	C2DArray m_tYears;
	C2DArray m_tDexterityMod;
	C2DArray m_tPostDialog;
	C2DArray m_tCharacterSounds;
	C2DArray m_tRandomEquipment;
	C2DArray m_tRandomTreasure;
	C2DArray m_tRandomTreasureIWD;
	C2DArray m_tRandomMagic;
	C2DArray m_tRandomScroll;
	C2DArray m_tRandomWeapon;
	C2DArray m_tInteractionDialog;
	C2DArray m_tIntelligenceMod;
	C2DArray m_tDonateRumor;
	C2DArray m_tAreaLinkageCaching;
	C2DArray m_tAreaLinkageCachingSingle;
	C2DArray m_tCacheValidation;
	C2DArray m_tScriptDescription;
	C2DArray m_tCharacterStateDescription;
	C2DArray m_tMasterArea;
	C2DArray m_tMovieDescription;
	C2DArray m_tSpellDescription;
	C2DArray m_tBountyChance;
	C2DArray m_tNPCLevel;
	C2DArray m_tNPCLevel25;
	C2DArray m_tDeathSounds;
	C2DArray m_tAlignment;
	C2DArray m_tReputationStoreMod;
	C2DArray m_tReputationStart;
	C2DArray m_tXPCap;
	C2DArray m_tWeaponSpecialization;
	C2DArray m_tWeaponAttacks;
	C2DArray m_tLore;
	C2DArray m_tLoreBonus;
	C2DArray m_tCharismaStoreMod;
	C2DArray m_tRaiseDeadCost;
	C2DArray m_tHappiness;
	C2DArray m_tReputationDescription;
	C2DArray m_tPortraitReplacement;
	C2DArray m_tIntoxication;
	C2DArray m_tCustomSound;
	C2DArray m_tExclusiveItems;
	CAIIdList m_lChaseActions;
	CAIIdList m_lVEFProjectile;
	CAIIdList m_lProjectile;
	C2DArray m_tContingencyConditions;
	C2DArray m_tContingencyTargets;
	C2DArray m_tAbilitiesStart;
	C2DArray m_tWeaponProficiencies;
	C2DArray m_tClassAbilitiesFighterTrue;
	C2DArray m_tClassAbilitiesFighterBerserker;
	C2DArray m_tClassAbilitiesFighterWizardslayer;
	C2DArray m_tClassAbilitiesFighterKensai;
	C2DArray m_tClassAbilitiesPaladinTrue;
	C2DArray m_tClassAbilitiesPaladinCavalier;
	C2DArray m_tClassAbilitiesPaladinInquisitor;
	C2DArray m_tClassAbilitiesPaladinUndeadhunter;
	C2DArray m_tClassAbilitiesPaladinFallen;
	C2DArray m_tClassAbilitiesRangerTrue;
	C2DArray m_tClassAbilitiesRangerFeralan;
	C2DArray m_tClassAbilitiesRangerStalker;
	C2DArray m_tClassAbilitiesRangerBeastmaster;
	C2DArray m_tClassAbilitiesRangerFallen;
	C2DArray m_tClassAbilitiesThiefTrue;
	C2DArray m_tClassAbilitiesThiefAssassin;
	C2DArray m_tClassAbilitiesThiefBountyhunter;
	C2DArray m_tClassAbilitiesThiefSwashbuckler;
	C2DArray m_tClassAbilitiesBardTrue;
	C2DArray m_tClassAbilitiesBardBlade;
	C2DArray m_tClassAbilitiesBardJester;
	C2DArray m_tClassAbilitiesBardSkald;
	C2DArray m_tClassAbilitiesDruidTrue;
	C2DArray m_tClassAbilitiesShamanTrue;
	C2DArray m_tClassAbilitiesDruidTotemicdruid;
	C2DArray m_tClassAbilitiesDruidShapeshifter;
	C2DArray m_tClassAbilitiesDruidBeastfriend;
	C2DArray m_tClassAbilitiesClericTrue;
	C2DArray m_tClassAbilitiesClericTalos;
	C2DArray m_tClassAbilitiesClericHelm;
	C2DArray m_tClassAbilitiesClericLathander;
	C2DArray m_tClassAbilitiesMageTrue;
	C2DArray m_tClassAbilitiesMageAbjurer;
	C2DArray m_tClassAbilitiesMageNecromancer;
	C2DArray m_tClassAbilitiesMageTransmuter;
	C2DArray m_tClassAbilitiesMageDiviner;
	C2DArray m_tClassAbilitiesMageConjurer;
	C2DArray m_tClassAbilitiesMageInvoker;
	C2DArray m_tClassAbilitiesMageIllusionist;
	C2DArray m_tClassAbilitiesMageEnchanter;
	C2DArray m_tClassAbilitiesMonkTrue;
	C2DArray m_tClassAbilitiesMonkDarkMoon;
	C2DArray m_tClassAbilitiesMonkSunSoul;
	C2DArray m_tClassAbilitiesBarbarianTrue;
	C2DArray m_tSpellAutmaticPicker;
	C2DArray m_tSpellAutmaticPickerShaman;
	C2DArray m_tDualClassAllowed;
	C2DArray m_tRandomColors;
	C2DArray m_tSpawnGroup;
	C2DArray m_tItemUseAnimation;
	C2DArray m_tRangerHatedRace;
	C2DArray m_tXPBonus;
	C2DArray m_tCleanAir;
	C2DArray m_tSplashScreens;
	C2DArray m_tLevelModWildMage;
	C2DArray m_tKitTable;
	C2DArray m_tKitList;
	Array<C2DArray*,256> m_apKitList;
	C2DArray m_tSoundEnvironmentResRef;
	C2DArray m_tSoundEnvironmentEnvirons;
	C2DArray m_tItemDialog;
	C2DArray m_tLoadingHints;
	C2DArray m_tSchoolMessage;
	C2DArray m_tSecTypeMessage;
	C2DArray m_tContingencyExceptions;
	C2DArray m_tClassAbbreviations;
	C2DArray m_tNumLevelUpAbilities;
	C2DArray m_tXPList;
	C2DArray m_tTracking;
	C2DArray m_tMovieSoundOverride;
	C2DArray m_t25StartEquipment;
	C2DArray m_tWish;
	C2DArray m_tEntries;
	C2DArray m_tLoadingHints25;
	C2DArray m_tStartingWeapon;
	C2DArray m_tFamiliars;
	C2DArray m_tThiefSkills;
	C2DArray m_tThiefScaling;
	C2DArray m_tClassTHAC0;
	C2DArray m_tClassInnateSkills;
	C2DArray m_tTBPStartparty;
	C2DArray m_tExtraAnimations;
	C2DArray m_tExtraAnimationSpeeds;
	C2DArray m_tWildMagic;
	C2DArray m_tItemType;
	C2DArray m_tRaceTHAC0Bonus;
	C2DArray m_tClassColours;
	C2DArray m_tRaceColours;
	C2DArray m_tSlotSteal;
	C2DArray m_tNumWeaponSlots;
	C2DArray m_tItemUse;
	C2DArray m_tRaceText;
	C2DArray m_tTokenText;
	C2DArray m_tClassText;
	C2DArray m_tSetSnareLimit;
	C2DArray m_tSummonLimit;
	C2DArray m_tWeaponStyleBonus;
	C2DArray m_tBanterTimings;
	C2DArray m_tClassRaceRestrictions;
	C2DArray m_tMageRaceRestrictions;
	C2DArray m_tClassSpecialBonuses;
	C2DArray m_tMonkFists;
	C2DArray m_tSpellsToHide;
	C2DArray m_tSpellProtections;
	C2DArray m_tSpellAbilities;
	C2DArray m_tSummoningTables;
	C2DArray* m_apSummoningList;
	C2DArray m_tSevenEyes;
	C2DArray m_tItemSpec;
	C2DArray m_tRaceFeatures;
	C2DArray m_tAreaCreatureNodes;
	C2DArray m_tFogAreaSettings;
	C2DArray m_tFogPointSettings;
	C2DArray m_tCampaign;
	C2DArray m_tPartyAI;
	C2DArray m_tContainerIcons;
	C2DArray m_tFallen;
	C2DArray m_tAchievements;
	C2DArray m_tStatValues;
	CAIIdList m_lStats;
	C2DArray m_tSaveName;
	unsigned __int8 m_bPPHostile;
	unsigned __int8 m_bPPReport;
	unsigned __int8 m_bPPBreakInvis;
	int m_nConcentration;
	Array<CResRef,16> m_damageSounds;
	Array<CResRef,16> m_damageEffectAnims;
	Array<CResRef,16> m_damageSplashAnims;
	Array<unsigned int,16> m_damageStrings;
	Array<int,56> m_speechOffsets;
	Array<int,56> m_speechNums;

	CRuleTables() = delete;

	typedef byte (__thiscall *type_MapCharacterSpecializationToSchool)(CRuleTables* pThis, ushort nSpecialistMage);
	static type_MapCharacterSpecializationToSchool p_MapCharacterSpecializationToSchool;

	typedef int (__thiscall *type_IsProtectedFromSpell)(CRuleTables* pThis, int nRow, CGameSprite* stats, CGameSprite* mine, int value);
	static type_IsProtectedFromSpell p_IsProtectedFromSpell;

	byte MapCharacterSpecializationToSchool(ushort nSpecialistMage)
	{
		return p_MapCharacterSpecializationToSchool(this, nSpecialistMage);
	}

	int IsProtectedFromSpell(int nRow, CGameSprite* stats, CGameSprite* mine, int value)
	{
		return p_IsProtectedFromSpell(this, nRow, stats, mine, value);
	}
};

struct CProjectileFileFormat
{
	unsigned __int16 m_wFileType;
	__int16 m_speed;
	unsigned int m_dwFlags;
	CResRef m_fireSoundRef;
	CResRef m_arrivalSoundRef;
	CResRef m_visualEffectRef;
	__int16 m_sparkleColor;
	__int16 m_lanceWidth;
	unsigned int m_extFlags;
	unsigned int m_strRef;
	unsigned int m_color;
	unsigned __int16 m_colorSpeed;
	unsigned __int16 m_shake;
	unsigned __int16 m_IDSValue1;
	unsigned __int16 m_IDSType1;
	unsigned __int16 m_IDSValue2;
	unsigned __int16 m_IDSType2;
	CResRef m_failureSpell;
	CResRef m_successSpell;
	int m_maxBounces;
	Array<unsigned int,42> reservedSpace;

	CProjectileFileFormat() = delete;
};

struct CProjectileBAMFileFormat : CProjectileFileFormat
{
	unsigned int m_dwBAMFlags;
	CResRef m_vidCell;
	CResRef m_shadowVidCell;
	unsigned __int8 m_seqVidCell;
	unsigned __int8 m_seqShadowVidCell;
	__int16 m_glowIntensity;
	__int16 m_glowSizeX;
	__int16 m_glowSizeY;
	CResRef m_paletteResRef;
	Array<unsigned __int8,7> m_colors;
	unsigned __int8 m_smokePeriod;
	Array<unsigned __int8,7> m_smokeColors;
	unsigned __int8 m_numDirections;
	unsigned __int16 m_smokeAnimationCode;
	CResRef m_cPuffEffect1;
	CResRef m_cPuffEffect2;
	CResRef m_cPuffEffect3;
	unsigned __int16 m_nPuff1Spacing;
	unsigned __int16 m_nPuff2Spacing;
	unsigned __int16 m_nPuff3Spacing;
	unsigned int m_dwPuffFlags;
	Array<unsigned int,42> reservedSpace;

	CProjectileBAMFileFormat() = delete;
};

struct CProjectileAreaFileFormat : CProjectileBAMFileFormat
{
	unsigned int m_dwAreaFlags;
	unsigned __int16 m_triggerRange;
	unsigned __int16 m_explosionRange;
	CResRef m_explodeSound;
	unsigned __int16 m_nDelay;
	unsigned __int16 m_explodeId;
	unsigned __int16 m_sparkleExplosionProjectile;
	unsigned __int8 m_nRepetitionCount;
	unsigned __int8 m_fireBallType;
	unsigned __int8 m_ringColor;
	unsigned __int8 padding1;
	unsigned __int16 m_secondaryProjectile;
	CResRef m_centerVVC;
	unsigned __int16 m_coneSize;
	unsigned __int16 m_startingAngle;
	CResRef m_fireBallArea;
	CResRef m_fireBallRing;
	CResRef m_fireBallSound;
	unsigned int m_fireBallFlags;
	unsigned __int16 m_targetDiceCount;
	unsigned __int16 m_targetDiceSize;
	unsigned __int16 m_granularity;
	unsigned __int16 m_granDivider;
	Array<unsigned int,45> reservedSpace;

	CProjectileAreaFileFormat() = delete;
};

struct CProgressBar
{
	unsigned int m_nSecondsToTimeout;
	int m_nProgressBarCaption;
	int m_nParchmentCaption;
	int m_nActionProgress;
	int m_nActionTarget;
	unsigned __int8 m_bTravelActive;
	unsigned __int8 m_bWaiting;
	int m_nWaitingReason;
	unsigned __int8 m_bDisableMinibars;
	unsigned __int8 m_bTimeoutVisible;
	unsigned __int8 m_bProgressBarActivated;
	Array<unsigned __int8,6> m_bRemoteWaiting;
	Array<int,6> m_nRemoteActionProgress;
	Array<int,6> m_nRemoteActionTarget;
	Array<int,6> m_nRemoteWaitingReason;

	CProgressBar() = delete;
};

struct CPlex
{
	CPlex* pNext;
	Array<unsigned int,1> dwReserved;

	CPlex() = delete;
};

struct CNetworkWindow
{
	unsigned __int8 m_bInitialized;
	unsigned __int8 m_bVSSent;
	unsigned __int8 m_bVSReceived;
	unsigned __int8 m_nPlayerNumber;
	unsigned __int16 m_nAckExpected;
	unsigned __int16 m_nNextFrameToSend;
	unsigned __int16 m_nFrameExpected;
	unsigned __int16 m_nTooFar;
	unsigned __int16 m_nOldestFrame;
	Array<cnetworkwindow_queueentry_st,1> m_pOutgoingBuffers;
	Array<cnetworkwindow_queueentry_st,1> m_pIncomingBuffers;
	CTypedPtrList<CPtrList,cnetworkwindow_queueentry_st*> m_lQueueIncomingMessages;
	CTypedPtrList<CPtrList,cnetworkwindow_queueentry_st*> m_lQueueOutgoingMessages;
	Array<unsigned __int8,1> m_pbTimeOutSet;
	Array<unsigned int,1> m_pnTimeOut;
	Array<unsigned __int8,1> m_pbArrived;
	unsigned __int16 m_nNumBuffered;
	unsigned __int8 m_bNoNak;
	unsigned __int8 padding;
	unsigned int m_nPacketTimeout;
	unsigned int m_nAckTimer;
	unsigned __int8 m_bAckTimerSet;
	unsigned __int8 m_bSomethingHappened;
	unsigned int m_nNextEvent;
	unsigned int m_nPlayerTimeout;
	unsigned int m_nNoMessageTimeout;

	CNetworkWindow() = delete;
};

struct CNetwork
{
	_GUID m_nApplicationGuid;
	unsigned __int8 m_bApplicationGuidDefined;
	unsigned __int8 m_bAutoConnectCheck;
	unsigned __int8 m_bServiceProviderEnumerated;
	unsigned __int8 m_bServiceProviderSelected;
	int m_nServiceProvider;
	int m_nTotalServiceProviders;
	Array<CString,4> m_ppszServiceProviderNames;
	Array<DP_ProviderID,4> m_pnServiceProviderIDS;
	unsigned __int8 m_bConnectionInitialized;
	unsigned __int8 m_bSocketConnecting;
	unsigned __int8 m_bSocketConnected;
	CString m_sIPAddress;
	unsigned __int8 padding2;
	void* m_lpDPAddress;
	unsigned int m_dwDPAddressSize;
	CString m_version;
	unsigned __int8 m_bSessionSelected;
	int m_nSession;
	unsigned __int8 m_bSessionNameToMake;
	unsigned __int8 padding3;
	CString m_sSessionNameToMake;
	CString m_sSessionDescriptionToMake;
	unsigned __int8 m_bSessionPasswordEnabled;
	unsigned __int8 padding4;
	CString m_sSessionPassword;
	unsigned __int8 m_bAllowNewConnections;
	unsigned __int8 m_bConnectionEstablished;
	unsigned __int8 m_bIsHost;
	DPWrapper m_directPlay;
	int m_nMaxPlayers;
	unsigned int m_dwSessionFlags;
	unsigned __int8 m_bMaxPlayersDefined;
	unsigned __int8 m_bSessionOptionsDefined;
	CString m_sJoinedGame;
	CString m_sLeftGame;
	CString m_sDroppedGame;
	unsigned __int8 m_bPlayerNameToMake;
	unsigned __int8 m_bPlayerCreated;
	int m_idLocalPlayer;
	CString m_sLocalPlayerName;
	int m_nTotalPlayers;
	Array<CString,6> m_psPlayerName;
	Array<int,6> m_pPlayerID;
	Array<unsigned __int8,6> m_pbPlayerVisible;
	Array<unsigned __int8,6> m_pbPlayerEnumerateFlag;
	int m_nLocalPlayer;
	int m_nHostPlayer;
	CString m_sHostIPAddress;
	int m_bAnnounceNewPlayers;
	Array<CNetworkWindow,6> m_pSlidingWindow;
	CNetworkWindow m_SystemWindow;
	Array<unsigned int,256> m_dwCRC32;
	CNetworkConnectionSettings m_connectionSettings;
	unsigned int m_lastMessageSentTime;
	Array<unsigned int,6> m_lastMessageReceivedTime;

	CNetwork() = delete;

	typedef int (__thiscall *type_ThreadLoop)(CNetwork* pThis);
	static type_ThreadLoop p_ThreadLoop;

	int ThreadLoop()
	{
		return p_ThreadLoop(this);
	}
};

struct CChitin
{
	enum class EngineMode : __int32
	{
		BG1 = 0,
		BG2 = 1,
		IWD = 2,
	};

	struct vtbl
	{
		void (__fastcall *SynchronousUpdate)(CChitin*);
		void (__fastcall *SetupPanels)(CChitin*);
		unsigned int (__fastcall *GetIDSInvalidVideoMode)(CChitin*);
		unsigned int (__fastcall *GetIDSOpenGLDll)(CChitin*);
		unsigned int (__fastcall *GetIDSExclusiveMode)(CChitin*);
		unsigned int (__fastcall *GetIDSChoosePixelFormat)(CChitin*);
		unsigned int (__fastcall *GetIDSSetPixelFormat)(CChitin*);
		unsigned int (__fastcall *GetIDSSetGameResolution)(CChitin*);
		unsigned int (__fastcall *GetIDSSetGameBitDepth)(CChitin*);
		unsigned int (__fastcall *GetIDSBadDeskTopBitDepth)(CChitin*);
		unsigned int (__fastcall *GetIDSWindowsFonts)(CChitin*);
		CRes* (__fastcall *AllocResObject)(CChitin*, int);
		const CString* (__fastcall *GetIconRes)(CChitin*);
		void (__fastcall *GetScreenShotFilePrefix)(CChitin*, CString*);
		int (__fastcall *FontRectOutline)(CChitin*);
		int (__fastcall *InitializeServices)(CChitin*);
		void (__fastcall *SetProgressBar)(CChitin*, unsigned __int8, int, int, int, unsigned __int8, int, unsigned __int8, int, unsigned __int8, unsigned __int8, unsigned int);
		void (__fastcall *SetProgressBarActivateEngine)(CChitin*, int);
		void (__fastcall *BroadcastMultiplayerProgressBarInfo)(CChitin*);
		void (__fastcall *SetCDSwitchStatus)(CChitin*, unsigned __int8, unsigned __int8, unsigned __int8, const CString*, unsigned __int8, unsigned __int8, unsigned __int8);
		void (__fastcall *SetCDSwitchActivateEngine)(CChitin*, int);
		void (__fastcall *OnMultiplayerSessionOpen)(CChitin*, CString*, CString*, CString*);
		void (__fastcall *OnMultiplayerSessionToClose)(CChitin*);
		void (__fastcall *OnMultiplayerSessionClose)(CChitin*);
		void (__fastcall *OnMultiplayerPlayerJoin)(CChitin*, int, const CString*);
		void (__fastcall *OnMultiplayerPlayerVisible)(CChitin*, int);
		void (__fastcall *OnMultiplayerPlayerLeave)(CChitin*, int, const CString*);
		int (__fastcall *MessageCallback)(CChitin*, unsigned __int8*, unsigned int);
		unsigned __int8 (__fastcall *GetGamespyResponse)(CChitin*, unsigned __int8, unsigned __int8**, unsigned int*);
		void (__fastcall *AsynchronousUpdate)(CChitin*, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
		void (__fastcall *SelectEngine)(CChitin*, CWarp*);
		void (__fastcall *ShutDown)(CChitin*, int, const char*, const char*);
		const char* (__fastcall *GetKeyFileName)(CChitin*);
		unsigned __int8 (__fastcall *GetNumberSoundChannels)(CChitin*);
		int (__fastcall *GetMovieVolume)(CChitin*);
		void (__fastcall *LoadOptions)(CChitin*);
		void (__fastcall *PreLoadFonts)(CChitin*);
		void (__fastcall *SetSoundVolumes)(CChitin*);
		unsigned __int16 (__fastcall *GetMultiplayerGameSpyPort)(CChitin*);
		unsigned __int16 (__fastcall *GetMultiplayerDirectPlayPort)(CChitin*);
		void (__fastcall *SetRenderCount)(CChitin*, unsigned __int8);
		int (__fastcall *ConfirmQuit)(CChitin*);
		void (__fastcall *GetGameSpyGameName)(CChitin*, CString*);
		void (__fastcall *GetGameSpyCode)(CChitin*, CString*);
		void (__fastcall *GetPanicCDStrings)(CChitin*, CString*, CString*, CString*);
		void (__fastcall *OnMixerInitialize)(CChitin*);
		int (__fastcall *Is3DSound)(CChitin*, int);
		int (__fastcall *GetEAXActive)(CChitin*);
		void (__fastcall *RedrawScreen)(CChitin*);
		unsigned __int8 (__fastcall *GetSoundEnvironment)(CChitin*, CString, unsigned int*, float*, float*, float*, float*);
		unsigned __int8 (__fastcall *CutsceneModeActive)(CChitin*);

		vtbl() = delete;
	};

	static CChitin::EngineMode* p_ENGINE_MODE;
	static CString* p_m_sGameName;
	static uint* p_TIMER_UPDATES_PER_SECOND;
	int m_mouseLButton;
	int m_mouseRButton;
	int m_bMouseLButtonDown;
	tagPOINT m_mouseLDblClickPoint;
	unsigned int m_mouseLDblClickCount;
	int m_bMouseRButtonDown;
	tagPOINT m_mouseRDblClickPoint;
	unsigned int m_mouseRDblClickCount;
	int m_bMouseMButtonDown;
	tagPOINT m_mouseMDblClickPoint;
	unsigned int m_mouseMDblClickCount;
	unsigned int m_mouseDblClickTime;
	tagSIZE m_mouseDblClickSize;
	int bEngineActive;
	int bServicingEnabled;
	int bMessagesEnabled;
	CTypedPtrList<CPtrList,CWarp*> lEngines;
	unsigned int nIterations;
	CWarp* pStartingEngine;
	unsigned int nTimer;
	unsigned int nTimerRes;
	CString m_sCommandLine;
	CRect m_rClient;
	unsigned __int8 m_bReInitializing;
	unsigned __int8 m_bScreenEdgeScroll;
	unsigned int m_opSystemPlatformId;
	__int16 m_capsLockState;
	CPoint m_ptScreen;
	int m_bStartUpHost;
	int m_bStartUpConnect;
	CString m_sStartUpAddress;
	CString m_sStartUpPort;
	CString m_sStartUpPlayer;
	CString m_sStartUpPassword;
	int m_bStartUpNewGame;
	int m_bStartUpLoadGame;
	CString m_sStartUpSession;
	unsigned __int8 m_bStartUpDirectPlayLobby;
	unsigned __int8 m_bStartUpGameSpyLocation;
	CString m_sStartUpGameSpyLocation;
	unsigned __int8 m_bStartUpThroneOfBhaal;
	CSoundMixer* cSoundMixer;
	int m_nMaxPlayers;
	int m_nCurrentSong;
	_EAXPRESET m_nSoundEnvironment;
	int m_bSoundInitialized;
	unsigned __int8 padding;
	int m_bInMouseWheelQueue;
	CTypedPtrList<CPtrList,long> m_lstMouseWheel;
	unsigned int m_wheelScrollLines;
	int m_bIsMouseInWindow;
	int m_bFrameOutline;
	int m_bUseMirrorFX;
	unsigned int m_msgAutoPlay;
	void* m_hEvent;
	unsigned __int8 m_bUsePlanescapeSoundReductionCurve;
	unsigned int m_nSoundReductionCurveRadius;
	unsigned int m_nTickCount;
	int m_nAIPerSec;
	int m_nAIElasped;
	unsigned int m_nRenderTickCount;
	int m_nRenderPerSec;
	int m_nRenderElasped;
	int m_nAISleeper;
	int m_bIsTouchUI;
	int m_bUseBGRA;
	int m_bRenderTilesLinear;
	CString m_sFontName;
	int m_nFullFrameTimer;
	int m_nGameTimer;
	int m_nRenderTimer;
	int m_nSearchTimer;
	_iobuf* m_fFrameTimeLog;
	int m_bLogFrames;
	CWarp* pActiveEngine;
	CVideo cVideo;
	CNetwork cNetwork;
	CSteam cSteam;
	unsigned __int8 padding2;
	int bPointerUpdated;
	CPoint cMousePosition;
	int nAUCounter;
	int bInTimer;
	int m_AIStale;
	int m_displayStale;
	int m_bInSyncUpdate;
	unsigned int m_keyRepeatDelay;
	unsigned int m_keyRepeatRate;
	CProgressBar cProgressBar;
	unsigned __int16 m_nAICounter;
	int m_bManualFrameControl;
	int m_displayDebug;
	int m_displaySerialize;
	int m_bExitOnError;
	int m_bEnableCucumber;
	CResRef* pCurRes;
	CString m_sFontNameNormal;
	CString m_sFontNameRealms;
	CString m_sFontNameStoneBig;
	CString m_sFontNameStoneSml;
	CString m_sFontNameToolFont;
	CString m_sFontNameFloatTxt;
	int m_bDisplaySubtitles;
	int m_bReverseMouseWheelZoom;

	CChitin() = delete;

	typedef CString* (__cdecl *type_GetVersionString_Internal)(CString* pResult);
	static type_GetVersionString_Internal p_GetVersionString_Internal;

	typedef void (__thiscall *type_ParseCommandLine)(CChitin* pThis);
	static type_ParseCommandLine p_ParseCommandLine;

	typedef int (__thiscall *type_ProcessEvents)(CChitin* pThis);
	static type_ProcessEvents p_ProcessEvents;

	typedef void (__thiscall *type_Update)(CChitin* pThis);
	static type_Update p_Update;

	typedef void (__thiscall *type_OnResizeWindow)(CChitin* pThis, int w, int h);
	static type_OnResizeWindow p_OnResizeWindow;

	static CString* GetVersionString_Internal(CString* pResult)
	{
		return p_GetVersionString_Internal(pResult);
	}

	static CString GetVersionString()
	{
		EngineVal<CString> sVersion { NO_CONSTRUCT::FLAG };
		CChitin::GetVersionString_Internal(&*sVersion);
		return *sVersion;
	}

	void ParseCommandLine()
	{
		p_ParseCommandLine(this);
	}

	int ProcessEvents()
	{
		return p_ProcessEvents(this);
	}

	void Update()
	{
		p_Update(this);
	}

	void OnResizeWindow(int w, int h)
	{
		p_OnResizeWindow(this, w, h);
	}

	void Override_SynchronousUpdate();
	void Override_Update();
	int Override_WinMain();

	virtual void virtual_SynchronousUpdate()
	{
	}

	virtual void virtual_SetupPanels()
	{
	}

	virtual unsigned int virtual_GetIDSInvalidVideoMode()
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_GetIDSOpenGLDll()
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_GetIDSExclusiveMode()
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_GetIDSChoosePixelFormat()
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_GetIDSSetPixelFormat()
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_GetIDSSetGameResolution()
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_GetIDSSetGameBitDepth()
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_GetIDSBadDeskTopBitDepth()
	{
		return *(unsigned int*)nullptr;
	}

	virtual unsigned int virtual_GetIDSWindowsFonts()
	{
		return *(unsigned int*)nullptr;
	}

	virtual CRes* virtual_AllocResObject(int)
	{
		return *(CRes**)nullptr;
	}

	virtual const CString* virtual_GetIconRes()
	{
		return *(const CString**)nullptr;
	}

	virtual void virtual_GetScreenShotFilePrefix(CString*)
	{
	}

	virtual int virtual_FontRectOutline()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_InitializeServices()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_SetProgressBar(unsigned __int8, int, int, int, unsigned __int8, int, unsigned __int8, int, unsigned __int8, unsigned __int8, unsigned int)
	{
	}

	virtual void virtual_SetProgressBarActivateEngine(int)
	{
	}

	virtual void virtual_BroadcastMultiplayerProgressBarInfo()
	{
	}

	virtual void virtual_SetCDSwitchStatus(unsigned __int8, unsigned __int8, unsigned __int8, const CString*, unsigned __int8, unsigned __int8, unsigned __int8)
	{
	}

	virtual void virtual_SetCDSwitchActivateEngine(int)
	{
	}

	virtual void virtual_OnMultiplayerSessionOpen(CString*, CString*, CString*)
	{
	}

	virtual void virtual_OnMultiplayerSessionToClose()
	{
	}

	virtual void virtual_OnMultiplayerSessionClose()
	{
	}

	virtual void virtual_OnMultiplayerPlayerJoin(int, const CString*)
	{
	}

	virtual void virtual_OnMultiplayerPlayerVisible(int)
	{
	}

	virtual void virtual_OnMultiplayerPlayerLeave(int, const CString*)
	{
	}

	virtual int virtual_MessageCallback(unsigned __int8*, unsigned int)
	{
		return *(int*)nullptr;
	}

	virtual unsigned __int8 virtual_GetGamespyResponse(unsigned __int8, unsigned __int8**, unsigned int*)
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual void virtual_AsynchronousUpdate(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)
	{
	}

	virtual void virtual_SelectEngine(CWarp*)
	{
	}

	virtual void virtual_ShutDown(int, const char*, const char*)
	{
	}

	virtual const char* virtual_GetKeyFileName()
	{
		return *(const char**)nullptr;
	}

	virtual unsigned __int8 virtual_GetNumberSoundChannels()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual int virtual_GetMovieVolume()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_LoadOptions()
	{
	}

	virtual void virtual_PreLoadFonts()
	{
	}

	virtual void virtual_SetSoundVolumes()
	{
	}

	virtual unsigned __int16 virtual_GetMultiplayerGameSpyPort()
	{
		return *(unsigned __int16*)nullptr;
	}

	virtual unsigned __int16 virtual_GetMultiplayerDirectPlayPort()
	{
		return *(unsigned __int16*)nullptr;
	}

	virtual void virtual_SetRenderCount(unsigned __int8)
	{
	}

	virtual int virtual_ConfirmQuit()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_GetGameSpyGameName(CString*)
	{
	}

	virtual void virtual_GetGameSpyCode(CString*)
	{
	}

	virtual void virtual_GetPanicCDStrings(CString*, CString*, CString*)
	{
	}

	virtual void virtual_OnMixerInitialize()
	{
	}

	virtual int virtual_Is3DSound(int)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_GetEAXActive()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_RedrawScreen()
	{
	}

	virtual unsigned __int8 virtual_GetSoundEnvironment(CString, unsigned int*, float*, float*, float*, float*)
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual unsigned __int8 virtual_CutsceneModeActive()
	{
		return *(unsigned __int8*)nullptr;
	}
};

struct CMessageSpriteUpdate : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	int* m_pPath;
	__int16 m_nPath;
	__int16 m_currPath;
	CPoint m_ptDest;
	CString m_sAreaString;
	__int16 m_nSequence;
	CPoint m_ptPosition;
	__int16 m_nFacing;
	unsigned int m_dwState;
	__int16 m_nHitPoints;
	__int16 m_nMaxHitPoints;
	__int16 m_nArmorClass;
	__int16 m_nACCrushingMod;
	__int16 m_nACMissileMod;
	__int16 m_nACPiercingMod;
	__int16 m_nACSlashingMod;
	__int16 m_nPortraitIcons;
	int* m_pPortraitIcons;
	unsigned __int8 m_nEnemyAlly;
	unsigned __int8 m_nEnemyAllyLive;
	unsigned __int8 m_nGeneral;
	unsigned __int8 m_nGeneralLive;
	unsigned __int8 m_bMoraleFailure;
	unsigned __int8 m_nMoveScale;
	int m_nHPCONBonusTotalOld;
	unsigned __int8 m_bLevelUp;
	unsigned __int8 m_bSummonDisable;
	unsigned __int8 m_bDoNotJump;
	unsigned __int8 m_bSanctuary;
	unsigned __int8 m_bDisableCircle;
	unsigned __int8 m_bHeld;
	unsigned __int8 m_bActiveImprisonment;
	__int16 m_nTranslucency;
	unsigned __int8 m_bImmuneToBackstabs;
	Array<unsigned int,8> m_spellState;
	unsigned __int16 m_nBitsRequired;

	CMessageSpriteUpdate() = delete;
};

struct CMessageColorChange : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	Array<unsigned __int8,7> m_colors;
	unsigned __int8 m_bApply;

	CMessageColorChange() = delete;
};

struct CMachineStates
{
	Array<CMachineState,6> m_machineStates;

	CMachineStates() = delete;
};

struct CItem : CResHelper<CResItem,1005>
{
	struct vtbl
	{
		void (__fastcall *Destruct)(CItem*);

		vtbl() = delete;
	};

	int m_nAbilities;
	unsigned __int16 m_useCount1;
	unsigned __int16 m_useCount2;
	unsigned __int16 m_useCount3;
	unsigned __int16 m_wear;
	unsigned int m_flags;
	Array<CSound,2> m_useSound;
	__int16 m_numSounds;
	CGameEffectUsabilityList m_Usability;

	CItem() = delete;

	typedef void (__thiscall *type_Construct_Overload_Manual)(CItem* pThis, CResRef id, ushort useCount1, ushort useCount2, ushort useCount3, ushort wear, uint flags);
	static type_Construct_Overload_Manual p_Construct_Overload_Manual;

	typedef int (__thiscall *type_Demand)(CItem* pThis);
	static type_Demand p_Demand;

	typedef Item_ability_st* (__thiscall *type_GetAbility)(CItem* pThis, int abilityNum);
	static type_GetAbility p_GetAbility;

	void Construct(CResRef id, ushort useCount1, ushort useCount2, ushort useCount3, ushort wear, uint flags)
	{
		p_Construct_Overload_Manual(this, id, useCount1, useCount2, useCount3, wear, flags);
	}

	int Demand()
	{
		return p_Demand(this);
	}

	Item_ability_st* GetAbility(int abilityNum)
	{
		return p_GetAbility(this, abilityNum);
	}

	uint GetFlagsFile()
	{
		if (this->cResRef == "" || this->pRes == nullptr)
		{
			return 0;
		}

		this->pRes->Demand();
		return this->pRes->pHeader->itemFlags;
	}

	ushort GetItemType()
	{
		if (this->cResRef == "" || this->pRes == nullptr)
		{
			return 0;
		}

		this->pRes->Demand();
		return this->pRes->pHeader->itemType;
	}

	void LoadWeaponIdentification(CWeaponIdentification* weaponId)
	{
		if (this->pRes == nullptr)
		{
			return;
		}

		this->pRes->Demand();
		weaponId->m_itemType = this->pRes->pHeader->itemType;
		weaponId->m_itemFlags = this->pRes->pHeader->itemFlags;
		weaponId->m_itemFlagMask = 0;
		weaponId->m_attributes = this->pRes->pHeader->attributes;
	}

	virtual void virtual_Destruct()
	{
	}
};

struct CMessageTransformItem : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CItem m_item;
	CResRef m_cRes;

	CMessageTransformItem() = delete;
};

struct CMessageReplaceItem : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CItem m_item;
	CResRef m_cRes;

	CMessageReplaceItem() = delete;
};

struct CMessageContainerAddItem : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CItem m_item;
	__int16 m_slotNum;
	unsigned __int8 m_bCompressContainer;

	CMessageContainerAddItem() = delete;
};

struct CMessageAddItem : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CItem m_item;

	CMessageAddItem() = delete;
};

struct CInfinity
{
	static float* p_MAXZOOM_OUT;
	Array<CInfTileSet*,5> pTileSets;
	CResWED* pResWED;
	CVRamPool* pVRPool;
	CVidMode* pVidMode;
	int bUseDestSrc;
	int bRefreshVRamRect;
	int bInitialized;
	int bWEDDemanded;
	int nOffsetX;
	int nOffsetY;
	int nTilesX;
	int nTilesY;
	int nNewX;
	int nNewY;
	CRect rViewPortNotZoomed;
	CRect rViewPort;
	CRect rVRamRect;
	CRect rRequestRect;
	int nVisibleTilesX;
	int nVisibleTilesY;
	int nAreaX;
	int nAreaY;
	int nCurrentTileX;
	int nCurrentTileY;
	int nCurrentX;
	int nCurrentY;
	int nSub1XOffset;
	int nSub1YOffset;
	int nSub2XOffset;
	int nSub2YOffset;
	int nSub3XOffset;
	int nSub3YOffset;
	int nSub4XOffset;
	int nSub4YOffset;
	CSound sndThunder;
	int nCurrentLightningFrequency;
	int nNextLightningFrequency;
	int nNewLightningFrequency;
	int nCurrentRainLevel;
	int nNextRainLevel;
	int nCurrentSnowLevel;
	int nCurrentWindLevel;
	int nCurrentFogLevel;
	int nNextWindLevel;
	int nCurrentTimeOfDay;
	int nTimeToNextThunder;
	int nThunderLength;
	int bRenderCallLightning;
	int nRenderLightningTimer;
	CPoint cLightningPoint;
	CVidCell m_glowVidCell;
	CTypedPtrList<CPtrList,CAOEEntry*> m_lAOE;
	std::vector<unsigned char*,std::allocator<unsigned char*>> m_RasterizedPolys;
	std::vector<std::vector<WED_PolyPoint_st,std::allocator<WED_PolyPoint_st>>,std::allocator<std::vector<WED_PolyPoint_st,std::allocator<WED_PolyPoint_st>>>> m_DownsampledPolys;
	unsigned __int16 m_areaType;
	unsigned __int8 m_renderDayNightCode;
	unsigned __int8 m_oldRenderDayNightCode;
	unsigned __int8 m_dayLightIntensity;
	unsigned __int8 m_requestDayNightCode;
	unsigned __int8 m_oldRequestDualTileCode;
	unsigned __int8 m_bResizedViewPort;
	unsigned int m_nLastTickCount;
	CPoint m_ptCurrentPosExact;
	__int16 m_autoScrollSpeed;
	CPoint m_ptScrollDest;
	int m_nScrollAttempts;
	int m_nOldScrollState;
	unsigned __int8 m_nScrollDelay;
	unsigned __int8 m_bMovieBroadcast;
	int m_bStartLightning;
	int m_bStopLightning;
	unsigned __int8 m_lightningStrikeProb;
	unsigned int m_rgbRainColor;
	unsigned int m_rgbLightningGlobalLighting;
	unsigned int m_rgbOverCastGlobalLighting;
	unsigned int m_rgbGlobalLighting;
	unsigned int m_rgbTimeOfDayGlobalLighting;
	unsigned int m_rgbTimeOfDayRainColor;
	int m_updateListenPosition;
	CGameArea* m_pArea;
	CVidBitmap m_vbMessageScreen;
	unsigned int m_strrefMessage;
	int m_bScreenShake;
	CPoint m_screenShakeDelta;
	CPoint m_screenShakeDecrease;
	float m_fZoomSaved;
	float m_fZoom;
	float m_fStoredZoom;
	int m_bZoomEnabled;
	int m_bZooming;

	CInfinity() = delete;

	typedef void (__thiscall *type_FitViewPosition)(CInfinity* pThis, int* x, int* y, const CRect* r);
	static type_FitViewPosition p_FitViewPosition;

	typedef CPoint* (__thiscall *type_ScreenToViewport)(CInfinity* pThis, CPoint* pResult, CPoint* pScreen);
	static type_ScreenToViewport p_ScreenToViewport;

	typedef CPoint* (__thiscall *type_ScreenToWorld)(CInfinity* pThis, CPoint* pResult, CPoint* pScreen);
	static type_ScreenToWorld p_ScreenToWorld;

	typedef void (__thiscall *type_SetScrollDest)(CInfinity* pThis, CPoint* ptDest);
	static type_SetScrollDest p_SetScrollDest;

	typedef int (__thiscall *type_SetViewPosition)(CInfinity* pThis, int x, int y, byte bSetExactScale);
	static type_SetViewPosition p_SetViewPosition;

	typedef void (__thiscall *type_SetZoom)(CInfinity* pThis, float fZoom);
	static type_SetZoom p_SetZoom;

	typedef void (__thiscall *type_GetViewPosition)(CInfinity* pThis, int* pXOut, int* pYOut);
	static type_GetViewPosition p_GetViewPosition;

	void FitViewPosition(int* x, int* y, const CRect* r)
	{
		p_FitViewPosition(this, x, y, r);
	}

	CPoint* ScreenToViewport(CPoint* pResult, CPoint* pScreen)
	{
		return p_ScreenToViewport(this, pResult, pScreen);
	}

	CPoint* ScreenToWorld(CPoint* pResult, CPoint* pScreen)
	{
		return p_ScreenToWorld(this, pResult, pScreen);
	}

	void SetScrollDest(CPoint* ptDest)
	{
		p_SetScrollDest(this, ptDest);
	}

	int SetViewPosition(int x, int y, byte bSetExactScale)
	{
		return p_SetViewPosition(this, x, y, bSetExactScale);
	}

	void SetZoom(float fZoom)
	{
		p_SetZoom(this, fZoom);
	}

	void GetViewPosition(int* pXOut, int* pYOut)
	{
		p_GetViewPosition(this, pXOut, pYOut);
	}

	void Override_AdjustViewPosition(byte nScrollState);
	void Override_FitViewPosition(int* pX, int* pY, CRect* pViewPort);
	void Override_SetScrollDest(CPoint* ptDest);
	void Override_Scroll(CPoint ptDest, short speed);
	void Override_SetScreenShake(int bScreenShake, ushort duration, CPoint* screenShakeDelta);
};

struct CInfTileSet
{
	Array<CResTileSet*,2> tis;
	CVidTile cVidTile;
	CVRamPool* pVRPool;
	CResInfTile** pResTiles;
	unsigned int nTiles;
	unsigned int nTileSize;

	CInfTileSet() = delete;
};

struct CInfButtonArray
{
	Array<CInfButtonSettings,12> m_buttonArray;
	Array<int,12> m_configIcons;
	Array<int,12> m_buttonTypes;
	int m_buttonToConfigure;
	int m_nState;
	int m_nLastState;
	int m_bWayPointsOn;
	CVidCell m_vcButtons;
	CVidCell m_vcActions;
	int m_quickButtonToConfigure;
	int m_nListStartIndex;
	CButtonType m_nSelectedButton;
	int m_nFirstMageSpellIndex;
	int m_bToggleButtonCleric;

	CInfButtonArray() = delete;

	typedef int (__thiscall *type_SetState)(CInfButtonArray* pThis, int nState);
	static type_SetState p_SetState;

	typedef void (*type_SetQuickSlot)(CButtonData* pButtonData, int nButton, int nType);
	static type_SetQuickSlot p_SetQuickSlot;

	int SetState(int nState)
	{
		return p_SetState(this, nState);
	}

	static void SetQuickSlot(CButtonData* pButtonData, int nButton, int nType)
	{
		p_SetQuickSlot(pButtonData, nButton, nType);
	}
};

struct CImmunitiesSpellLevelDecrementing
{
	Array<CSpellLevelDecrementing,10> m_levels;

	CImmunitiesSpellLevelDecrementing() = delete;
};

struct CImmunitiesSpellLevel
{
	Array<int,10> m_levels;

	CImmunitiesSpellLevel() = delete;
};

struct CGameStatsSprite
{
	unsigned int m_strStrongestKillName;
	unsigned int m_nStrongestKillXPValue;
	unsigned int m_nPreviousTimeWithParty;
	unsigned int m_nJoinPartyTime;
	int m_bWithParty;
	unsigned int m_nChapterKillsXPValue;
	unsigned int m_nChapterKillsNumber;
	unsigned int m_nGameKillsXPValue;
	unsigned int m_nGameKillsNumber;
	Array<CGameStatsRes,4> m_pSpellStats;
	Array<CGameStatsRes,4> m_pWeaponStats;

	CGameStatsSprite() = delete;
};

struct CGameSpriteLastUpdate
{
	int* m_pPath;
	__int16 m_nPath;
	__int16 m_currPath;
	CPoint m_ptDest;
	unsigned __int8 m_nMoveScale;
	__int16 m_nSequence;
	CPoint m_ptPosition;
	__int16 m_nFacing;
	unsigned int m_dwState;
	__int16 m_nHitPoints;
	__int16 m_nMaxHitPoints;
	__int16 m_nArmorClass;
	__int16 m_nACCrushingMod;
	__int16 m_nACMissileMod;
	__int16 m_nACPiercingMod;
	__int16 m_nACSlashingMod;
	__int16 m_nPortraitIcons;
	int* m_pPortraitIcons;
	unsigned __int8 m_nEnemyAlly;
	unsigned __int8 m_nEnemyAllyLive;
	unsigned __int8 m_bMoraleFailure;
	unsigned __int8 m_nGeneral;
	unsigned __int8 m_nGeneralLive;
	CString m_sAreaString;
	unsigned __int8 m_bLevelUp;
	int m_nHPCONBonusTotalOld;
	unsigned __int8 m_bSummonDisable;
	unsigned __int8 m_bDoNotJump;
	unsigned __int8 m_bSanctuary;
	unsigned __int8 m_bDisableCircle;
	unsigned __int8 m_bHeld;
	unsigned __int8 m_bActiveImprisonment;
	Array<unsigned int,8> m_spellState;
	int m_bFullUpdateRequired;

	CGameSpriteLastUpdate() = delete;
};

struct CGameSpriteEquipment
{
	Array<CItem*,39> m_items;
	unsigned __int8 m_selectedWeapon;
	unsigned __int16 m_selectedWeaponAbility;
	CItem* m_pTempItem;
	CGameSprite* m_pSprite;

	CGameSpriteEquipment() = delete;
};

struct CMessageSpriteEquipment : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CGameSpriteEquipment m_equipment;

	CMessageSpriteEquipment() = delete;
};

struct CGameSaveCharacter
{
	unsigned int m_actionMode;
	Array<CButtonData,4> m_quickWeapons;
	Array<CButtonData,3> m_quickSpells;
	Array<CButtonData,3> m_quickItems;

	CGameSaveCharacter() = delete;
};

struct CGameSave
{
	unsigned int m_inputMode;
	CResRef m_cResCurrentWorldArea;
	unsigned int m_nCurrentWorldLink;
	unsigned int m_nPartyGold;
	__int16 m_curFormation;
	Array<__int16,5> m_quickFormations;
	Array<CItem*,100> m_groupInventory;
	int m_bArenaMode;
	__int16 m_groupInventoryNumber;
	unsigned int m_mode;
	int m_cutScene;
	int m_nCutSceneStatusOverride;

	CGameSave() = delete;

	typedef void (__thiscall *type_SetInputMode)(CGameSave* pThis, uint mode);
	static type_SetInputMode p_SetInputMode;

	void SetInputMode(uint mode)
	{
		p_SetInputMode(this, mode);
	}
};

struct CGameRemoteObjectArray
{
	CGameRemoteObjectListEntry** m_pArray;
	__int16 m_nArraySize;
	__int16 m_nControlsChanged;
	CGameRemoteObjectControlChange* m_pControlsChanged;
	CGameRemoteObjectControlChange* m_pControlsChangedTail;
	__int16 m_nDeletions;
	CGameRemoteObjectDeletion* m_pDeletions;
	CGameRemoteObjectDeletion* m_pDeletionsTail;
	__int16 m_nControlsAreaChanged;
	Array<CResRef,6> m_psControlsAreaChangedName;
	Array<unsigned int,6> m_pnControlsAreaChangedPlayerNum;
	Array<__int16,6> m_pnControlsAreaChangedFirstObject;

	CGameRemoteObjectArray() = delete;
};

struct CGamePermission
{
	Array<unsigned __int8,8> m_permission;

	CGamePermission() = delete;
};

struct CMultiplayerSettings
{
	Array<CGamePermission,6> m_pcPermissions;
	CGamePermission m_cDefaultPermissions;
	Array<int,6> m_pnPlayerReady;
	Array<int,6> m_pnCharacterControlledByPlayer;
	Array<unsigned __int8,6> m_pbCharacterReady;
	Array<unsigned __int8,6> m_pnCharacterStatus;
	Array<int,6> m_pnLoadGameControlledByPlayer;
	unsigned __int8 m_bRefreshCharacters;
	unsigned __int8 m_nImportingBitField;
	unsigned __int8 m_bRestrictStoreOption;
	unsigned __int8 m_bJoinRequests;
	unsigned __int8 m_bAllowReformParty;
	unsigned __int8 m_bArbitrationLockStatus;
	unsigned __int8 m_bArbitrationLockAllowInput;
	CPoint m_ptAreaStart;
	CString m_sAreaName;
	CString m_sSaveName;
	int m_idHostPermittedDialog;
	int m_nHostPermittedDialogDelay;
	unsigned __int8 m_bHostPermittedDialog;
	unsigned __int8 m_bHostPermittedStore;
	int m_idHostPermittedStore;
	unsigned __int8 m_bFirstConnected;
	CString m_sCampaignType;

	CMultiplayerSettings() = delete;
};

struct CInfGame
{
	CRuleTables m_ruleTables;
	CTimerWorld m_worldTime;
	int m_bGameLoaded;
	unsigned __int8 m_bInLoadGame;
	unsigned __int8 m_bInLoadArea;
	unsigned __int8 m_bInIniSpawn;
	unsigned int m_nUniqueAreaID;
	unsigned int m_nAreaFirstObject;
	unsigned __int8 m_bFromNewGame;
	unsigned __int8 m_bInDestroyGame;
	unsigned __int8 m_bAnotherPlayerJoinedGame;
	unsigned __int8 m_bInAreaTransition;
	int m_bStartedDeathSequence;
	CTypedPtrList<CPtrList,long> m_lstTargetIds;
	CTypedPtrList<CPtrList,CPoint*> m_lstTargetPts;
	__int16 m_nState;
	int m_iconCount;
	unsigned __int8 m_iconIndex;
	CResRef m_iconResRef;
	unsigned __int8 m_tempCursor;
	int m_iContainer;
	int m_iContainerSprite;
	int m_bAllowTargetDead;
	CGamePermission m_singlePlayerPermissions;
	CMultiplayerSettings m_multiPlayerSettings;
	CMachineStates m_machineStates;
	CInfButtonArray m_cButtonArray;
	CVRamPool m_cVRamPool;
	int m_bSaveScreen;
	CString m_sSaveScreenArea;
	CVidBitmap m_rgbMasterBitmap;
	CGameObjectArray m_objectsArray;
	CGameRemoteObjectArray m_remoteObjectsArray;
	unsigned __int8 m_visibleArea;
	unsigned __int8 m_bPlayerScriptStyle;
	Array<CGameArea*,12> m_gameAreas;
	CGameArea* m_pGameAreaMaster;
	Array<int,6> m_characters;
	Array<int,6> m_charactersPortrait;
	__int16 m_nCharacters;
	CTypedPtrList<CPtrList,long> m_lstGlobalCreatures;
	CTypedPtrArray<CPtrArray,long> m_characterOverflow;
	__int16 m_nCharacterOverflowCount;
	__int16 m_nReputation;
	CPathSearch* m_pathSearch;
	CPathNode** m_listGrid;
	CPathNode** m_arrayOpenList;
	CAIGroup m_group;
	CTypedPtrList<CPtrList,long> m_allies;
	CTypedPtrList<CPtrList,long> m_familiars;
	Array<CResRef,9> m_resrefFamiliarsDefault;
	Array<Array<CTypedPtrList<CPtrList,CResRef*>,9>,9> m_resrefFamiliars;
	int m_bFamiliarBlock;
	unsigned int m_nFamiliarSummoner;
	CString m_sSaveGame;
	int m_bAllowCutSceneBreak;
	CGameSave m_gameSave;
	CGameOptions m_options;
	CGameJournal m_cGameJournal;
	CWorldMap m_cWorldMap;
	Array<int,600> m_pKeymap;
	Array<int,600> m_pKeymapFlags;
	CVariableHash m_variables;
	CVariableHash m_namedCreatures;
	STR_RES m_soundNeedParty;
	STR_RES m_soundAreaTransitionRefused;
	unsigned __int8 m_bForceDither;
	CVidCell m_vcLocator;
	CTypedPtrList<CPtrList,CSearchRequest*> m_searchRequests;
	CTypedPtrList<CPtrList,CSearchRequest*> m_searchRequestsBack;
	int m_searchRequestListEmpty;
	int m_searchShutdown;
	CTypedPtrList<CPtrList,CItem*> m_lDisposableItems;
	__int16 m_currArmor;
	__int16 m_currAnimation;
	CAIIdList SAVE_OBJECT_LIST;
	int m_nProtagonistId;
	unsigned __int8 m_bPartyAI;
	unsigned __int8 m_bShowAreaNotes;
	unsigned __int8 m_nTravelScreenImageToUse;
	CResRef m_resrefTravelScreenImage;
	unsigned int m_dwLastProgressRenderTickCount;
	unsigned int m_dwLastProgressMsgTickCount;
	unsigned int m_nLastSaveTime;
	unsigned int m_gameTime;
	unsigned int m_zoomLevel;
	unsigned int m_zoomEnabled;
	CPoint m_lastClick;
	int m_lastTarget;
	unsigned __int8 m_bTriggerOutline;
	CVidPalette m_entanglePalette;
	CVidPalette m_webHoldPalette;
	int m_nCharacterTerminationSequenceDelay;
	int m_bNoDreamTonight;
	unsigned __int8 m_bContinueHealing;
	CMoveList m_cMoveList;
	CMoveList m_cLimboList;
	CTypedPtrList<CPtrList,SAreaFileWrapper*> m_lTransitionPiles;
	CString m_transitionPilesResref;
	CPoint m_transitionPilesPtDest;
	int m_bMissionPackInfo;
	int m_bMissionPackInfo25;
	int m_bMissionPackInfoTBP;
	int m_nAIIndex;
	int m_nTimeStop;
	int m_nTimeStopCaster;
	int m_nGreyScale;
	int m_nBrownScale;
	CAIScriptFile* m_globalScriptFile;
	Array<CStore*,12> m_aServerStore;
	Array<unsigned __int8,12> m_nServerStoreDemands;
	CString m_appearanceWeapon;
	CString m_appearanceBody;
	CString m_appearanceShield;
	CString m_appearanceHelmet;
	Array<unsigned __int8,7> m_appearanceColorsWeapon;
	Array<unsigned __int8,7> m_appearanceColorsBody;
	Array<unsigned __int8,7> m_appearanceColorsShield;
	Array<unsigned __int8,7> m_appearanceColorsHelmet;
	int m_bOverrideRestEncounter;
	int m_bAddOnActivated;
	int m_bAddInActivated;
	CString m_sCurrentCampaign;
	int m_bCampaignEnabled;
	CTypedPtrList<CPtrList,CSavedGameStoredLocation*> m_storedLocations;
	CTypedPtrList<CPtrList,CSavedGameStoredLocation*> m_storedLocationsPocketPlane;
	CVVCHash m_VVCPriorities;
	int m_nCurrentVVCPriority;

	CInfGame() = delete;

	typedef short (__thiscall *type_GetCharacterPortraitNum)(CInfGame* pThis, int characterId);
	static type_GetCharacterPortraitNum p_GetCharacterPortraitNum;

	typedef void (__thiscall *type_GetFamiliar)(CInfGame* pThis, byte nLevel, byte nAlignment, CString* pResRefOut);
	static type_GetFamiliar p_GetFamiliar;

	typedef uint (__thiscall *type_GetScrollSpeed)(CInfGame* pThis);
	static type_GetScrollSpeed p_GetScrollSpeed;

	typedef void (__thiscall *type_OnPortraitLDblClick)(CInfGame* pThis, int index);
	static type_OnPortraitLDblClick p_OnPortraitLDblClick;

	typedef bool (__thiscall *type_SelectCharacter)(CInfGame* pThis, int characterId, bool bPlaySelectSound);
	static type_SelectCharacter p_SelectCharacter;

	typedef void (__thiscall *type_SelectToolbar)(CInfGame* pThis);
	static type_SelectToolbar p_SelectToolbar;

	typedef void (__thiscall *type_SetIconIndex)(CInfGame* pThis, unsigned __int8 iconIndex);
	static type_SetIconIndex p_SetIconIndex;

	typedef void (__thiscall *type_SetState)(CInfGame* pThis, __int16 state, bool allowDead);
	static type_SetState p_SetState;

	typedef void (__thiscall *type_UnselectAll)(CInfGame* pThis);
	static type_UnselectAll p_UnselectAll;

	typedef CGameArea* (__thiscall *type_GetArea)(CInfGame* pThis, CString* areaName);
	static type_GetArea p_GetArea;

	typedef void (__thiscall *type_SetVisibleArea)(CInfGame* pThis, byte nAreaId);
	static type_SetVisibleArea p_SetVisibleArea;

	short GetCharacterPortraitNum(int characterId)
	{
		return p_GetCharacterPortraitNum(this, characterId);
	}

	void GetFamiliar(byte nLevel, byte nAlignment, CString* pResRefOut)
	{
		p_GetFamiliar(this, nLevel, nAlignment, pResRefOut);
	}

	uint GetScrollSpeed()
	{
		return p_GetScrollSpeed(this);
	}

	void OnPortraitLDblClick(int index)
	{
		p_OnPortraitLDblClick(this, index);
	}

	bool SelectCharacter(int characterId, bool bPlaySelectSound)
	{
		return p_SelectCharacter(this, characterId, bPlaySelectSound);
	}

	void SelectToolbar()
	{
		p_SelectToolbar(this);
	}

	void SetIconIndex(unsigned __int8 iconIndex)
	{
		p_SetIconIndex(this, iconIndex);
	}

	void SetState(__int16 state, bool allowDead)
	{
		p_SetState(this, state, allowDead);
	}

	void UnselectAll()
	{
		p_UnselectAll(this);
	}

	CGameArea* GetArea(CString* areaName)
	{
		return p_GetArea(this, areaName);
	}

	void SetVisibleArea(byte nAreaId)
	{
		p_SetVisibleArea(this, nAreaId);
	}
};

struct CGameEffectBase
{
	CResRef m_version;
	unsigned int m_effectId;
	unsigned int m_targetType;
	unsigned int m_spellLevel;
	int m_effectAmount;
	unsigned int m_dWFlags;
	unsigned int m_durationType;
	unsigned int m_duration;
	unsigned __int16 m_probabilityUpper;
	unsigned __int16 m_probabilityLower;
	CResRef m_res;
	unsigned int m_numDice;
	unsigned int m_diceSize;
	unsigned int m_savingThrow;
	int m_saveMod;
	unsigned int m_special;
	unsigned int m_school;
	unsigned int m_JeremyIsAnIdiot;
	unsigned int m_minLevel;
	unsigned int m_maxLevel;
	unsigned int m_flags;
	int m_effectAmount2;
	int m_effectAmount3;
	int m_effectAmount4;
	int m_effectAmount5;
	CResRef m_res2;
	CResRef m_res3;
	CPoint m_source;
	CPoint m_target;
	unsigned int m_sourceType;
	CResRef m_sourceRes;
	unsigned int m_sourceFlags;
	unsigned int m_projectileType;
	int m_slotNum;
	LCharString<32> m_scriptName;
	unsigned int m_casterLevel;
	unsigned int m_firstCall;
	unsigned int m_secondaryType;
	Array<unsigned int,15> m_pad;

	CGameEffectBase() = delete;
};

struct CGameEffect : CGameEffectBase
{
	struct vtbl
	{
		void (__fastcall *Destruct)(CGameEffect*, unsigned int );
		CGameEffect* (__fastcall *Copy)(CGameEffect*);
		int (__fastcall *ApplyEffect)(CGameEffect*, CGameSprite*);
		int (__fastcall *ResolveEffect)(CGameEffect*, CGameSprite*);
		void (__fastcall *OnAdd)(CGameEffect*, CGameSprite*);
		void (__fastcall *OnAddSpecific)(CGameEffect*, CGameSprite*);
		void (__fastcall *OnLoad)(CGameEffect*, CGameSprite*);
		int (__fastcall *CheckSave)(CGameEffect*, CGameSprite*, unsigned __int8*, unsigned __int8*, unsigned __int8*, unsigned __int8*, unsigned __int8*, unsigned __int8*);
		int (__fastcall *UsesDice)(CGameEffect*);
		void (__fastcall *DisplayString)(CGameEffect*, CGameSprite*);
		void (__fastcall *OnRemove)(CGameEffect*, CGameSprite*);

		vtbl() = delete;
	};

	int m_sourceId;
	int m_done;
	int m_forceRepass;
	unsigned int m_durationTemp;
	int m_compareIdOnly;
	int m_compareIdAndFlagsOnly;
	int m_compareIdAndEffectAmountOnly;
	int m_compareIdAndResrefOnly;
	CSound m_sound;
	int m_sourceTarget;

	CGameEffect() = delete;

	typedef CGameEffect* (*type_DecodeEffect)(Item_effect_st* effect, const CPoint* source, int sourceID, const CPoint* target, int sourceTarget);
	static type_DecodeEffect p_DecodeEffect;

	typedef CGameEffect* (*type_DecodeEffectFromBase)(CGameEffectBase* pBase);
	static type_DecodeEffectFromBase p_DecodeEffectFromBase;

	static CGameEffect* DecodeEffect(Item_effect_st* effect, const CPoint* source, int sourceID, const CPoint* target, int sourceTarget)
	{
		return p_DecodeEffect(effect, source, sourceID, target, sourceTarget);
	}

	static CGameEffect* DecodeEffectFromBase(CGameEffectBase* pBase)
	{
		return p_DecodeEffectFromBase(pBase);
	}

	virtual void virtual_Destruct(unsigned int _0)
	{
	}

	virtual CGameEffect* virtual_Copy()
	{
		return *(CGameEffect**)nullptr;
	}

	virtual int virtual_ApplyEffect(CGameSprite*)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_ResolveEffect(CGameSprite*)
	{
		return *(int*)nullptr;
	}

	virtual void virtual_OnAdd(CGameSprite*)
	{
	}

	virtual void virtual_OnAddSpecific(CGameSprite*)
	{
	}

	virtual void virtual_OnLoad(CGameSprite*)
	{
	}

	virtual int virtual_CheckSave(CGameSprite*, unsigned __int8*, unsigned __int8*, unsigned __int8*, unsigned __int8*, unsigned __int8*, unsigned __int8*)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_UsesDice()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_DisplayString(CGameSprite*)
	{
	}

	virtual void virtual_OnRemove(CGameSprite*)
	{
	}
};

struct CGameEffectDamage : CGameEffect
{
	struct vtbl : CGameEffect::vtbl
	{
		void (__fastcall *DisplayDamageAmount)(CGameEffectDamage*, CGameSprite*, int);

		vtbl() = delete;
	};

	CGameEffectDamage() = delete;

	virtual void virtual_DisplayDamageAmount(CGameSprite*, int)
	{
	}
};

struct CGameEffectUsability : CGameEffect
{
	struct vtbl : CGameEffect::vtbl
	{
		vtbl() = delete;
	};

	CGameEffectUsability() = delete;

	int Override_CheckUsability(CGameSprite* pSprite);
};

struct CGameAnimationType
{
	struct vtbl
	{
		void (__fastcall *Destruct)(CGameAnimationType*);
		void (__fastcall *CalculateFxRect)(CGameAnimationType*, CRect*, CPoint*, int);
		void (__fastcall *CalculateGCBoundsRect)(CGameAnimationType*, CRect*, const CPoint*, const CPoint*, int, int, int);
		void (__fastcall *ChangeDirection)(CGameAnimationType*, __int16);
		void (__fastcall *EquipArmor)(CGameAnimationType*, char, unsigned __int8*);
		void (__fastcall *EquipHelmet)(CGameAnimationType*, const CString*, unsigned __int8*);
		void (__fastcall *EquipShield)(CGameAnimationType*, const CString*, unsigned __int8*);
		void (__fastcall *EquipWeapon)(CGameAnimationType*, const CString*, unsigned __int8*, unsigned int, const unsigned __int16*);
		CVidPalette* (__fastcall *GetAnimationPalette)(CGameAnimationType*, unsigned __int8);
		void (__fastcall *GetAnimationResRef)(CGameAnimationType*, CString*, unsigned __int8);
		unsigned __int8 (__fastcall *CanLieDown)(CGameAnimationType*);
		unsigned __int8 (__fastcall *DetectedByInfravision)(CGameAnimationType*);
		unsigned __int16 (__fastcall *GetCastFrame)(CGameAnimationType*);
		unsigned __int8 (__fastcall *GetColorBlood)(CGameAnimationType*);
		unsigned __int8 (__fastcall *GetColorChunks)(CGameAnimationType*);
		unsigned __int8 (__fastcall *GetListType)(CGameAnimationType*);
		void (__fastcall *SetListType)(CGameAnimationType*, unsigned __int8);
		unsigned __int8 (__fastcall *GetMoveScale)(CGameAnimationType*);
		void (__fastcall *SetMoveScale)(CGameAnimationType*, unsigned __int8);
		void (__fastcall *ResetMoveScale)(CGameAnimationType*);
		unsigned __int8 (__fastcall *GetMoveScaleDefault)(CGameAnimationType*);
		NECK_POINTS (__fastcall *GetNeckOffsets)(CGameAnimationType*, __int16);
		const CRect* (__fastcall *GetEllipseRect)(CGameAnimationType*);
		int (__fastcall *GetPathSmooth)(CGameAnimationType*);
		unsigned __int8 (__fastcall *GetPersonalSpace)(CGameAnimationType*);
		const char* (__fastcall *GetSndArmor)(CGameAnimationType*, char*);
		const char* (__fastcall *GetSndDeath)(CGameAnimationType*, char*);
		const char* (__fastcall *GetSndReady)(CGameAnimationType*, char*);
		const char* (__fastcall *GetSndWalk)(CGameAnimationType*, char*, __int16);
		unsigned int (__fastcall *GetSndWalkFreq)(CGameAnimationType*);
		int (__fastcall *IsFalseColor)(CGameAnimationType*);
		int (__fastcall *IsInvulnerable)(CGameAnimationType*);
		int (__fastcall *IsMirroring)(CGameAnimationType*);
		int (__fastcall *IsBeginningOfSequence)(CGameAnimationType*);
		int (__fastcall *IsEndOfSequence)(CGameAnimationType*);
		int (__fastcall *IsEndOfTwitchSequence)(CGameAnimationType*);
		void (__fastcall *IncrementFrame)(CGameAnimationType*);
		void (__fastcall *DecrementFrame)(CGameAnimationType*);
		void (__fastcall *Render)(CGameAnimationType*, CInfinity*, CVidMode*, const CRect*, const CPoint*, const CPoint*, unsigned int, unsigned int, const CRect*, int, int, int, unsigned __int8, CGameSprite*);
		void (__fastcall *ClearColorEffects)(CGameAnimationType*, unsigned __int8);
		void (__fastcall *ClearColorEffectsAll)(CGameAnimationType*);
		void (__fastcall *SetColorEffect)(CGameAnimationType*, unsigned __int8, unsigned __int8, unsigned int, unsigned __int8);
		void (__fastcall *SetColorEffectAll)(CGameAnimationType*, unsigned __int8, unsigned int, unsigned __int8);
		void (__fastcall *SetColorRange)(CGameAnimationType*, unsigned __int8, unsigned __int8);
		void (__fastcall *SetColorRangeAll)(CGameAnimationType*, unsigned __int8);
		__int16 (__fastcall *SetSequence)(CGameAnimationType*, __int16);
		int (__fastcall *GetHeightOffset)(CGameAnimationType*);
		void (__fastcall *CalculateFxRectMax)(CGameAnimationType*, CRect*, CPoint*, int);
		void (__fastcall *CalculateEllipseRect)(CGameAnimationType*);
		void (__fastcall *SetNeckOffsets)(CGameAnimationType*, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16);
		unsigned __int8 (__fastcall *GetAttackFrameType)(CGameAnimationType*, unsigned __int8, unsigned __int8, unsigned __int8);
		int (__fastcall *GetAboveGround)(CGameAnimationType*);
		__int16 (__fastcall *GetAwakePlayInReverse)(CGameAnimationType*);
		void (__fastcall *SetBrightest)(CGameAnimationType*, unsigned __int8);
		void (__fastcall *SetBrightestDesired)(CGameAnimationType*, unsigned __int8);
		__int16 (__fastcall *GetCastHeight)(CGameAnimationType*);
		void (__fastcall *GetCastingOffset)(CGameAnimationType*, CPoint*);
		unsigned __int8 (__fastcall *GetCurrentSequenceAndFrame)(CGameAnimationType*, __int16*, __int16*);
		unsigned __int8 (__fastcall *GetCurrentResRef)(CGameAnimationType*, CString*, CString*, CString*, CString*);
		void (__fastcall *OverrideAnimation)(CGameAnimationType*, CResRef, int);
		void (__fastcall *Marshal)(CGameAnimationType*, unsigned __int8**, unsigned int*);
		bool (__fastcall *Unmarshal)(CGameAnimationType*, CResRef);

		vtbl() = delete;
	};

	unsigned __int16 m_animationID;
	unsigned __int8 m_moveScale;
	unsigned __int8 m_moveScaleCurrent;
	CRect m_rEllipse;
	int m_nHeightOffset;
	bool m_bUseSpriteShader;
	unsigned __int8 m_colorBlood;
	unsigned __int8 m_colorChunks;
	unsigned int m_nSndFreq;
	const char* m_pSndDeath;
	Array<NECK_POINTS,8> m_neckOffsets;
	Array<CVidBitmap,5> m_combatRounds;
	unsigned __int8 m_personalSpace;
	unsigned __int8 m_walkCount;
	unsigned __int16 m_castFrame;
	unsigned __int8 m_bBrightest;
	unsigned __int8 m_bBrightestDesired;
	unsigned __int8 m_bLightSource;
	CResRef m_soundRef;
	CString m_walkRef;
	Array<CSequenceSoundList,20> m_sequenceRefs;
	int m_bNewPalette;
	CVidBitmap m_newPalette;

	CGameAnimationType() = delete;

	virtual void virtual_Destruct()
	{
	}

	virtual void virtual_CalculateFxRect(CRect*, CPoint*, int)
	{
	}

	virtual void virtual_CalculateGCBoundsRect(CRect*, const CPoint*, const CPoint*, int, int, int)
	{
	}

	virtual void virtual_ChangeDirection(__int16)
	{
	}

	virtual void virtual_EquipArmor(char, unsigned __int8*)
	{
	}

	virtual void virtual_EquipHelmet(const CString*, unsigned __int8*)
	{
	}

	virtual void virtual_EquipShield(const CString*, unsigned __int8*)
	{
	}

	virtual void virtual_EquipWeapon(const CString*, unsigned __int8*, unsigned int, const unsigned __int16*)
	{
	}

	virtual CVidPalette* virtual_GetAnimationPalette(unsigned __int8)
	{
		return *(CVidPalette**)nullptr;
	}

	virtual void virtual_GetAnimationResRef(CString*, unsigned __int8)
	{
	}

	virtual unsigned __int8 virtual_CanLieDown()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual unsigned __int8 virtual_DetectedByInfravision()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual unsigned __int16 virtual_GetCastFrame()
	{
		return *(unsigned __int16*)nullptr;
	}

	virtual unsigned __int8 virtual_GetColorBlood()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual unsigned __int8 virtual_GetColorChunks()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual unsigned __int8 virtual_GetListType()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual void virtual_SetListType(unsigned __int8)
	{
	}

	virtual unsigned __int8 virtual_GetMoveScale()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual void virtual_SetMoveScale(unsigned __int8)
	{
	}

	virtual void virtual_ResetMoveScale()
	{
	}

	virtual unsigned __int8 virtual_GetMoveScaleDefault()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual NECK_POINTS virtual_GetNeckOffsets(__int16)
	{
		return *(NECK_POINTS*)nullptr;
	}

	virtual const CRect* virtual_GetEllipseRect()
	{
		return *(const CRect**)nullptr;
	}

	virtual int virtual_GetPathSmooth()
	{
		return *(int*)nullptr;
	}

	virtual unsigned __int8 virtual_GetPersonalSpace()
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual const char* virtual_GetSndArmor(char*)
	{
		return *(const char**)nullptr;
	}

	virtual const char* virtual_GetSndDeath(char*)
	{
		return *(const char**)nullptr;
	}

	virtual const char* virtual_GetSndReady(char*)
	{
		return *(const char**)nullptr;
	}

	virtual const char* virtual_GetSndWalk(char*, __int16)
	{
		return *(const char**)nullptr;
	}

	virtual unsigned int virtual_GetSndWalkFreq()
	{
		return *(unsigned int*)nullptr;
	}

	virtual int virtual_IsFalseColor()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_IsInvulnerable()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_IsMirroring()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_IsBeginningOfSequence()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_IsEndOfSequence()
	{
		return *(int*)nullptr;
	}

	virtual int virtual_IsEndOfTwitchSequence()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_IncrementFrame()
	{
	}

	virtual void virtual_DecrementFrame()
	{
	}

	virtual void virtual_Render(CInfinity*, CVidMode*, const CRect*, const CPoint*, const CPoint*, unsigned int, unsigned int, const CRect*, int, int, int, unsigned __int8, CGameSprite*)
	{
	}

	virtual void virtual_ClearColorEffects(unsigned __int8)
	{
	}

	virtual void virtual_ClearColorEffectsAll()
	{
	}

	virtual void virtual_SetColorEffect(unsigned __int8, unsigned __int8, unsigned int, unsigned __int8)
	{
	}

	virtual void virtual_SetColorEffectAll(unsigned __int8, unsigned int, unsigned __int8)
	{
	}

	virtual void virtual_SetColorRange(unsigned __int8, unsigned __int8)
	{
	}

	virtual void virtual_SetColorRangeAll(unsigned __int8)
	{
	}

	virtual __int16 virtual_SetSequence(__int16)
	{
		return *(__int16*)nullptr;
	}

	virtual int virtual_GetHeightOffset()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_CalculateFxRectMax(CRect*, CPoint*, int)
	{
	}

	virtual void virtual_CalculateEllipseRect()
	{
	}

	virtual void virtual_SetNeckOffsets(__int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16, __int16)
	{
	}

	virtual unsigned __int8 virtual_GetAttackFrameType(unsigned __int8, unsigned __int8, unsigned __int8)
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual int virtual_GetAboveGround()
	{
		return *(int*)nullptr;
	}

	virtual __int16 virtual_GetAwakePlayInReverse()
	{
		return *(__int16*)nullptr;
	}

	virtual void virtual_SetBrightest(unsigned __int8)
	{
	}

	virtual void virtual_SetBrightestDesired(unsigned __int8)
	{
	}

	virtual __int16 virtual_GetCastHeight()
	{
		return *(__int16*)nullptr;
	}

	virtual void virtual_GetCastingOffset(CPoint*)
	{
	}

	virtual unsigned __int8 virtual_GetCurrentSequenceAndFrame(__int16*, __int16*)
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual unsigned __int8 virtual_GetCurrentResRef(CString*, CString*, CString*, CString*)
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual void virtual_OverrideAnimation(CResRef, int)
	{
	}

	virtual void virtual_Marshal(unsigned __int8**, unsigned int*)
	{
	}

	virtual bool virtual_Unmarshal(CResRef)
	{
		return *(bool*)nullptr;
	}
};

struct CDerivedStatsTemplate
{
	unsigned int m_generalState;
	__int16 m_nMaxHitPoints;
	__int16 m_nArmorClass;
	__int16 m_nACCrushingMod;
	__int16 m_nACMissileMod;
	__int16 m_nACPiercingMod;
	__int16 m_nACSlashingMod;
	__int16 m_nTHAC0;
	__int16 m_nNumberOfAttacks;
	__int16 m_nSaveVSDeath;
	__int16 m_nSaveVSWands;
	__int16 m_nSaveVSPoly;
	__int16 m_nSaveVSBreath;
	__int16 m_nSaveVSSpell;
	__int16 m_nResistFire;
	__int16 m_nResistCold;
	__int16 m_nResistElectricity;
	__int16 m_nResistAcid;
	__int16 m_nResistMagic;
	__int16 m_nResistMagicFire;
	__int16 m_nResistMagicCold;
	__int16 m_nResistSlashing;
	__int16 m_nResistCrushing;
	__int16 m_nResistPiercing;
	__int16 m_nResistMissile;
	__int16 m_nLore;
	__int16 m_nLockPicking;
	__int16 m_nMoveSilently;
	__int16 m_nTraps;
	__int16 m_nPickPocket;
	__int16 m_nFatigue;
	__int16 m_nIntoxication;
	__int16 m_nLuck;
	__int16 m_nTracking;
	unsigned __int16 m_nLevel1;
	unsigned __int16 m_nLevel2;
	unsigned __int16 m_nLevel3;
	__int16 m_nSex;
	__int16 m_nSTR;
	__int16 m_nSTRExtra;
	__int16 m_nINT;
	__int16 m_nWIS;
	__int16 m_nDEX;
	__int16 m_nCON;
	__int16 m_nCHR;
	unsigned int m_nXPValue;
	unsigned int m_nXP;
	unsigned int m_nGold;
	unsigned int m_nMoraleBreak;
	unsigned int m_nMoraleRecoveryTime;
	__int16 m_nReputation;
	__int16 m_nHatedRace;
	int m_nHideInShadows;
	int m_nDetectIllusion;
	int m_nSetTraps;
	__int16 m_nDamageBonus;
	__int16 m_nSpellFailureMage;
	__int16 m_nSpellFailurePriest;
	__int16 m_nSpellDurationModMage;
	__int16 m_nSpellDurationModPriest;
	__int16 m_nTurnUndeadLevel;
	__int16 m_nBackstabDamageMultiplier;
	__int16 m_nLayOnHandsAmount;
	int m_bHeld;
	int m_bPolymorphed;
	int m_bIdentifyMode;
	int m_bEntangle;
	int m_bSanctuary;
	int m_bMinorGlobe;
	int m_bShieldGlobe;
	int m_bGrease;
	int m_bWeb;
	int m_bCasterHold;
	__int16 m_nTranslucent;
	__int16 m_nEncumberance;
	__int16 m_nMissileTHAC0Bonus;
	__int16 m_nMagicDamageResistance;
	__int16 m_nResistPoison;
	__int16 m_nSpellDurationModBard;
	int m_bDoNotJump;
	int m_bAuraCleansing;
	unsigned int m_nCastingType;
	__int16 m_nMentalSpeed;
	__int16 m_nPhysicalSpeed;
	__int16 m_nCastingLevelBonusMage;
	__int16 m_nCastingLevelBonusCleric;
	int m_bSeeInvisible;
	int m_bIgnoreDialogPause;
	int m_nMinHitPoints;
	int m_THAC0BonusRight;
	int m_THAC0BonusLeft;
	int m_DamageBonusRight;
	int m_DamageBonusLeft;
	int m_nStoneSkins;
	int m_nProficiencyBastardSword;
	int m_nProficiencyLongSword;
	int m_nProficiencyShortSword;
	int m_nProficiencyAxe;
	int m_nProficiencyTwoHandedSword;
	int m_nProficiencyKatana;
	int m_nProficiencyScimitarWakisashiNinjaTo;
	int m_nProficiencyDagger;
	int m_nProficiencyWarhammer;
	int m_nProficiencySpear;
	int m_nProficiencyHalberd;
	int m_nProficiencyFlailMorningStar;
	int m_nProficiencyMace;
	int m_nProficiencyQuarterStaff;
	int m_nProficiencyCrossbow;
	int m_nProficiencyLongBow;
	int m_nProficiencyShortBow;
	int m_nProficiencyDart;
	int m_nProficiencySling;
	int m_nProficiencyBlackjack;
	int m_nProficiencyGun;
	int m_nProficiencyMartialArts;
	int m_nProficiency2Handed;
	int m_nProficiencySwordAndShield;
	int m_nProficiencySingleWeapon;
	int m_nProficiency2Weapon;
	int m_nProficiencyClub;
	int m_nExtraProficiency2;
	int m_nExtraProficiency3;
	int m_nExtraProficiency4;
	int m_nExtraProficiency5;
	int m_nExtraProficiency6;
	int m_nExtraProficiency7;
	int m_nExtraProficiency8;
	int m_nExtraProficiency9;
	int m_nExtraProficiency10;
	int m_nExtraProficiency11;
	int m_nExtraProficiency12;
	int m_nExtraProficiency13;
	int m_nExtraProficiency14;
	int m_nExtraProficiency15;
	int m_nExtraProficiency16;
	int m_nExtraProficiency17;
	int m_nExtraProficiency18;
	int m_nExtraProficiency19;
	int m_nExtraProficiency20;
	int m_nPuppetMasterId;
	int m_nPuppetMasterType;
	int m_nPuppetType;
	int m_nPuppetId;
	int m_bCheckForBerserk;
	int m_bBerserkStage1;
	int m_bBerserkStage2;
	int m_nDamageLuck;
	CResRef m_cBardSong;
	CResRef m_cBackStab;
	int m_nVisualRange;
	int m_bExplore;
	int m_bThrullCharm;
	int m_bSummonDisable;
	int m_bSummonDisableAction;
	__int16 m_nHitBonus;
	Array<__int16,11> m_nSpecificDamageBonus;
	Array<__int16,12> m_nSchoolSaveBonus;
	unsigned int m_nKit;
	int m_bForceSurge;
	int m_nSurgeMod;
	int m_bImprovedHaste;
	Array<unsigned int,10> m_nScriptingStates;
	int m_nMeleeTHAC0Bonus;
	int m_nMeleeDamageBonus;
	int m_nMissileDamageBonus;
	int m_bDisableCircle;
	int m_nFistTHAC0Bonus;
	int m_nFistDamageBonus;
	unsigned int m_sClassStringOverrideMixed;
	unsigned int m_sClassStringOverrideLower;
	__int16 m_nClassTypeOverrideMixed;
	__int16 m_nClassTypeOverrideLower;
	int m_bPreventSpellProtectionEffects;
	int m_bImmunityToBackStab;
	int m_nLockPickingMTPBonus;
	int m_nMoveSilentlyMTPBonus;
	int m_nTrapsMTPBonus;
	int m_nPickPocketMTPBonus;
	int m_nHideInShadowsMTPBonus;
	int m_nDetectIllusionMTPBonus;
	int m_nSetTrapsMTPBonus;
	int m_bPreventAISlowDown;
	int m_nExistanceDelayOverride;
	int m_bAnimationOnlyHaste;
	int m_bNoPermanentDeath;
	int m_bImmuneToTurnUndead;
	int m_nChaosShield;
	int m_bNPCBump;
	int m_bUseAnyItem;
	int m_nAssassinate;
	int m_bSexChanged;
	int m_nSpellFailureInnate;
	int m_bImmuneToTracking;
	int m_bDeadMagic;
	int m_bImmuneToTimeStop;
	int m_bImmuneToSequester;
	int m_nStoneSkinsGolem;
	int m_nLevelDrain;
	int m_bDoNotDraw;
	int m_bIgnoreDrainDeath;

	CDerivedStatsTemplate() = delete;
};

struct CDerivedStats : CDerivedStatsTemplate
{
	CImmunitiesProjectile m_cImmunitiesProjectile;
	CImmunitiesEffect m_cImmunitiesEffect;
	CImmunitiesAIType m_cImmunitiesAIType;
	CImmunitiesSpellLevel m_cImmunitiesSpellLevel;
	CImmunitiesWeapon m_cImmunitiesWeapon;
	CSelectiveBonusList m_cToHitBonusList;
	CSelectiveBonusList m_cDamageBonusList;
	CImmunitiesItemEquipList m_cImmunitiesItemEquip;
	CImmunitiesItemTypeEquipList m_cImmunitiesItemTypeEquip;
	CImmunitiesProjectile m_cBounceProjectile;
	CImmunitiesEffect m_cBounceEffect;
	CImmunitiesSpellLevel m_cBounceSpellLevel;
	CImmunitiesSpellLevelDecrementing m_cBounceProjectileLevelDec;
	CImmunitiesSpellLevelDecrementing m_cImmunitiesProjectileLevelDec;
	CImmunitiesSchoolAndSecondary m_cImmunitiesSchool;
	CImmunitiesSchoolAndSecondary m_cImmunitiesSecondaryType;
	CImmunitiesSchoolAndSecondary m_cBounceSchool;
	CImmunitiesSchoolAndSecondary m_cBounceSecondaryType;
	CImmunitiesItemEquipList m_cImmunitiesItemUse;
	CImmunitiesItemTypeEquipList m_cImmunitiesItemTypeUse;
	CImmunitiesSpellList m_cImmunitiesSpell;
	CImmunitiesSpellList m_cBounceSpell;
	CImmunitiesSchoolAndSecondaryDecrementing m_cImmunitiesSchoolLevelDec;
	CImmunitiesSchoolAndSecondaryDecrementing m_cImmunitiesSecondaryTypeLevelDec;
	CImmunitiesSchoolAndSecondaryDecrementing m_cBounceSchoolLevelDec;
	CImmunitiesSchoolAndSecondaryDecrementing m_cBounceSecondaryTypeLevelDec;
	CContingencyList m_cContingencyList;
	CPersistantEffectListRegenerated m_cRegeneratedPersistantEffectList;
	CImmunitiesSpellLevelDecrementing m_cSpellTrapLevelDec;
	CContingencyList m_cSequencerList;
	CColorRanges m_appliedColorRanges;
	CColorEffects m_appliedColorEffects;
	Array<CCreatureFileMemorizedSpellLevel,9> m_memorizedSpellsLevelMage;
	Array<CCreatureFileMemorizedSpellLevel,7> m_memorizedSpellsLevelPriest;
	Array<int,16> m_disabledButtons;
	Array<int,3> m_disabledSpellTypes;
	int m_disableSpells;
	CApplyEffectList m_cExtraMeleeEffects;
	CApplyEffectList m_cExtraRangedEffects;
	CSelectiveBonusList m_cProtectionList;
	CSelectiveWeaponTypeList m_cSelectiveWeaponTypeList;
	CCriticalEntryList m_cCriticalEntryList;
	Array<unsigned int,8> m_spellStates;

	CDerivedStats() = delete;

	typedef void (__thiscall *type_Construct)(CDerivedStats* pThis);
	static type_Construct p_Construct;

	typedef void (__thiscall *type_Destruct)(CDerivedStats* pThis);
	static type_Destruct p_Destruct;

	typedef long (__thiscall *type_GetAtOffset)(CDerivedStats* pThis, short offset);
	static type_GetAtOffset p_GetAtOffset;

	typedef byte (__thiscall *type_GetAverageLevel)(CDerivedStats* pThis, byte nClass);
	static type_GetAverageLevel p_GetAverageLevel;

	typedef int (__thiscall *type_GetCriticalValue)(CDerivedStats* pThis, int leftHand, int itemType, int attackType, int hitOrMiss);
	static type_GetCriticalValue p_GetCriticalValue;

	typedef byte (__thiscall *type_GetPriestLevelCast)(CDerivedStats* pThis, byte nClass);
	static type_GetPriestLevelCast p_GetPriestLevelCast;

	typedef int (__thiscall *type_GetSpellState)(CDerivedStats* pThis, uint bit);
	static type_GetSpellState p_GetSpellState;

	typedef byte (__thiscall *type_GetWizardLevelCast)(CDerivedStats* pThis, byte nClass);
	static type_GetWizardLevelCast p_GetWizardLevelCast;

	void Construct()
	{
		p_Construct(this);
	}

	void Destruct()
	{
		p_Destruct(this);
	}

	long GetAtOffset(short offset)
	{
		return p_GetAtOffset(this, offset);
	}

	byte GetAverageLevel(byte nClass)
	{
		return p_GetAverageLevel(this, nClass);
	}

	int GetCriticalValue(int leftHand, int itemType, int attackType, int hitOrMiss)
	{
		return p_GetCriticalValue(this, leftHand, itemType, attackType, hitOrMiss);
	}

	byte GetPriestLevelCast(byte nClass)
	{
		return p_GetPriestLevelCast(this, nClass);
	}

	int GetSpellState(uint bit)
	{
		return p_GetSpellState(this, bit);
	}

	byte GetWizardLevelCast(byte nClass)
	{
		return p_GetWizardLevelCast(this, nClass);
	}

	int Override_GetSpellState(uint bit);
	int Override_SetSpellState(uint bit);
};

struct CCreatureFileMemorizedSpell
{
	CResRef m_spellId;
	unsigned __int16 m_flags;
	Array<unsigned __int8,2> structureAlignment1;

	CCreatureFileMemorizedSpell() = delete;
};

struct CCreatureFileItem
{
	CResRef m_itemId;
	unsigned __int16 m_wear;
	Array<unsigned __int16,3> m_usageCount;
	unsigned int m_dynamicFlags;

	CCreatureFileItem() = delete;
};

struct CMessageStoreAddItem : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_store;
	CCreatureFileItem m_item;
	unsigned int m_storeFlags;

	CMessageStoreAddItem() = delete;
};

struct CCreatureFileHeader
{
	unsigned int m_name;
	unsigned int m_apparentName;
	unsigned int m_flags;
	unsigned int m_xpValue;
	unsigned int m_xp;
	unsigned int m_gold;
	unsigned int m_generalState;
	__int16 m_hitPoints;
	unsigned __int16 m_maxHitPointsBase;
	unsigned int m_animationType;
	Array<unsigned __int8,7> m_colors;
	unsigned __int8 m_effectVersion;
	CResRef m_portraitSmall;
	CResRef m_portraitLarge;
	unsigned __int8 m_reputation;
	unsigned __int8 m_hideInShadowsBase;
	__int16 m_armorClass;
	__int16 m_armorClassBase;
	__int16 m_armorClassCrushingAdjustment;
	__int16 m_armorClassMissileAdjustment;
	__int16 m_armorClassPiercingAdjustment;
	__int16 m_armorClassSlashingAdjustment;
	__int8 m_toHitArmorClass0Base;
	unsigned __int8 m_numberOfAttacksBase;
	unsigned __int8 m_saveVSDeathBase;
	unsigned __int8 m_saveVSWandsBase;
	unsigned __int8 m_saveVSPolyBase;
	unsigned __int8 m_saveVSBreathBase;
	unsigned __int8 m_saveVSSpellBase;
	__int8 m_resistFireBase;
	__int8 m_resistColdBase;
	__int8 m_resistElectricityBase;
	__int8 m_resistAcidBase;
	__int8 m_resistMagicBase;
	__int8 m_resistMagicFireBase;
	__int8 m_resistMagicColdBase;
	__int8 m_resistSlashingBase;
	__int8 m_resistCrushingBase;
	__int8 m_resistPiercingBase;
	__int8 m_resistMissileBase;
	unsigned __int8 m_detectIllusionBase;
	unsigned __int8 m_setTrapsBase;
	unsigned __int8 m_loreBase;
	unsigned __int8 m_lockPickingBase;
	unsigned __int8 m_moveSilentlyBase;
	unsigned __int8 m_trapsBase;
	unsigned __int8 m_pickPocketBase;
	unsigned __int8 m_fatigue;
	unsigned __int8 m_intoxication;
	__int8 m_luckBase;
	Array<__int8,15> m_proficiencies;
	unsigned __int8 m_bNightmare;
	unsigned __int8 m_nTranslucent;
	__int8 m_repChangeKilled;
	__int8 m_repChangeJoined;
	__int8 m_repChangeKicked;
	unsigned __int8 m_undeadLevel;
	unsigned __int8 m_trackingBase;
	LCharString<32> m_trackingTarget;
	Array<unsigned int,100> m_speech;
	unsigned __int8 m_level1;
	unsigned __int8 m_level2;
	unsigned __int8 m_level3;
	unsigned __int8 m_sex;
	unsigned __int8 m_STRBase;
	unsigned __int8 m_STRExtraBase;
	unsigned __int8 m_INTBase;
	unsigned __int8 m_WISBase;
	unsigned __int8 m_DEXBase;
	unsigned __int8 m_CONBase;
	unsigned __int8 m_CHRBase;
	unsigned __int8 m_morale;
	unsigned __int8 m_moraleBreak;
	unsigned __int8 m_hatedRace;
	unsigned __int16 m_moraleRecoveryTime;
	unsigned __int16 m_mageSpecUpperWord;
	unsigned __int16 m_mageSpecialization;
	CResRef m_scriptOverRide;
	CResRef m_scriptClass;
	CResRef m_scriptRace;
	CResRef m_scriptGeneral;
	CResRef m_scriptDefault;

	CCreatureFileHeader() = delete;
};

struct CBlood
{
	CGameArea* m_pArea;
	CTypedPtrList<CPtrList,CParticle*> m_particleList;
	CTypedPtrList<CPtrList,CParticle*> m_lstSplashParticles;
	CPoint m_refPoint;
	CPoint m_pos;
	int m_posZ;
	__int16 m_nTimeStamp;
	Array<unsigned int,3> m_aColors;
	CRect m_rBounding;
	__int16 m_nDirection;
	unsigned __int16 m_particleType;
	unsigned __int16 m_bloodType;
	int m_nCharHeight;
	unsigned __int8 m_bLeavePool;

	CBlood() = delete;
};

struct CBaldurProjector : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	CResWebm* m_pMovie;
	int bStretchToScreen;
	CFile* mve_file;
	int m_deactivateEngine;
	Array<CKeyInfo,2> m_pVirtualKeys;
	Array<int,2> m_pVirtualKeysFlags;
	CTypedPtrList<CPtrList,CResRef*> m_movieResRef;
	unsigned __int8 m_bSelectEngine;
	unsigned __int8 m_bFirstRender;
	void* m_pCodec;
	int m_nFirstFrameTime;
	CSound m_cSoundOverride;
	CResRef m_cSubtitles;
	CVidFont m_vidFont;
	int m_bDisplayTOBMovie;

	CBaldurProjector() = delete;
};

struct CBaldurMessage
{
	unsigned __int8 m_bInOnObjectAdd;
	unsigned __int8 m_bInOnObjectDelete;
	unsigned __int8 m_bInOnRestAnnounce;
	unsigned __int8 m_bInOnJournalAnnounce;
	unsigned __int8 m_bInOnAreaMapNoteAnnounce;
	unsigned __int8 m_bInOnAnnounceBiography;
	unsigned __int8 m_bInHandleBlockingMessages;
	unsigned __int8 m_bPlayerShutdown;
	CChatBuffer m_cChatBuffer;
	unsigned __int8 m_nSignalQueueSize;
	unsigned __int8 m_nSignalQueueStart;
	unsigned __int8 m_nSignalQueueEnd;
	Array<unsigned __int8,24> m_pnSignalFrom;
	Array<unsigned __int8,24> m_pnSignalType;
	Array<unsigned __int8,24> m_pnSignalData;
	unsigned __int8 m_bDeleteAreaPolling;
	CString m_sDeleteAreaString;
	unsigned int m_dwDeleteAreaTimeout;
	Array<unsigned __int8,6> m_pnDeleteAreaVotes;
	Array<int,6> m_pnDeleteAreaVoters;
	unsigned __int8 m_bCloseSessionPolling;
	unsigned int m_dwCloseSessionTimeout;
	Array<unsigned __int8,6> m_pnCloseSessionVotes;
	Array<int,6> m_pnCloseSessionVoters;
	Array<int,6> m_pRemovedPlayerID;
	unsigned __int8 m_bRemovedPlayerID;
	unsigned __int8 m_bDialogRequestPending;
	unsigned __int8 m_bDialogReplyReturned;
	unsigned __int8 m_bDialogReplyValue;
	int m_nDialogReplyUpdates;
	unsigned __int8 m_bLeaveAreaLuaRequestPending;
	unsigned __int8 m_bLeaveAreaLuaReplyReturned;
	unsigned __int8 m_nLeaveAreaLuaReplyValue;
	unsigned __int8 m_bLeaveAreaNameRequestPending;
	unsigned __int8 m_bLeaveAreaNameReplyReturned;
	unsigned __int8 m_nLeaveAreaNameReplyValue;
	unsigned __int8 m_bMultiplayerSynchClientPending;
	unsigned __int8 m_bMultiplayerSynchClientFinished;
	unsigned __int8 m_bMultiplayerSynchServerPending;
	unsigned __int8 m_bMultiplayerSynchServerFinished;
	unsigned __int8 m_nMultiplayerSynchClientLocation;
	unsigned __int8 m_bVersionControlShutdown;
	CString m_sVersionControlShutdownClientString;
	CString m_sVersionControlShutdownServerString;
	unsigned __int8 m_nVersionControlShutdownReason;
	unsigned int m_dwSignalSecondsToTimeout;
	unsigned __int8 m_bMultiplayerSessionShutdown;
	unsigned __int8 m_bInReputationChange;
	unsigned __int8 m_bInMessageSetDrawPoly;

	CBaldurMessage() = delete;
};

struct CBaldurChitin : CChitin
{
	struct vtbl : CChitin::vtbl
	{
		void (__fastcall *ShutDown_2)(CBaldurChitin*, int, char*, const char*);
		void (__fastcall *UnloadFonts)(CBaldurChitin*);

		vtbl() = delete;
	};

	CInfCursor* m_pObjectCursor;
	CInfGame* m_pObjectGame;
	CDungeonMaster* m_pEngineDM;
	CBaldurProjector* m_pEngineProjector;
	CScreenAI* m_pEngineAI;
	CScreenCharacter* m_pEngineCharacter;
	CScreenCreateChar* m_pEngineCreateChar;
	CScreenCreateParty* m_pEngineCreateParty;
	CScreenInventory* m_pEngineInventory;
	CScreenJournal* m_pEngineJournal;
	CScreenLoad* m_pEngineLoad;
	CScreenMap* m_pEngineMap;
	CScreenOptions* m_pEngineOptions;
	CScreenPriestSpell* m_pEnginePriestSpell;
	CScreenSave* m_pEngineSave;
	CScreenStart* m_pEngineStart;
	CScreenWizSpell* m_pEngineWizSpell;
	CScreenWorld* m_pEngineWorld;
	CScreenStore* m_pEngineStore;
	CScreenMultiPlayer* m_pEngineMultiPlayer;
	CScreenConnection* m_pEngineConnection;
	CScreenWorldMap* m_pEngineWorldMap;
	CScreenChapter* m_pEngineChapter;
	CScreenMovies* m_pEngineMovies;
	CScreenDLC* m_pEngineDLC;
	CTlkTable m_cTlkTable;
	CCacheStatus m_cCachingStatus;
	CScriptCache m_scriptCache;
	CBaldurMessage m_cBaldurMessage;
	CMessageHandler m_cMessageHandler;
	int m_bFontRectOutline;
	unsigned __int8 m_bCDScanDone;
	unsigned __int8 m_bCDFoundDrive;
	CString m_sCDDriveName;
	unsigned __int8 m_bCDMediaInDrive;
	unsigned __int8 m_bCDFoundBaldurCD;
	unsigned __int8 m_bIsAutoStarting;
	int m_bDropPanels;
	int m_bDropCaps;
	int m_bDisableMovies;
	int m_bStartConfig;
	int m_bSuperSpeedAI;
	int m_bFirstRun;
	int m_nInstallType;
	int m_bUseNewGui;
	CVidFont m_preLoadedFont;
	CVidMosaic m_tiledBackground;

	CBaldurChitin() = delete;

	virtual void virtual_ShutDown_2(int, char*, const char*)
	{
	}

	virtual void virtual_UnloadFonts()
	{
	}
};

struct CAreaUserNote
{
	unsigned __int16 m_startX;
	unsigned __int16 m_startY;
	unsigned int m_note;
	unsigned int m_dwflags;
	unsigned int m_id;
	Array<unsigned int,9> m_notUsed;

	CAreaUserNote() = delete;
};

struct CGameAreaNotes
{
	int m_bInitialized;
	CPoint m_ptCellSize;
	CPoint m_ptButtonSize;
	CTypedPtrList<CPtrList,CAreaUserNote*> m_areaNoteList;
	CAreaUserNote m_cAreaNote;
	int m_bAddingNote;
	unsigned int m_nNoteButtonClicked;
	CResRef m_rArea;
	CString m_szBuffer;
	unsigned __int8 m_bNetworkDelete;
	unsigned __int8 m_nCurrentIcon;

	CGameAreaNotes() = delete;

	typedef void (__thiscall *type_UpdateButtonPositions)(CGameAreaNotes* pThis);
	static type_UpdateButtonPositions p_UpdateButtonPositions;

	void UpdateButtonPositions()
	{
		p_UpdateButtonPositions(this);
	}
};

struct CAreaSoundsAndMusic
{
	unsigned int m_dayMusic;
	unsigned int m_nightMusic;
	unsigned int m_battleWinningMusic;
	unsigned int m_battleStandOffMusic;
	unsigned int m_battleLosingMusic;
	unsigned int m_alt1Music0;
	unsigned int m_alt1Music1;
	unsigned int m_alt1Music2;
	unsigned int m_alt1Music3;
	unsigned int m_alt1Music4;
	CResRef m_dayAmbient;
	CResRef m_dayAmbientExtended;
	unsigned int m_dayAmbientVolume;
	CResRef m_nightAmbient;
	CResRef m_nightAmbientExtended;
	unsigned int m_nightAmbientVolume;
	Array<unsigned int,16> m_notUsed;

	CAreaSoundsAndMusic() = delete;
};

struct CAreaFileSoundObject
{
	LCharString<32> m_scriptName;
	unsigned __int16 m_posX;
	unsigned __int16 m_posY;
	unsigned __int16 m_range;
	Array<unsigned __int8,2> structureAlignment1;
	unsigned int m_pitchVariance;
	unsigned __int16 m_volumeVariance;
	unsigned __int16 m_volume;
	Array<CResRef,10> m_soundObject;
	unsigned __int16 m_soundObjectNum;
	Array<unsigned __int8,2> structureAlignment2;
	unsigned int m_period;
	unsigned int m_periodVariance;
	unsigned int m_timeOfDayActive;
	unsigned int m_dwFlags;
	Array<unsigned int,16> m_notUsed;

	CAreaFileSoundObject() = delete;
};

struct CAreaFileRestEncounter
{
	LCharString<32> m_scriptName;
	Array<unsigned int,10> m_randomCreatureString;
	Array<CResRef,10> m_randomCreature;
	unsigned __int16 m_randomCreatureNum;
	unsigned __int16 m_difficulty;
	unsigned int m_lifeSpan;
	unsigned __int16 m_huntingRange;
	unsigned __int16 m_followRange;
	unsigned __int16 m_maxTypeNum;
	unsigned __int16 m_activated;
	unsigned __int16 m_probDay;
	unsigned __int16 m_probNight;
	unsigned __int16 m_wFlags;
	Array<unsigned __int8,10> m_weights;
	Array<unsigned int,11> m_notUsed;

	CAreaFileRestEncounter() = delete;
};

struct CGameArea
{
	struct m_cWalkableRenderCache_t
	{
		int nTriCount;
		int nLineCount;
		CPoint* pVertexArray;
		bool bReady;

		m_cWalkableRenderCache_t() = delete;
	};

	CAreaFileHeader m_header;
	int m_bHeaderExtendedNight;
	CAreaSoundsAndMusic m_headerSound;
	CAreaFileRestEncounter m_headerRestEncounter;
	CTypedPtrList<CPtrList,CAreaFileCharacterEntryPoint*> m_entryPoints;
	unsigned __int8 m_id;
	unsigned __int8 m_nCharacters;
	unsigned __int8 m_nInfravision;
	unsigned __int8 m_bAreaLoaded;
	CResRef m_resref;
	CResRef m_restMovieDay;
	CResRef m_restMovieNight;
	unsigned __int8 m_waterAlpha;
	CResWED* m_pResWED;
	CInfGame* m_pGame;
	int m_nScrollState;
	int m_nKeyScrollState;
	int m_bSelectionSquareEnabled;
	int m_bTravelSquare;
	int m_iPickedOnDown;
	int m_iPicked;
	int m_iPickedTarget;
	int m_bPicked;
	int m_nToolTip;
	CPoint m_mousePos;
	CVidBitmap m_bmLum;
	CVidBitmap* m_pbmLumNight;
	CVidBitmap m_bmHeight;
	CObjectMarker* m_pObjectMarker;
	CObjectMarker* m_pObjectMarkerHealthBar;
	unsigned __int8 m_firstRender;
	CRect m_selectSquare;
	__int16 m_rotation;
	CPoint m_moveDest;
	int m_groupMove;
	Array<unsigned __int8,16> m_terrainTable;
	Array<unsigned __int8,16> m_visibleTerrainTable;
	int m_nAIIndex;
	int m_bInPathSearch;
	unsigned int m_nInitialAreaID;
	unsigned int m_nFirstObject;
	unsigned int m_dwLastProgressRenderTickCount;
	unsigned int m_dwLastProgressMsgTickCount;
	unsigned __int8 m_nRandomMonster;
	__int16 m_nVisibleMonster;
	unsigned __int8 m_bRecentlySaved;
	unsigned int m_nSavedTime;
	CGameAreaNotes m_cGameAreaNotes;
	CInfinity m_cInfinity;
	CSearchBitmap m_search;
	CVisibilityMap m_visibility;
	unsigned __int8* m_pDynamicHeight;
	int m_startedMusic;
	unsigned int m_startedMusicCounter;
	CTypedPtrList<CPtrList,long> m_lVertSort;
	CTypedPtrList<CPtrList,long> m_lVertSortBack;
	CTypedPtrList<CPtrList,long> m_lVertSortFlight;
	CTypedPtrList<CPtrList,long> m_lVertSortUnder;
	CTypedPtrList<CPtrList,long> m_lVertSortAdd;
	CTypedPtrList<CPtrList,long> m_lVertSortBackAdd;
	CTypedPtrList<CPtrList,long> m_lVertSortFlightAdd;
	CTypedPtrList<CPtrList,long> m_lVertSortUnderAdd;
	CTypedPtrList<CPtrList,__POSITION*> m_lVertSortRemove;
	CTypedPtrList<CPtrList,__POSITION*> m_lVertSortBackRemove;
	CTypedPtrList<CPtrList,__POSITION*> m_lVertSortFlightRemove;
	CTypedPtrList<CPtrList,__POSITION*> m_lVertSortUnderRemove;
	CTypedPtrList<CPtrList,CTiledObject*> m_lTiledObjects;
	CTypedPtrList<CPtrList,long> m_lGameTextObjects;
	CTypedPtrList<CPtrList,long> m_lVertSortTransition;
	CPoint m_ptOldViewPos;
	CVariableHash m_variables;
	CVariableHash m_namedCreatures;
	unsigned __int8 m_bPermitNewCharacters;
	__int16 m_nCurrentSong;
	int m_nBattleSongCounter;
	int m_nDamageCounter;
	__int16 m_nScreenFlash;
	__int16 m_nScreenFlashFade;
	unsigned int m_screenFlashRGB;
	CTypedPtrList<CPtrList,CGameAreaClairvoyanceEntry*> m_lClairvoyanceObjects;
	CTypedPtrList<CPtrList,long> m_lContainersNeedingUpdate;
	int m_bAnySpritesInActions;
	int m_nMPSynchCounter;
	unsigned __int8 m_nMPSignalType;
	unsigned __int8 m_nMPSignalData;
	int m_nMPSignalsToSend;
	int m_nEnemyCountWork;
	int m_nEnemyCountLast;
	int m_nEnemyCount2ndLast;
	int m_nEnemyCountSequestered;
	int m_nTrapCountWork;
	int m_nTrapCountLast;
	int m_nTrapCount2ndLast;
	int m_nUnloadCounter;
	int m_bDisplayingHealth;
	CMemINI INIFile;
	CSpawnFile* mpSpawner;
	int m_nCreatureNodeCount;
	CSize m_lightmapRatio;
	CGameArea::m_cWalkableRenderCache_t m_cWalkableRenderCache;
	CSound m_sndAmbientDay;
	CSound m_sndAmbientNight;
	unsigned __int8 m_sndAmbientVolume;
	unsigned __int16 m_sndAmbientDayVolume;
	unsigned __int16 m_sndAmbientNightVolume;

	CGameArea() = delete;

	typedef int (__thiscall *type_GetNearest_Overload_Point)(CGameArea* pThis, CPoint center, const CAIObjectType* type, short range, const byte* terrainTable, int lineOfSight, int seeInvisible, byte nNearest);
	static type_GetNearest_Overload_Point p_GetNearest_Overload_Point;

	typedef int (__thiscall *type_AdjustTarget)(CGameArea* pThis, CPoint start, CPoint* goal, byte personalSpace, short tolerance);
	static type_AdjustTarget p_AdjustTarget;

	typedef int (__thiscall *type_CheckWalkable)(CGameArea* pThis, CPoint* start, CPoint* goal, byte* terrainTable, byte personalSpace, byte bCheckIfExplored);
	static type_CheckWalkable p_CheckWalkable;

	typedef int (__thiscall *type_CheckLOS)(CGameArea* pThis, const CPoint* start, const CPoint* goal, const byte* terrainTable, byte bCheckIfExplored, short nVisualRange);
	static type_CheckLOS p_CheckLOS;

	typedef void (__thiscall *type_GetAllInRange_Overload_Point)(CGameArea* pThis, const CPoint* center, const CAIObjectType* type, short range, const byte* terrainTable, CTypedPtrList<CPtrList,long>* targets, int lineOfSight, int checkForNonSprites);
	static type_GetAllInRange_Overload_Point p_GetAllInRange_Overload_Point;

	typedef void (__thiscall *type_GetAllInRange_Overload_VertListPos)(CGameArea* pThis, __POSITION* posVertList, const CPoint* ptStart, const CAIObjectType* type, short range, const byte* terrainTable, CTypedPtrList<CPtrList,long>* targets, int lineOfSight, int checkForNonSprites);
	static type_GetAllInRange_Overload_VertListPos p_GetAllInRange_Overload_VertListPos;

	typedef void (__thiscall *type_ApplyEffect)(CGameArea* pThis, CGameEffect* effect, int ignoreParty, int useSpecifics, byte specifics, CGameObject* pIgnore);
	static type_ApplyEffect p_ApplyEffect;

	typedef void (__thiscall *type_OnActionButtonClickGround)(CGameArea* pThis, CPoint* pt);
	static type_OnActionButtonClickGround p_OnActionButtonClickGround;

	typedef void (__thiscall *type_ShowMonstersInArea)(CGameArea* pThis, CGameAreaClairvoyanceEntry* pEntry);
	static type_ShowMonstersInArea p_ShowMonstersInArea;

	typedef uint (__thiscall *type_GetTintColor)(CGameArea* pThis, CPoint* cPoint, byte listType);
	static type_GetTintColor p_GetTintColor;

	typedef void (__thiscall *type_OnActivation)(CGameArea* pThis);
	static type_OnActivation p_OnActivation;

	typedef void (__thiscall *type_OnDeactivation)(CGameArea* pThis);
	static type_OnDeactivation p_OnDeactivation;

	typedef void (__thiscall *type_Render)(CGameArea* pThis, CVidMode* pVidMode);
	static type_Render p_Render;

	int Override_AdjustTarget(CPoint start, CPoint* goal, byte personalSpace, short tolerance);
	int Override_GetNearest(int startObject, const CAIObjectType* type, short range, const byte* terrainTable, int checkLOS, int seeInvisible, int ignoreSleeping, byte nNearest, int ignoreDead);
	int Override_GetNearest2(CPoint center, const CAIObjectType* type, short range, const byte* terrainTable, int lineOfSight, int seeInvisible, byte nNearest);

	int GetNearest(CPoint center, const CAIObjectType* type, short range, const byte* terrainTable, int lineOfSight, int seeInvisible, byte nNearest)
	{
		return p_GetNearest_Overload_Point(this, center, type, range, terrainTable, lineOfSight, seeInvisible, nNearest);
	}

	int AdjustTarget(CPoint start, CPoint* goal, byte personalSpace, short tolerance)
	{
		return p_AdjustTarget(this, start, goal, personalSpace, tolerance);
	}

	int CheckWalkable(CPoint* start, CPoint* goal, byte* terrainTable, byte personalSpace, byte bCheckIfExplored)
	{
		return p_CheckWalkable(this, start, goal, terrainTable, personalSpace, bCheckIfExplored);
	}

	int CheckLOS(const CPoint* start, const CPoint* goal, const byte* terrainTable, byte bCheckIfExplored, short nVisualRange)
	{
		return p_CheckLOS(this, start, goal, terrainTable, bCheckIfExplored, nVisualRange);
	}

	void GetAllInRange(const CPoint* center, const CAIObjectType* type, short range, const byte* terrainTable, CTypedPtrList<CPtrList,long>* targets, int lineOfSight, int checkForNonSprites)
	{
		p_GetAllInRange_Overload_Point(this, center, type, range, terrainTable, targets, lineOfSight, checkForNonSprites);
	}

	void GetAllInRange(__POSITION* posVertList, const CPoint* ptStart, const CAIObjectType* type, short range, const byte* terrainTable, CTypedPtrList<CPtrList,long>* targets, int lineOfSight, int checkForNonSprites)
	{
		p_GetAllInRange_Overload_VertListPos(this, posVertList, ptStart, type, range, terrainTable, targets, lineOfSight, checkForNonSprites);
	}

	void ApplyEffect(CGameEffect* effect, int ignoreParty, int useSpecifics, byte specifics, CGameObject* pIgnore)
	{
		p_ApplyEffect(this, effect, ignoreParty, useSpecifics, specifics, pIgnore);
	}

	void OnActionButtonClickGround(CPoint* pt)
	{
		p_OnActionButtonClickGround(this, pt);
	}

	void ShowMonstersInArea(CGameAreaClairvoyanceEntry* pEntry)
	{
		p_ShowMonstersInArea(this, pEntry);
	}

	uint GetTintColor(CPoint* cPoint, byte listType)
	{
		return p_GetTintColor(this, cPoint, listType);
	}

	void OnActivation()
	{
		p_OnActivation(this);
	}

	void OnDeactivation()
	{
		p_OnDeactivation(this);
	}

	void Render(CVidMode* pVidMode)
	{
		p_Render(this, pVidMode);
	}

	void Override_AddClairvoyanceObject(CGameSprite* pSprite, CPoint position, int duration);
	uint Override_GetTintColor(CPoint* cPoint, byte listType);
	void Override_RenderZoomed();
};

struct CAreaFileRandomMonsterSpawningPoint
{
	LCharString<32> m_scriptName;
	unsigned __int16 m_posX;
	unsigned __int16 m_posY;
	Array<CResRef,10> m_randomCreature;
	unsigned __int16 m_randomCreatureNum;
	unsigned __int16 m_difficulty;
	unsigned __int16 m_spawningRate;
	unsigned __int16 m_wFlags;
	unsigned int m_lifeSpan;
	unsigned __int16 m_huntingRange;
	unsigned __int16 m_followRange;
	unsigned __int16 m_maxTypeNum;
	unsigned __int16 m_activated;
	unsigned int m_timeOfDayVisible;
	unsigned __int16 m_probDay;
	unsigned __int16 m_probNight;
	unsigned int m_frequency;
	unsigned int m_countdown;
	Array<unsigned __int8,10> m_weights;
	Array<unsigned __int16,19> m_notUsed;

	CAreaFileRandomMonsterSpawningPoint() = delete;
};

struct CAreaFileContainer
{
	LCharString<32> m_scriptName;
	unsigned __int16 m_posX;
	unsigned __int16 m_posY;
	unsigned __int16 m_containerType;
	unsigned __int16 m_lockDifficulty;
	unsigned int m_dwFlags;
	unsigned __int16 m_trapDetectionDifficulty;
	unsigned __int16 m_trapRemovalDifficulty;
	unsigned __int16 m_trapActivated;
	unsigned __int16 m_trapDetected;
	unsigned __int16 m_posXTrapOrigin;
	unsigned __int16 m_posYTrapOrigin;
	unsigned __int16 m_boundingRectLeft;
	unsigned __int16 m_boundingRectTop;
	unsigned __int16 m_boundingRectRight;
	unsigned __int16 m_boundingRectBottom;
	unsigned int m_startingItem;
	unsigned int m_itemCount;
	CResRef m_script;
	unsigned int m_pickPointStart;
	unsigned __int16 m_pickPointCount;
	unsigned __int16 m_triggerRange;
	LCharString<32> m_ownedBy;
	CResRef m_keyType;
	unsigned int m_breakDifficulty;
	unsigned int m_strNotPickable;
	Array<unsigned int,14> m_notUsed;

	CAreaFileContainer() = delete;
};

struct CAreaFileCharacterEntryPoint
{
	LCharString<32> m_entryName;
	unsigned __int16 m_startX;
	unsigned __int16 m_startY;
	unsigned int m_facing;
	Array<unsigned int,16> m_notUsed;

	CAreaFileCharacterEntryPoint() = delete;
};

struct CAIObjectType
{
	static CAIObjectType* p_NOONE;
	static CAIObjectType* p_ANYONE;
	CString m_name;
	unsigned __int8 m_EnemyAlly;
	unsigned __int8 m_General;
	unsigned __int8 m_Race;
	unsigned __int8 m_Class;
	int m_Instance;
	Array<unsigned __int8,5> m_SpecialCase;
	unsigned __int8 m_Specifics;
	unsigned __int8 m_Gender;
	unsigned __int8 m_Alignment;

	CAIObjectType() = delete;

	typedef void (__thiscall *type_Construct_Overload_Manual)(CAIObjectType* pThis, byte EnemyAlly, byte General, byte Race, byte Class, byte Specifics, byte Gender, byte Alignment, int Instance);
	static type_Construct_Overload_Manual p_Construct_Overload_Manual;

	typedef void (__thiscall *type_Decode)(CAIObjectType* pThis, CGameAIBase* caller);
	static type_Decode p_Decode;

	typedef CGameObject* (__thiscall *type_GetShare)(CAIObjectType* pThis, CGameAIBase* caller, int checkBackList);
	static type_GetShare p_GetShare;

	typedef CGameObject* (__thiscall *type_GetShareType)(CAIObjectType* pThis, CGameAIBase* caller, CGameObjectType type, int checkBackList);
	static type_GetShareType p_GetShareType;

	typedef byte (__thiscall *type_OfType)(const CAIObjectType* pThis, const CAIObjectType* type, int checkForNonSprites, int noNonSprites, int deathMatchAllowance);
	static type_OfType p_OfType;

	typedef void (__thiscall *type_Set)(CAIObjectType* pThis, const CAIObjectType* that);
	static type_Set p_Set;

	typedef bool (__thiscall *type_Equals)(CAIObjectType* pThis, const CAIObjectType* y);
	static type_Equals p_Equals;

	void Construct(byte EnemyAlly, byte General, byte Race, byte Class, byte Specifics, byte Gender, byte Alignment, int Instance)
	{
		p_Construct_Overload_Manual(this, EnemyAlly, General, Race, Class, Specifics, Gender, Alignment, Instance);
	}

	void Decode(CGameAIBase* caller)
	{
		p_Decode(this, caller);
	}

	CGameObject* GetShare(CGameAIBase* caller, int checkBackList)
	{
		return p_GetShare(this, caller, checkBackList);
	}

	CGameObject* GetShareType(CGameAIBase* caller, CGameObjectType type, int checkBackList)
	{
		return p_GetShareType(this, caller, type, checkBackList);
	}

	byte OfType(const CAIObjectType* type, int checkForNonSprites, int noNonSprites, int deathMatchAllowance) const
	{
		return p_OfType(this, type, checkForNonSprites, noNonSprites, deathMatchAllowance);
	}

	void Set(const CAIObjectType* that)
	{
		p_Set(this, that);
	}

	bool operator==(const CAIObjectType* y)
	{
		return p_Equals(this, y);
	}

	void Construct(const CAIObjectType* toCopy)
	{
		m_name.Construct();
		Set(toCopy);
	}

	void Destruct()
	{
		m_name.Destruct();
	}
};

struct CAIAction
{
	__int16 m_actionID;
	CAIObjectType m_actorID;
	CAIObjectType m_acteeID;
	CAIObjectType m_acteeID2;
	int m_specificID;
	int m_specificID2;
	int m_specificID3;
	CString m_string1;
	CString m_string2;
	CPoint m_dest;
	unsigned int m_internalFlags;
	CString m_source;

	CAIAction() = delete;

	typedef void (__thiscall *type_Construct_Overload_ActionID_DestPoint_SpecificID_SpecificID2)(CAIAction* pThis, short actionID, CPoint* dest, int specificID, int sp2);
	static type_Construct_Overload_ActionID_DestPoint_SpecificID_SpecificID2 p_Construct_Overload_ActionID_DestPoint_SpecificID_SpecificID2;

	typedef void (__thiscall *type_Construct_Overload_Copy)(CAIAction* pThis, const CAIAction* that);
	static type_Construct_Overload_Copy p_Construct_Overload_Copy;

	typedef void (__thiscall *type_Destruct)(CAIAction* pThis);
	static type_Destruct p_Destruct;

	typedef CAIAction* (__thiscall *type_AssignmentOperator)(CAIAction* pThis, const CAIAction* y);
	static type_AssignmentOperator p_AssignmentOperator;

	typedef void (__thiscall *type_Decode)(CAIAction* pThis, CGameAIBase* caller);
	static type_Decode p_Decode;

	void Construct(short actionID, CPoint* dest, int specificID, int sp2)
	{
		p_Construct_Overload_ActionID_DestPoint_SpecificID_SpecificID2(this, actionID, dest, specificID, sp2);
	}

	void Construct(const CAIAction* that)
	{
		p_Construct_Overload_Copy(this, that);
	}

	void Destruct()
	{
		p_Destruct(this);
	}

	CAIAction* operator=(const CAIAction* y)
	{
		return p_AssignmentOperator(this, y);
	}

	void Decode(CGameAIBase* caller)
	{
		p_Decode(this, caller);
	}
};

struct CMessageAddAction : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CAIAction m_action;

	CMessageAddAction() = delete;
};

struct CMessageInsertAction : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CAIAction m_action;

	CMessageInsertAction() = delete;
};

struct CSpawn
{
	enum class ePMode : __int32
	{
		POINT_SELECT_RANDOM_SEQUENTIAL = 0,
		POINT_SELECT_SEQUENTIAL = 1,
		POINT_SELECT_INDEXED_SEQUENTIAL = 2,
		POINT_SELECT_EXPLICIT = 3,
	};

	struct vtbl
	{
		void (__fastcall *Destruct)(CSpawn*);

		vtbl() = delete;
	};

	unsigned int Interval;
	CString SectionAlias;
	unsigned int SpawnFlags;
	int DataIsValid;
	CAIObjectType mSearchAI;
	int mSearchQty;
	Array<int,4> mSearchRegion;
	CSpawnVar* mpSearchKeyVar;
	CSpawnVar* mpSearchQtyVar;
	CStringList mCREFiles;
	int mCreateQty;
	CString* mpCreateQtyScope;
	CString* mpCreateQtyLabel;
	CString* mpScriptName;
	unsigned __int8 mEA;
	unsigned __int8 mGeneral;
	unsigned __int8 mRace;
	unsigned __int8 mClass;
	unsigned __int8 mGender;
	unsigned __int8 mSpecifics;
	unsigned __int8 mFaction;
	unsigned __int8 mTeam;
	unsigned __int8 mAlignment;
	CString* mpOverrideScript;
	CString* mpClassScript;
	CString* mpRaceScript;
	CString* mpGeneralScript;
	CString* mpDefaultScript;
	CString* mpAreaScript;
	CString* mpSpecificsScript;
	CStringList mDialogFiles;
	int mDeathGoodModifier;
	int mDeathLawModifier;
	int mDeathLadyModifier;
	int mDeathMurderModifier;
	int Facing;
	CSpawnPointArray mSpawnPointArray;
	CSpawnPoint mSpelectedPoint;
	CSpawn::ePMode mPointSelectMode;
	CString* pPointIndexScope;
	CString* pPointIndexLabel;
	CSpawnPointVar* mpExplicitSpawnPoint;
	CString* pExplicitSpawnFacingScope;
	CString* pExplicitSpawnFacingLabel;
	CSpawnPointVar* mpSpawnPointStorage;
	CString* pSpawnFacingStorageScope;
	CString* pSpawnFacingStorageLabel;
	int mSequentialStartValue;
	unsigned int mTimeOfDay;

	CSpawn() = delete;

	virtual void virtual_Destruct()
	{
	}
};

struct CSelectiveWeaponType
{
	int m_slot;
	CAIObjectType m_type;
	CWeaponIdentification m_weapon;

	CSelectiveWeaponType() = delete;
};

struct CSelectiveBonus
{
	CAIObjectType m_type;
	int m_bonus;

	CSelectiveBonus() = delete;
};

struct CScreenStore : CBaldurEngine
{
	struct vtbl : CBaldurEngine::vtbl
	{
		vtbl() = delete;
	};

	Array<CKeyInfo,98> m_pVirtualKeys;
	Array<int,98> m_pVirtualKeysFlags;
	unsigned __int8 m_bCtrlKeyDown;
	unsigned __int8 m_bShiftKeyDown;
	int m_bCapsLockKeyOn;
	int m_nTopGroupItem;
	CTypedPtrList<CPtrList,CScreenStoreItem*> m_lGroupItems;
	int m_nTopStoreItem;
	CTypedPtrList<CPtrList,CScreenStoreItem*> m_lStoreItems;
	int m_nTopSpellItem;
	CTypedPtrList<CPtrList,CScreenStoreItem*> m_lSpellItems;
	int m_nTopIdentifyItem;
	CTypedPtrList<CPtrList,CScreenStoreItem*> m_lIdentifyItems;
	int m_nTopDrinkItem;
	CResRef m_cResStore;
	CResRef m_cResBag;
	Array<unsigned int,4> m_adwButtonPanelId;
	CStore* m_pStore;
	CStore* m_pBag;
	int m_nStoreCost;
	int m_nGroupCost;
	unsigned int m_dwSpellCost;
	unsigned int m_dwIdentifyCost;
	unsigned int m_dwRoomType;
	CAIObjectType m_cAIProprietor;
	CAIObjectType m_cAICustomer;
	unsigned int m_dwDonationAmount;
	int m_nDrinkRumorIndex;
	int m_nDonateRumorIndex;
	CPtrList m_lPopupStack;
	CItem* m_pHistoryItem;
	int m_bHistoryUseEnabled;
	CResRef m_cResInfoSpell;
	int m_nChatMessageCount;
	int m_nErrorState;
	unsigned int m_strErrorText;
	int m_nNumErrorButtons;
	Array<unsigned int,3> m_strErrorButtonText;
	unsigned __int8 m_nCharisma;
	CVidFont m_preLoadFontRealms;
	CVidFont m_preLoadFontStnSml;
	CVidFont m_preLoadFontTool;
	unsigned int m_nRequesterAmount;
	int m_nRequesterButtonId;
	int m_bStoreIndex;
	int m_bStoreStarted;
	int m_nBagCount;
	float m_fPanStorage;

	CScreenStore() = delete;
};

struct CMessageSetLastObject : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CAIObjectType m_lAttacker;
	unsigned __int16 m_type;

	CMessageSetLastObject() = delete;

	void Override_Run();
};

struct CMessageSetLastAttacker : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CAIObjectType m_lAttacker;

	CMessageSetLastAttacker() = delete;
};

struct CMessageEnterStoreMode : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	CAIObjectType m_cAIProprietor;
	CAIObjectType m_cAICustomer;
	CResRef m_cResStore;

	CMessageEnterStoreMode() = delete;
};

struct CGameObject
{
	struct vtbl
	{
		void (__fastcall *Destruct)(CGameObject*, unsigned int );
		CGameObjectType (__fastcall *GetObjectType)(CGameObject*);
		void (__fastcall *AddToArea)(CGameObject*, CGameArea*, const CPoint*, int, unsigned __int8);
		void (__fastcall *AIUpdate)(CGameObject*);
		const CAIObjectType* (__fastcall *GetAIType)(CGameObject*);
		int (__fastcall *GetTargetId)(CGameObject*);
		void (__fastcall *GetNextWaypoint)(CGameObject*, CPoint*);
		CTypedPtrList<CPtrList,long>::CNode* (__fastcall *GetVertListPos)(CGameObject*);
		VertListType (__fastcall *GetVertListType)(CGameObject*);
		void (__fastcall *SetVertListType)(CGameObject*, unsigned __int8);
		unsigned __int8 (__fastcall *CanSaveGame)(CGameObject*, unsigned int*, int, int);
		unsigned __int8 (__fastcall *CompressTime)(CGameObject*, unsigned int);
		void (__fastcall *DebugDump)(CGameObject*, const CString*, unsigned __int8);
		int (__fastcall *IsOver)(CGameObject*, const CPoint*);
		int (__fastcall *DoesIntersect)(CGameObject*, CRect);
		int (__fastcall *OnSearchMap)(CGameObject*);
		void (__fastcall *OnActionButton)(CGameObject*, const CPoint*);
		void (__fastcall *OnFormationButton)(CGameObject*, const CPoint*);
		void (__fastcall *RemoveFromArea)(CGameObject*);
		void (__fastcall *Render)(CGameObject*, CGameArea*, CVidMode*);
		unsigned __int8 (__fastcall *DoAIUpdate)(CGameObject*, unsigned __int8, int);
		void (__fastcall *SetAIType)(CGameObject*, const CAIObjectType*, int);
		void (__fastcall *SetCursor)(CGameObject*, int);
		void (__fastcall *SetTarget)(CGameObject*, CPoint, int);
		void (__fastcall *SetVertListPos)(CGameObject*, __POSITION*);
		int (__fastcall *EvaluateStatusTrigger)(CGameObject*, const CAITrigger*);

		vtbl() = delete;
	};

	static Array<byte,16>* p_DEFAULT_VISIBLE_TERRAIN_TABLE;
	static Array<byte,16>* p_DEFAULT_TERRAIN_TABLE;
	CGameObjectType m_objectType;
	CPoint m_pos;
	int m_posZ;
	CGameArea* m_pArea;
	__POSITION* m_posVertList;
	VertListType m_listType;
	CAIObjectType m_typeAI;
	int m_id;
	__int16 m_canBeSeen;
	int m_remotePlayerID;
	int m_remoteObjectID;
	unsigned __int8 m_AISpeed;
	unsigned __int8 m_bLocalControl;
	unsigned __int8 m_AIInhibitor;

	CGameObject() = delete;

	typedef byte (__thiscall *type_InControl)(CGameObject* pThis);
	static type_InControl p_InControl;

	byte InControl()
	{
		return p_InControl(this);
	}

	virtual void virtual_Destruct(unsigned int _0)
	{
	}

	virtual CGameObjectType virtual_GetObjectType()
	{
		return *(CGameObjectType*)nullptr;
	}

	virtual void virtual_AddToArea(CGameArea*, const CPoint*, int, unsigned __int8)
	{
	}

	virtual void virtual_AIUpdate()
	{
	}

	virtual const CAIObjectType* virtual_GetAIType()
	{
		return *(const CAIObjectType**)nullptr;
	}

	virtual int virtual_GetTargetId()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_GetNextWaypoint(CPoint*)
	{
	}

	virtual CTypedPtrList<CPtrList,long>::CNode* virtual_GetVertListPos()
	{
		return *(CTypedPtrList<CPtrList,long>::CNode**)nullptr;
	}

	virtual VertListType virtual_GetVertListType()
	{
		return *(VertListType*)nullptr;
	}

	virtual void virtual_SetVertListType(unsigned __int8)
	{
	}

	virtual unsigned __int8 virtual_CanSaveGame(unsigned int*, int, int)
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual unsigned __int8 virtual_CompressTime(unsigned int)
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual void virtual_DebugDump(const CString*, unsigned __int8)
	{
	}

	virtual int virtual_IsOver(const CPoint*)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_DoesIntersect(CRect)
	{
		return *(int*)nullptr;
	}

	virtual int virtual_OnSearchMap()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_OnActionButton(const CPoint*)
	{
	}

	virtual void virtual_OnFormationButton(const CPoint*)
	{
	}

	virtual void virtual_RemoveFromArea()
	{
	}

	virtual void virtual_Render(CGameArea*, CVidMode*)
	{
	}

	virtual unsigned __int8 virtual_DoAIUpdate(unsigned __int8, int)
	{
		return *(unsigned __int8*)nullptr;
	}

	virtual void virtual_SetAIType(const CAIObjectType*, int)
	{
	}

	virtual void virtual_SetCursor(int)
	{
	}

	virtual void virtual_SetTarget(CPoint, int)
	{
	}

	virtual void virtual_SetVertListPos(__POSITION*)
	{
	}

	virtual int virtual_EvaluateStatusTrigger(const CAITrigger*)
	{
		return *(int*)nullptr;
	}
};

struct CGameChunk : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	Array<unsigned __int8,16> m_visibleTerrainTable;
	CGameAnimation m_animation;
	int m_animationRunning;
	CPoint m_posDelta;
	int m_posZDelta;
	unsigned __int8 m_doBounce;
	unsigned __int8 m_duration;
	unsigned __int8 m_durationFade;
	CSound m_sound;

	CGameChunk() = delete;
};

struct CGameFireball3d : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	Array<unsigned __int8,16> m_terrainTable;
	Array<unsigned __int8,16> m_visibleTerrainTable;
	unsigned __int16 m_animationID;
	unsigned __int16 m_animationIDStatic;
	Array<unsigned __int8,7> m_colorRangeValues;
	unsigned __int16 m_ringGranularity;
	CVidCell m_spriteSplashVidCell;
	CVidPalette m_spriteSplashPalette;
	__int16 m_holdDuration;
	int m_radius;
	int m_speed;
	unsigned __int8 m_duration;
	unsigned __int8 m_collision;
	CSize m_ellipseSize;
	unsigned __int8* m_pPlacementGrid;
	CPoint m_nEllipse;
	CRect* m_pEllipse;
	unsigned __int8* m_flagEllipse;
	CSound m_sndExplosion;
	CString m_sSoundTemporal;
	int m_bCenterSoundLooping;
	int m_bSplashGlow;
	int m_bBrightest;
	int m_bRingTemporals;
	int m_bInteriorTemporals;
	int m_bRandomSpeed;
	int m_bPalettedRing;
	int m_bPalettedArea;
	int m_bCone;
	unsigned __int16 m_coneSize;
	CPoint m_posEdge;
	int m_bNewPalette;
	CVidBitmap m_newPalette;
	CResRef m_fireBallArea;
	CResRef m_fireBallRing;
	unsigned __int16 m_projectileType;
	int m_bPermanent;
	int m_bCanSave;

	CGameFireball3d() = delete;
};

struct CVisualEffect : CGameObject, CVisualEffectBase
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	CTypedPtrList<CPtrList,long*> m_activeAnimations;
	CTypedPtrList<CPtrList,CVEFEvent*> m_timedEvents;
	CTypedPtrList<CPtrList,CVEFEvent*> m_triggeredEvents;
	CPoint m_ptTargetPos;
	int m_nTargetId;
	CPoint m_posExact;
	CPoint m_posOld;
	int m_nExistanceCounter;
	int m_nDirection;
	int m_nNewDirection;
	CPoint m_posDelta;
	Array<unsigned __int8,16> m_terrainTable;
	CStringList* pList;
	__POSITION* m_listPos;
	int m_startedList;
	unsigned int m_renderMask;

	CVisualEffect() = delete;

	typedef int (*type_Load)(CString* name, CGameArea* pArea, CPoint* start, int targetId, const CPoint* targetPos, int height, int linkToObject, int speed);
	static type_Load p_Load;

	static int Load(CString* name, CGameArea* pArea, CPoint* start, int targetId, const CPoint* targetPos, int height, int linkToObject, int speed)
	{
		return p_Load(name, pArea, start, targetId, targetPos, height, linkToObject, speed);
	}
};

struct CVEFVidCell : CGameObject, CVEFVidCellBase
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	CVidCell* m_cVidCell;
	CVidCell* m_cShadowVidCell;
	CVidPalette m_palette;
	CVidBitmap m_newPalette;
	int m_done;
	int m_newDirection;
	Array<unsigned __int8,16> m_terrainTable;
	CSound m_sound;
	CVidCell* m_cAlphaBam;
	unsigned __int8 m_level;
	unsigned __int8 m_nCurSound;
	unsigned int m_renderMask;
	unsigned int m_renderType;
	unsigned int m_myRenderMask;
	int m_priority;

	CVEFVidCell() = delete;
};

struct CSparkleCluster : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	CVidMode* m_pVidMode;
	CTypedPtrList<CPtrList,CParticle*> m_particleList;
	unsigned int m_colorStart;
	unsigned int m_colorFade1;
	unsigned int m_colorFade2;
	unsigned int m_colorFade3;
	unsigned int m_colorFade4;
	unsigned __int8 m_fade1Height;
	unsigned __int8 m_fade2Height;
	unsigned __int8 m_fade3Height;
	unsigned __int8 m_fade4Height;
	CRect m_rBounding;
	unsigned __int16 m_wType;
	unsigned int m_nTimer;
	unsigned __int16 m_nConjureDuration;
	CPoint m_explosionDir;
	int m_nGravity;

	CSparkleCluster() = delete;
};

struct CProjectile : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		void (__fastcall *Fire)(CProjectile*, CGameArea*, int, int, CPoint, int, __int16);
		void (__fastcall *OnArrival)(CProjectile*);
		void (__fastcall *RemoveSelf)(CProjectile*);
		void (__fastcall *DeliverEffects)(CProjectile*);
		void (__fastcall *CallBack)(CProjectile*);
		unsigned int (__fastcall *GetDefaultRenderFlags)(CProjectile*);
		void (__fastcall *SetDefaultRenderFlags)(CProjectile*, unsigned int);
		int (__fastcall *SaveProjectile)(CProjectile*);
		void (__fastcall *Marshal)(CProjectile*, SProjectileWrapper*);
		CAIObjectType* (__fastcall *GetTargetType)(CProjectile*, CAIObjectType*);
		void (__fastcall *SetTargetType)(CProjectile*, const CAIObjectType*);
		void (__fastcall *GetPreview)(CProjectile*, CGameArea*);

		vtbl() = delete;
	};

	unsigned __int16 m_projectileType;
	unsigned __int8 m_addToListType;
	__int16 m_speed;
	int m_sourceId;
	int m_targetId;
	int m_callBackProjectile;
	CGameEffectList m_effectList;
	__int16 m_nType;
	__int16 m_nFileType;
	CPoint m_posExact;
	CPoint m_posDelta;
	CPoint m_startDelta;
	CPoint m_minRandomSpeed;
	CPoint m_maxRandomSpeed;
	int m_startSpeed;
	CPoint m_posDest;
	Array<unsigned __int8,16> m_terrainTable;
	unsigned __int16 m_decAmmount;
	int m_bSparkleTrail;
	unsigned int m_defaultRenderFlags;
	int m_bIgnoreTarget;
	CSound m_sound;
	CResRef m_fireSoundRef;
	int m_loopFireSound;
	CResRef m_arrivalSoundRef;
	int m_loopArrivalSound;
	unsigned __int8 m_bHasHeight;
	__int16 m_nDeltaZ;
	__int16 m_nDeltaZLast;
	int m_nOrigDistance;
	CPoint m_ptBamSize;
	int m_dwFlags;
	int m_maxBounces;
	CString m_visualEffectRef;
	int m_visualEffect;
	__int16 m_maxDuration;
	__int16 m_lanceWidth;
	unsigned int m_extFlags;
	unsigned int m_strRef;
	unsigned int m_color;
	unsigned __int16 m_colorSpeed;
	unsigned __int16 m_shake;
	unsigned __int16 m_IDSValue1;
	unsigned __int16 m_IDSType1;
	unsigned __int16 m_IDSValue2;
	unsigned __int16 m_IDSType2;
	CResRef m_failureSpell;
	CResRef m_successSpell;
	int m_ignoreDamage;

	CProjectile() = delete;

	typedef CProjectile* (*type_DecodeProjectile)(ushort wProjectileType, CGameAIBase* pSprite);
	static type_DecodeProjectile p_DecodeProjectile;

	typedef void (*type_GetStart)(int id, CPoint* start, byte bCastOffset);
	static type_GetStart p_GetStart;

	typedef void (__thiscall *type_AddEffect)(CProjectile* pThis, CGameEffect* effect);
	static type_AddEffect p_AddEffect;

	typedef void (__thiscall *type_ClearEffects)(CProjectile* pThis);
	static type_ClearEffects p_ClearEffects;

	typedef int (__thiscall *type_DetermineHeight)(CProjectile* pThis, CGameObject* pCaster);
	static type_DetermineHeight p_DetermineHeight;

	static CProjectile* DecodeProjectile(ushort wProjectileType, CGameAIBase* pSprite)
	{
		return p_DecodeProjectile(wProjectileType, pSprite);
	}

	static void GetStart(int id, CPoint* start, byte bCastOffset)
	{
		p_GetStart(id, start, bCastOffset);
	}

	void AddEffect(CGameEffect* effect)
	{
		p_AddEffect(this, effect);
	}

	void ClearEffects()
	{
		p_ClearEffects(this);
	}

	int DetermineHeight(CGameObject* pCaster)
	{
		return p_DetermineHeight(this, pCaster);
	}

	virtual void virtual_Fire(CGameArea*, int, int, CPoint, int, __int16)
	{
	}

	virtual void virtual_OnArrival()
	{
	}

	virtual void virtual_RemoveSelf()
	{
	}

	virtual void virtual_DeliverEffects()
	{
	}

	virtual void virtual_CallBack()
	{
	}

	virtual unsigned int virtual_GetDefaultRenderFlags()
	{
		return *(unsigned int*)nullptr;
	}

	virtual void virtual_SetDefaultRenderFlags(unsigned int)
	{
	}

	virtual int virtual_SaveProjectile()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_Marshal(SProjectileWrapper*)
	{
	}

	virtual CAIObjectType* virtual_GetTargetType()
	{
		return *(CAIObjectType**)nullptr;
	}

	virtual void virtual_SetTargetType(const CAIObjectType*)
	{
	}

	virtual void virtual_GetPreview(CGameArea*)
	{
	}
};

struct CProjectileTravelDoor : CProjectile
{
	struct vtbl : CProjectile::vtbl
	{
		vtbl() = delete;
	};

	CVidCell m_animation;
	CVidBitmap m_newPalette;
	unsigned int m_dwRenderFlags;
	unsigned __int8 m_bNewPalette;
	unsigned __int8 m_transparency;
	CString m_animationStr;
	unsigned __int8 m_nState;

	CProjectileTravelDoor() = delete;
};

struct CProjectileSpellHit : CProjectile
{
	struct vtbl : CProjectile::vtbl
	{
		vtbl() = delete;
	};

	CVidCell m_animation;
	CVidBitmap m_newPalette;
	unsigned int m_dwRenderFlags;
	unsigned __int8 m_bNewPalette;
	unsigned __int8 m_transparency;

	CProjectileSpellHit() = delete;
};

struct CProjectileAmbiant : CProjectileSpellHit
{
	struct vtbl : CProjectileSpellHit::vtbl
	{
		vtbl() = delete;
	};

	CProjectileAmbiant() = delete;
};

struct CProjectileSkyStrike : CProjectile
{
	struct vtbl : CProjectile::vtbl
	{
		vtbl() = delete;
	};

	CVidCell m_animation;
	CVidPalette m_palette;
	int m_bGlow;
	unsigned __int16 m_duration;

	CProjectileSkyStrike() = delete;
};

struct CProjectileInstant : CProjectile
{
	struct vtbl : CProjectile::vtbl
	{
		vtbl() = delete;
	};

	CProjectileInstant() = delete;
};

struct CProjectileCallLightning : CProjectileInstant
{
	struct vtbl : CProjectileInstant::vtbl
	{
		vtbl() = delete;
	};

	CProjectileCallLightning() = delete;
};

struct CProjectileCastingGlow : CProjectile
{
	struct vtbl : CProjectile::vtbl
	{
		vtbl() = delete;
	};

	CVidCell m_animation;
	CVidBitmap m_newPalette;
	unsigned int m_dwRenderFlags;
	unsigned __int8 m_bNewPalette;
	unsigned __int8 m_transparency;
	unsigned __int8 m_duration;
	unsigned __int8 m_delay;

	CProjectileCastingGlow() = delete;
};

struct CProjectileBAM : CProjectile
{
	struct vtbl : CProjectile::vtbl
	{
		void (__fastcall *Move)(CProjectileBAM*, CPoint);

		vtbl() = delete;
	};

	CVidCell* m_currentVidCell;
	CVidCell* m_shadowVidCell;
	CVidPalette m_palette;
	int m_tint;
	int m_height;
	int m_glow;
	CSize m_glowSize;
	__int16 m_glowIntensity;
	int m_shadow;
	__int16 m_numDirections;
	__int16 m_direction;
	__int16 m_newDirection;
	int m_render;
	CVidBitmap m_newPalette;
	unsigned __int8 m_bNewPalette;
	unsigned __int8 m_bDuration;
	int m_bSmoke;
	unsigned __int8 m_smokePeriod;
	Array<unsigned __int8,7> m_smokeColorRange;
	unsigned __int8 m_smokeCount;
	unsigned __int16 m_smokeAnimationCode;
	CResRef m_cPuffEffect1;
	CResRef m_cPuffEffect2;
	CResRef m_cPuffEffect3;
	unsigned __int16 m_nPuff1Spacing;
	unsigned __int16 m_nPuff2Spacing;
	unsigned __int16 m_nPuff3Spacing;
	unsigned int m_dwPuffFlags;
	int m_puffCounter;
	CList<long,long> m_lstTargets;

	CProjectileBAM() = delete;

	virtual void virtual_Move(CPoint)
	{
	}
};

struct CProjectileArea : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_resref;
	__int16 m_explosionRange;
	__int16 m_triggerRange;
	unsigned __int16 m_secondaryProjectile;
	__int16 m_nRepetitionCount;
	int m_bReachedDestination;
	__int16 m_nDelay;
	__int16 m_nDelayCount;
	int m_bDetonateOnlyIfTargets;
	CAIObjectType m_targetType;
	unsigned __int8 m_fireBallType;
	int m_bSparkleExplosion;
	unsigned __int16 m_sparkleExplosionProjectile;
	int m_bDelayedTrigger;
	int m_bChunksExplosion;
	int m_checkForNonSprites;
	int m_centerBam;
	unsigned __int16 m_explodeId;
	CResRef m_explosionSound;
	unsigned __int8 m_ringColor;
	int m_bVVCAtCenter;
	CResRef m_centerVVC;
	int m_bConeFromCaster;
	unsigned __int16 m_coneSize;
	int m_bIgnoreLOS;
	__int8 m_portraitNum;
	int m_bResolvePortraitNum;
	int m_centerBamWait;
	int m_forceInitialWait;
	int m_oneTargetOnly;
	unsigned int m_targetCount;
	unsigned int m_hpLimit;
	unsigned int m_animationID;
	unsigned int m_animationIDStatic;
	CResRef m_fireBallSound;
	CResRef m_fireBallArea;
	CResRef m_fireBallRing;
	unsigned int m_fireBallFlags;
	unsigned __int16 m_granularity;
	unsigned __int16 m_granDivider;
	unsigned __int16 m_childCount;
	int m_bPointsInited;
	Array<CPoint,4> m_points;
	CPoint m_initialVector;
	unsigned __int16 m_startingAngle;

	CProjectileArea() = delete;
};

struct CProjectileSkyStrikeBAM : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	CProjectileSkyStrikeBAM() = delete;
};

struct CProjectileSegment : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		void (__fastcall *Fire_2)(CProjectileSegment*, CGameArea*, const CPoint*, int);

		vtbl() = delete;
	};

	__int16 m_counter;

	CProjectileSegment() = delete;

	virtual void virtual_Fire_2(CGameArea*, const CPoint*, int)
	{
	}
};

struct CProjectileScorcher : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	unsigned __int8 m_lifeSpan;
	unsigned __int8 m_nSegments;
	int m_deltaZ;
	unsigned __int8 m_bGlow;

	CProjectileScorcher() = delete;
};

struct CProjectileNewScorcher : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		void (__fastcall *ApplyEffectsToArea)(CProjectileNewScorcher*);
		void (__fastcall *ApplyEffectsToTarget)(CProjectileNewScorcher*, int*, bool);

		vtbl() = delete;
	};

	unsigned __int8 m_nSegments;
	int m_deltaZ;
	Array<int,64> itsAffectedCreatures;
	int itsNumAffectedCreatures;
	int itsAIUpdateCounter;
	int itsApplyEffectsInterval;
	int itsClearAffectedCreaturesInterval;
	int itsTargetID;

	CProjectileNewScorcher() = delete;

	virtual void virtual_ApplyEffectsToArea()
	{
	}

	virtual void virtual_ApplyEffectsToTarget(int*, bool)
	{
	}
};

struct CProjectileMushroom : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		void (__fastcall *Fire_2)(CProjectileMushroom*, CGameArea*, CPoint);

		vtbl() = delete;
	};

	CProjectileMushroom() = delete;

	virtual void virtual_Fire_2(CGameArea*, CPoint)
	{
	}
};

struct CProjectileMulti : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	CTypedPtrList<CPtrList,CProjectile*> m_projectiles;

	CProjectileMulti() = delete;
};

struct CProjectileMagicMissileMulti : CProjectileMulti
{
	struct vtbl : CProjectileMulti::vtbl
	{
		vtbl() = delete;
	};

	CProjectileMagicMissileMulti() = delete;
};

struct CProjectileLightningBounce : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	int m_lifeSpan;

	CProjectileLightningBounce() = delete;
};

struct CProjectileLightningBoltGround : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	int m_maxBounces;

	CProjectileLightningBoltGround() = delete;
};

struct CProjectileLightningBolt : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	CProjectileLightningBolt() = delete;
};

struct CProjectileInvisibleTravelling : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	CProjectileInvisibleTravelling() = delete;
};

struct CProjectileFireHands : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_counter;

	CProjectileFireHands() = delete;
};

struct CProjectileFall : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	int m_sideMove;
	int m_nSideSpeed;
	int m_bAreaEffect;
	__int16 m_nAreaRange;
	CAIObjectType m_targetType;

	CProjectileFall() = delete;
};

struct CProjectileConeOfCold : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_counter;

	CProjectileConeOfCold() = delete;
};

struct CProjectileColorSpray : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_counter;

	CProjectileColorSpray() = delete;
};

struct CProjectileChain : CProjectileBAM
{
	struct vtbl : CProjectileBAM::vtbl
	{
		vtbl() = delete;
	};

	__int16 m_numProjectile;
	__int16 m_nDelay;
	int m_bOriginCaster;
	unsigned __int16 m_secondaryProjectileType;
	CProjectile* m_carrierProjectile;
	int m_carrierArrived;
	CAIObjectType m_targetType;
	int m_nHeight;
	__int16 m_nType;
	int m_bUseLineOfSight;
	__int16 m_nDelayCount;

	CProjectileChain() = delete;
};

struct CProjectileLightningStorm : CProjectileChain
{
	struct vtbl : CProjectileChain::vtbl
	{
		vtbl() = delete;
	};

	CProjectileLightningStorm() = delete;
};

struct CObjectMarker : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	CList<long,long> m_lstObjectIds;
	bool m_bHealthBarMarker;

	CObjectMarker() = delete;
};

struct CGameText : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	int m_nWidth;
	CVidFont m_textFont;
	int m_nDuration;
	unsigned __int16 m_nBeginFade;
	CString m_sText;
	int m_iTarget;
	CGameObject* m_pTarget;

	CGameText() = delete;

	void Override_Render(CGameArea* pArea, CVidMode* pVidMode);
};

struct CGameTemporal : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	Array<unsigned __int8,16> m_visibleTerrainTable;
	CGameAnimation m_animation;
	int m_animationRunning;
	CPoint m_posExact;
	CPoint m_posDelta;
	__int16 m_duration;
	unsigned __int8 m_durationFade;
	unsigned __int8 m_collision;
	CSound m_sound;
	int m_bPermanent;
	int m_bAllowSave;
	unsigned __int16 m_projectileType;

	CGameTemporal() = delete;
};

struct CGameStatic : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	CAreaFileStaticObject m_header;
	CVidCell m_vidCell;
	CResWebm* m_pMovie;
	CResPVR* m_pImage;
	int m_bRender;
	CSize m_size;
	CTypedPtrList<CPtrList,CVidCell*> m_secondaryVidCellList;
	int m_bNewPalette;
	CVidBitmap m_newPalette;

	CGameStatic() = delete;
};

struct CGameSpawning : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	CAreaFileRandomMonsterSpawningPoint m_spawningObject;
	Array<unsigned __int8,16> m_terrainTable;
	Array<unsigned __int8,16> m_visibleTerrainTable;
	int m_nTrackingCounter;
	unsigned int m_weightSum;

	CGameSpawning() = delete;
};

struct CGameSound : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		vtbl() = delete;
	};

	CAreaFileSoundObject m_soundObject;
	CSound m_looping;
	int m_bLoopPlaying;
	int m_period;
	int m_periodCount;
	unsigned __int8 m_currentSound;
	unsigned int m_timeOfDayActive;

	CGameSound() = delete;
};

struct CAITrigger
{
	__int16 m_triggerID;
	int m_specificID;
	CAIObjectType m_triggerCause;
	int m_flags;
	int m_specific2;
	int m_specific3;
	CString m_string1;
	CString m_string2;

	CAITrigger() = delete;

	typedef byte (__thiscall *type_OfType)(CAITrigger* pThis, const CAITrigger* trigger);
	static type_OfType p_OfType;

	typedef void (__thiscall *type_Construct_Overload_Copy)(CAITrigger* pThis, const CAITrigger* trigger);
	static type_Construct_Overload_Copy p_Construct_Overload_Copy;

	byte OfType(const CAITrigger* trigger)
	{
		return p_OfType(this, trigger);
	}

	void Construct(const CAITrigger* trigger)
	{
		p_Construct_Overload_Copy(this, trigger);
	}

	void Construct(short triggerID, int specific)
	{
		m_triggerID = triggerID;
		m_specificID = specific;
		m_triggerCause.Construct(0, 0, 0, 0, 0, 0, 0, -1);
		m_flags = 0;
		m_specific2 = 0;
		m_specific3 = 0;
		m_string1.Construct();
		m_string2.Construct();
	}
};

struct CMessageSetTrigger : CMessage
{
	struct vtbl : CMessage::vtbl
	{
		vtbl() = delete;
	};

	static void* VFTable;
	CAITrigger m_trigger;

	CMessageSetTrigger() = delete;

	void Construct(const CAITrigger* trigger, int caller, int target)
	{
		*reinterpret_cast<void**>(this) = VFTable;
		m_targetId = target;
		m_sourceId = caller;
		m_trigger.Construct(trigger);
	}
};

struct CGameAIBase : CGameObject
{
	struct vtbl : CGameObject::vtbl
	{
		void (__fastcall *ClearActions)(CGameAIBase*, int);
		void (__fastcall *UpdateTarget)(CGameAIBase*, CGameObject*);
		void (__fastcall *AddAction)(CGameAIBase*, const CAIAction*);
		void (__fastcall *AddEffect)(CGameAIBase*, CGameEffect*, unsigned __int8, int, int);
		void (__fastcall *ClearAI)(CGameAIBase*, unsigned __int8);
		void (__fastcall *DoAction)(CGameAIBase*);
		__int16 (__fastcall *ExecuteAction)(CGameAIBase*);
		void (__fastcall *InsertAction)(CGameAIBase*, const CAIAction*);
		void (__fastcall *ProcessAI)(CGameAIBase*);
		void (__fastcall *SetCurrAction)(CGameAIBase*, const CAIAction*);
		void (__fastcall *SetScript)(CGameAIBase*, __int16, CAIScript*);
		__int16 (__fastcall *GetVisualRange)(CGameAIBase*);
		__int16 (__fastcall *GetAttackRange)(CGameAIBase*);
		byte* (__fastcall *GetVisibleTerrainTable)(CGameAIBase*);
		const unsigned __int8* (__fastcall *GetTerrainTable)(CGameAIBase*);
		int (__fastcall *QuickDecode)(CGameAIBase*, CAITrigger*, CGameSprite**);
		__int16 (__fastcall *GetHelpRange)(CGameAIBase*);
		void (__fastcall *ApplyTriggers)(CGameAIBase*);
		void (__fastcall *AutoPause)(CGameAIBase*, unsigned int);
		int (__fastcall *GetCanSeeInvisible)(CGameAIBase*);
		void (__fastcall *OnActionRemoval)(CGameAIBase*, CAIAction*);
		CRect* (__fastcall *GetBounding)(CGameAIBase*, CRect*);

		vtbl() = delete;
	};

	CAIObjectType m_lAttacker;
	int m_lAttackStyle;
	CAIObjectType m_lOrderedBy;
	CAIObjectType m_protecting;
	CAIObjectType m_protector;
	CAIObjectType m_lTargeted;
	CAIObjectType m_lHitter;
	CAIObjectType m_lHelp;
	CAIObjectType m_lTrigger;
	CAIObjectType m_lSeen;
	CAIObjectType m_lTalkedTo;
	CAIObjectType m_lHeard;
	CAIObjectType m_lSummonedBy;
	CAIObjectType m_lKilled;
	CAIObjectType m_lEnteredBy;
	CAIObjectType m_lAttackerSent;
	CAIObjectType m_lOrderedBySent;
	CAIObjectType m_protectingSent;
	CAIObjectType m_protectorSent;
	CAIObjectType m_lTargetedSent;
	CAIObjectType m_lHitterSent;
	CAIObjectType m_lHelpSent;
	CAIObjectType m_lTriggerSent;
	CAIObjectType m_lSeenSent;
	CAIObjectType m_lTalkedToSent;
	CAIObjectType m_lHeardSent;
	CAIObjectType m_lSummonedBySent;
	CAIObjectType m_lKilledSent;
	CAIScript* m_overrideScript;
	CAIScript* m_areaScript;
	CAIScript* m_specificsScript;
	CAIScript* m_classScript;
	CAIScript* m_raceScript;
	CAIScript* m_generalScript;
	CAIScript* m_defaultScript;
	CAIScript* m_achievementScript;
	CTypedPtrList<CPtrList,CAIAction*> m_queuedActions;
	CTypedPtrList<CPtrList,CAITrigger*> m_pendingTriggers;
	unsigned int m_PAICallCounter;
	unsigned int m_PAICallCounterNoMod;
	CTypedPtrList<CPtrList,CGameTimer*> m_timers;
	__int16 m_curResponseNum;
	__int16 m_curResponseSetNum;
	__int16 m_curScriptNum;
	int m_interrupt;
	__int16 m_actionCount;
	int m_bJustAttacked;
	CAIAction m_curAction;
	int m_nExpectedProcessPendingTriggersCalls;
	__int16 m_nMissedProcessPendingTriggerCalls;
	__int16 m_nAlertnessPeriod;
	LCharString<32> m_scriptName;
	int m_inCutScene;
	int m_firstCall;
	int m_forceActionPick;
	int m_randValue;
	unsigned __int8 m_reactionRoll;
	__int16 m_nLastActionReturn;
	unsigned __int8 m_nVisualRange;
	unsigned int m_iGameText;
	int m_bInActionExecution;
	int m_bNewTrigger;
	int m_triggerSwitch;
	int m_bNoInterrupt;
	int m_bDisableAI;
	CSound m_forcePauseSound;
	int m_nServerLastObjectSynchDelay;
	CAITrigger triggerOverride;

	CGameAIBase() = delete;

	typedef void (__thiscall *type_ApplyEffectToParty)(CGameAIBase* pThis, CGameEffect* effect);
	static type_ApplyEffectToParty p_ApplyEffectToParty;

	typedef short (__thiscall *type_ForceSpell)(CGameAIBase* pThis, CGameSprite* target);
	static type_ForceSpell p_ForceSpell;

	typedef short (__thiscall *type_ForceSpellPoint)(CGameAIBase* pThis);
	static type_ForceSpellPoint p_ForceSpellPoint;

	typedef CGameObject* (__thiscall *type_GetTargetShare)(CGameAIBase* pThis);
	static type_GetTargetShare p_GetTargetShare;

	typedef CGameObject* (__thiscall *type_GetTargetShareType_Overload_AIType_ObjectType)(CGameAIBase* pThis, CAIObjectType* AItype, byte type);
	static type_GetTargetShareType_Overload_AIType_ObjectType p_GetTargetShareType_Overload_AIType_ObjectType;

	typedef CGameObject* (__thiscall *type_GetTargetShareType_Overload_ObjectType)(CGameAIBase* pThis, byte type);
	static type_GetTargetShareType_Overload_ObjectType p_GetTargetShareType_Overload_ObjectType;

	void ApplyEffectToParty(CGameEffect* effect)
	{
		p_ApplyEffectToParty(this, effect);
	}

	short ForceSpell(CGameSprite* target)
	{
		return p_ForceSpell(this, target);
	}

	short ForceSpellPoint()
	{
		return p_ForceSpellPoint(this);
	}

	CGameObject* GetTargetShare()
	{
		return p_GetTargetShare(this);
	}

	CGameObject* GetTargetShareType(CAIObjectType* AItype, byte type)
	{
		return p_GetTargetShareType_Overload_AIType_ObjectType(this, AItype, type);
	}

	CGameObject* GetTargetShareType(byte type)
	{
		return p_GetTargetShareType_Overload_ObjectType(this, type);
	}

	void Override_ApplyTriggers();
	void Override_SetTrigger(const CAITrigger* trigger);

	virtual void virtual_ClearActions(int)
	{
	}

	virtual void virtual_UpdateTarget(CGameObject*)
	{
	}

	virtual void virtual_AddAction(const CAIAction*)
	{
	}

	virtual void virtual_AddEffect(CGameEffect*, unsigned __int8, int, int)
	{
	}

	virtual void virtual_ClearAI(unsigned __int8)
	{
	}

	virtual void virtual_DoAction()
	{
	}

	virtual __int16 virtual_ExecuteAction()
	{
		return *(__int16*)nullptr;
	}

	virtual void virtual_InsertAction(const CAIAction*)
	{
	}

	virtual void virtual_ProcessAI()
	{
	}

	virtual void virtual_SetCurrAction(const CAIAction*)
	{
	}

	virtual void virtual_SetScript(__int16, CAIScript*)
	{
	}

	virtual __int16 virtual_GetVisualRange()
	{
		return *(__int16*)nullptr;
	}

	virtual __int16 virtual_GetAttackRange()
	{
		return *(__int16*)nullptr;
	}

	virtual byte* virtual_GetVisibleTerrainTable()
	{
		return *(byte**)nullptr;
	}

	virtual const unsigned __int8* virtual_GetTerrainTable()
	{
		return *(const unsigned __int8**)nullptr;
	}

	virtual int virtual_QuickDecode(CAITrigger*, CGameSprite**)
	{
		return *(int*)nullptr;
	}

	virtual __int16 virtual_GetHelpRange()
	{
		return *(__int16*)nullptr;
	}

	virtual void virtual_ApplyTriggers()
	{
	}

	virtual void virtual_AutoPause(unsigned int)
	{
	}

	virtual int virtual_GetCanSeeInvisible()
	{
		return *(int*)nullptr;
	}

	virtual void virtual_OnActionRemoval(CAIAction*)
	{
	}

	virtual CRect* virtual_GetBounding()
	{
		return *(CRect**)nullptr;
	}
};

struct CGameTrigger : CGameAIBase
{
	struct vtbl : CGameAIBase::vtbl
	{
		int (__fastcall *IsOverActivate)(CGameTrigger*, const CPoint*);

		vtbl() = delete;
	};

	unsigned __int16 m_triggerType;
	CRect m_rBounding;
	unsigned int m_cursorType;
	CResRef m_newArea;
	LCharString<32> m_newEntryPoint;
	unsigned int m_dwFlags;
	unsigned int m_description;
	CPoint* m_pPolygon;
	unsigned __int16 m_nPolygon;
	unsigned __int16 m_boundingRange;
	CResRef m_scriptRes;
	LCharString<32> m_scriptName;
	unsigned __int16 m_trapDetectionDifficulty;
	unsigned __int16 m_trapDisarmingDifficulty;
	unsigned __int16 m_trapActivated;
	unsigned __int16 m_trapDetected;
	CPoint m_posTrapOrigin;
	CResRef m_keyType;
	__int16 m_drawPoly;
	unsigned int m_iGameText;
	CPoint m_ptWalkTo;

	CGameTrigger() = delete;

	typedef void (__thiscall *type_SetDrawPoly)(CGameTrigger* pThis, short time);
	static type_SetDrawPoly p_SetDrawPoly;

	void SetDrawPoly(short time)
	{
		p_SetDrawPoly(this, time);
	}

	virtual int virtual_IsOverActivate(const CPoint*)
	{
		return *(int*)nullptr;
	}
};

struct CGameTiledObject : CGameAIBase
{
	struct vtbl : CGameAIBase::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_resID;
	unsigned int m_dwFlags;
	CPoint* m_pPrimarySearch;
	unsigned __int16 m_nPrimarySearch;
	CPoint* m_pSecondarySearch;
	unsigned __int16 m_nSecondarySearch;
	CTiledObject m_tiledObject;
	LCharString<32> m_scriptName;

	CGameTiledObject() = delete;
};

struct CGameSprite : CGameAIBase
{
	struct GroundItem
	{
		int containerID;
		int itemSlot;
		CResRef item;
		CResRef itemIcon;
		unsigned __int16 count;
		unsigned int itemFlags;

		GroundItem() = delete;
	};

	struct vtbl : CGameAIBase::vtbl
	{
		void (__fastcall *SetTarget_2)(CGameSprite*, const CPoint*, int);
		void (__fastcall *SetAIType_2)(CGameSprite*, const CAIObjectType*, int, int);
		void (__fastcall *ResetAITypeLive)(CGameSprite*);
		void (__fastcall *ResetAIType)(CGameSprite*);
		void (__fastcall *ProcessPendingTriggers)(CGameSprite*, int);

		vtbl() = delete;
	};

	static Item_ability_st* p_DEFAULT_ATTACK;
	CResRef m_resref;
	unsigned __int16 m_type;
	unsigned int m_expirationTime;
	unsigned __int16 m_huntingRange;
	unsigned __int16 m_followRange;
	CPoint m_posStart;
	unsigned int m_timeOfDayVisible;
	CCreatureFileHeader m_baseStats;
	Array<CTypedPtrList<CPtrList,CCreatureFileKnownSpell*>,7> m_knownSpellsPriest;
	Array<CTypedPtrList<CPtrList,CCreatureFileKnownSpell*>,9> m_knownSpellsMage;
	Array<CTypedPtrList<CPtrList,CCreatureFileKnownSpell*>,1> m_knownSpellsInnate;
	Array<CCreatureFileMemorizedSpellLevel*,7> m_memorizedSpellsLevelPriest;
	Array<CCreatureFileMemorizedSpellLevel*,9> m_memorizedSpellsLevelMage;
	Array<CCreatureFileMemorizedSpellLevel*,1> m_memorizedSpellsLevelInnate;
	Array<CTypedPtrList<CPtrList,CCreatureFileMemorizedSpell*>,7> m_memorizedSpellsPriest;
	Array<CTypedPtrList<CPtrList,CCreatureFileMemorizedSpell*>,9> m_memorizedSpellsMage;
	Array<CTypedPtrList<CPtrList,CCreatureFileMemorizedSpell*>,1> m_memorizedSpellsInnate;
	CGameSpriteEquipment m_equipment;
	unsigned __int8* m_pDialogData;
	unsigned int m_nDialogData;
	CDerivedStats m_derivedStats;
	CDerivedStats m_tempStats;
	CDerivedStats m_bonusStats;
	CGameSaveCharacter m_gameSaveData;
	CString m_sName;
	unsigned __int8 m_lastCharacterCount;
	CGameStatsSprite m_cGameStats;
	CResRef m_currentArea;
	unsigned __int8 m_bGlobal;
	unsigned __int8 m_nModalState;
	Array<CSound,2> m_sndWalk;
	unsigned int m_nSndWalk;
	Array<CSound,2> m_sndArmor;
	unsigned __int8 m_currSndWalk;
	unsigned __int8 m_currSndArmor;
	CSound m_sndReady;
	CSound m_sndDeath;
	CSound m_sndMagic;
	CSound m_sndVoice;
	CSound m_sndSpriteEffect;
	int m_nNumberOfTimesTalkedTo;
	int m_bSeenPartyBefore;
	CResRef m_specificScriptName;
	Array<int,24> m_nNumberOfTimesInteractedWith;
	__int16 m_nHappiness;
	__int16 m_nOldHappiness;
	CAIObjectType m_interactingWith;
	int m_triggerId;
	int m_active;
	int m_activeAI;
	int m_activeImprisonment;
	int m_bSelected;
	int m_bPortraitUpdate;
	unsigned __int8 m_bInfravisionOn;
	Array<unsigned __int8,16> m_terrainTable;
	Array<unsigned __int8,16> m_visibleTerrainTable;
	Array<unsigned __int8,16> m_flightTerrainTable;
	CGameAnimation m_animation;
	unsigned __int16* m_pSpriteEffectArray;
	tagPOINT* m_pSpriteEffectArrayPosition;
	unsigned __int8 m_nTwitches;
	unsigned __int8 m_spriteEffectSequenceNumber;
	unsigned __int8 m_spriteEffectDuration;
	unsigned __int8 m_spriteEffectSequenceLength;
	__int8 m_spriteEffectBaseIntensity;
	unsigned __int8 m_spriteEffectRandomIntensity;
	CVidCell m_spriteEffectVidCell;
	CVidPalette m_spriteEffectPalette;
	unsigned int m_spriteEffectFlags;
	CVidCell m_spriteSplashVidCell;
	CVidPalette m_spriteSplashPalette;
	unsigned int m_spriteSplashFlags;
	CRect m_rSpriteEffectFX;
	CPoint m_ptSpriteEffectReference;
	unsigned __int8 m_effectExtendDirection;
	unsigned __int8 m_bEscapingArea;
	int m_animationRunning;
	int m_posZDelta;
	unsigned __int8 m_doBounce;
	unsigned __int8 m_nMirrorImages;
	unsigned __int8 m_bBlur;
	unsigned __int8 m_bInvisible;
	unsigned __int8 m_bSanctuary;
	CVidCell m_sanctuaryVidCell;
	unsigned __int8 m_bEntangle;
	CVidCell m_entangleVidCell;
	unsigned __int8 m_bMinorGlobe;
	CVidCell m_minorGlobeVidCell;
	unsigned __int8 m_bShieldGlobe;
	CVidCell m_shieldGlobeVidCell;
	unsigned __int8 m_bGreasePool;
	CVidCell m_greasePoolVidCell;
	unsigned __int8 m_bWebHold;
	CVidCell m_webHoldVidCell;
	long double m_fCircleChange;
	long double m_fCurrCircleChange;
	__int16 m_radius;
	__int8 m_circleFacing;
	unsigned __int8 m_bVisibilityUpdated;
	long double m_fDirectionOffset;
	__int16 m_nSequence;
	CPoint m_posExact;
	CPoint m_posDelta;
	CPoint m_posDest;
	CPoint m_posOld;
	CPoint m_posOldWalk;
	CPoint m_posLastVisMapEntry;
	int* m_pVisMapExploredArea;
	__int16 m_skipDeltaDirection;
	__int16 m_deltaDirection;
	__int16 m_nNewDirection;
	__int16 m_nDirection;
	int* m_pPath;
	__int16 m_nPath;
	unsigned __int8 m_bCheckMove;
	CTypedPtrList<CPtrList,long*> m_pPathTemp;
	CTypedPtrList<CPtrList,long> m_nPathTemp;
	__int16 m_currPath;
	int m_walkBackwards;
	int m_turningAbout;
	unsigned int m_lastRGBColor;
	int m_pathSearchInvalidDest;
	int m_pathCollision;
	CSearchRequest* m_currentSearchRequest;
	__int16 m_nBloodFlashAmount;
	__int16 m_nDamageLocatorTime;
	unsigned int m_nDamageLocatorColor;
	int m_bBloodFlashOn;
	CVidBitmap m_vbPortraitSmall;
	int m_bVisibleMonster;
	int m_bBumpable;
	unsigned __int8 m_bBumped;
	CPoint m_ptBumpedFrom;
	int m_bInClearBumpPath;
	unsigned int m_nBlockedTick;
	int m_followLeader;
	int m_followLeaderAdditive;
	int m_followLeaderNext;
	int m_followStart;
	CTypedPtrList<CPtrList,CBlood*> m_lstBlood;
	__int16 m_castCounter;
	int m_bStartedCasting;
	int m_bInCasting;
	__int16 m_selectedSound;
	__int16 m_moveCount;
	__int16 m_moveToFrontQueue;
	__int16 m_moveToBackQueue;
	int m_moveToBack;
	int m_moveToFront;
	CGameEffectList m_equipedEffectList;
	CGameEffectList m_timedEffectList;
	CPersistantEffectList m_persistantEffects;
	CGameAbilityList m_lstSelectedLevelUpAbilities;
	CPoint m_curDest;
	int m_nGregsRetryCounter;
	int m_bWaitingForAreaLoadInLeaveAreaLUA;
	__int16 m_userCommandPause;
	__int16 m_nCommandPause;
	CPoint m_curPosition;
	int m_tookDamage;
	__POSITION* m_groupPosition;
	int m_groupMove;
	int m_firstDeadAI;
	CProjectile* m_curProjectile;
	CSpell* m_curSpell;
	CItem* m_curItem;
	__int16 m_curItemSlotNum;
	__int16 m_curItemAbilityNum;
	Array<__int16,40> m_weaponProficiencyList;
	Array<unsigned __int8,8> m_generalWeaponList;
	__int16 m_speedFactor;
	__int16 m_lastActionID;
	CAIObjectType m_liveTypeAI;
	CAIObjectType m_startTypeAI;
	int m_endOfDamageSeq;
	__int16 m_playDeadCounter;
	__int16 m_turnToStoneCounter;
	__int16 m_lightningReactCounter;
	__int16 m_sleepCounter;
	__int16 m_runCounter;
	__int16 m_searchPauseCount;
	int m_doneSearch;
	__int16 m_dieCount;
	__int16 m_pauseCount;
	__int16 m_recoilFrame;
	__int16 m_attackFrame;
	int m_noActionCount;
	int m_inFormation;
	int m_newEffect;
	unsigned __int8 m_canDamage;
	int m_leftAttack;
	unsigned __int8 m_halfAttack;
	int m_hasColorEffects;
	int m_hasColorRangeEffects;
	int m_hasAnimationEffects;
	int m_removeFromArea;
	int m_forceAnimationReset;
	CMarker m_marker;
	CMarker m_destMarker;
	int m_targetId;
	CPoint m_targetPoint;
	__int16 m_targetAreaSize;
	unsigned __int8 m_nTempSelectedWeapon;
	unsigned __int8 m_nTempSelectedWeaponAbility;
	CButtonData m_currentUseButton;
	CResRef m_dialog;
	CResRef m_dialogInteraction;
	unsigned __int8 m_sequenceTest;
	STR_RES* m_speech;
	unsigned __int8 m_saveVSDeathRoll;
	unsigned __int8 m_saveVSWandsRoll;
	unsigned __int8 m_saveVSPolyRoll;
	unsigned __int8 m_saveVSBreathRoll;
	unsigned __int8 m_saveVSSpellRoll;
	unsigned __int8 m_magicResistRoll;
	unsigned __int8 m_probabilityRoll;
	unsigned __int8 m_wildMageLevelModRoll;
	unsigned __int8 m_wildMageSurgeRoll;
	__int16 m_wildSurgeLevel;
	__int16 m_nSelectionCountCommon;
	__int16 m_nSelectionCountCommonRareCounter;
	__int16 m_nSelectionCountRare;
	__int16 m_nSelectionCountAction;
	__int16 m_nSelectionCountActionRareCounter;
	int m_lastCheckedHitPoints;
	int m_moraleFailure;
	int m_startedSwing;
	__int16 m_followCount;
	int m_clearAIOnRemoveFromArea;
	int m_dialogWait;
	int m_dialogWaitTarget;
	int m_talkingCounter;
	unsigned __int8 m_talkingRenderCount;
	unsigned __int8 m_inControlLastTime;
	unsigned __int8 m_bSecondPass;
	CTypedPtrList<CPtrList,CPortraitIcon*> m_portraitIcons;
	CVidCell m_portraitIconVidCell;
	int m_firstActionSound;
	int m_lastRested;
	int m_berserkActive;
	__int16 m_attackSoundDeadzone;
	int m_nHPCONBonusTotalOld;
	int m_bHPCONBonusTotalUpdate;
	int m_nLastWeightCheck;
	unsigned int m_modalCounter;
	int m_bHiding;
	unsigned int m_lastRegenerationTime;
	int m_bLevelUp;
	unsigned __int8 m_bAllowDialogInterrupt;
	unsigned __int8 m_bHappinessChanged;
	int m_nUnselectableCounter;
	unsigned int m_nUnselectableType;
	CResRef m_secondarySounds;
	int m_nStealthGreyOut;
	int m_bMentalStateActing;
	Array<int,3> m_nLastLevelUpLevel;
	int m_nLastLevelUpHPRoll;
	int m_bForceVisualEffects;
	__int16 m_currentActionId;
	int m_bPlayedEncumberedStopped;
	int m_bPlayedEncumberedSlowed;
	int m_nPlayedEncumberedStopped;
	int m_nPlayedEncumberedSlowed;
	__int16 m_nPlayedPoisonedDamage;
	__int16 m_nEffectListCalls;
	int m_bAllowEffectListCall;
	unsigned __int8 m_nPreCutSceneMoveScale;
	int m_bUsingCutSceneMovement;
	int m_bDeleteOnRemove;
	CVariableHash* m_pLocalVariables;
	int m_bInUnmarshal;
	CBounceList m_lBounceList;
	int m_nTransitionPointIndex;
	int m_nBounceCounter;
	int m_nMoraleAI;
	int m_nGeneratedVEFIndex;
	int m_nTrackingCounter;
	CGameButtonList* m_interalButtonList;
	CAIScript* m_dreamScript;
	CGameDialogSprite m_cDialog;
	CGameDialogSprite m_cBanter;
	unsigned __int8 m_bForceVisRangeRedraw;
	int m_nLastExpiryCheck;
	int m_nLastContingencyCheck;
	CString m_hitBonusesLeft;
	CString m_hitBonusesRight;
	CString m_damageBonusesLeft;
	CString m_damageBonusesRight;
	__int16 m_effectMovementRate;
	unsigned int m_effectStateFlags;
	Array<CCreatureFileMemorizedSpellLevel,9> m_effectMemorizedSpellsLevelMage;
	Array<CCreatureFileMemorizedSpellLevel,7> m_effectMemorizedSpellsLevelPriest;
	int m_effectStoreInitialized;
	unsigned __int8 m_nLevellingUp;
	int m_bHasDeathSequence;
	CTypedPtrList<CPtrList,long> m_lstTargetIds;
	CTypedPtrList<CPtrList,CPoint*> m_lstTargetPts;
	int m_bInStoreState;
	int m_bInDialogState;
	int m_nDialogState;
	int m_nWaitingOnDialog;
	bool m_bHighlightPortrait;
	unsigned int m_nHighlightColor;
	int m_bCutSceneOverrideOfState;
	int m_bForceEffectProcessFromTimeStop;
	int m_bCopyForAdd;
	int m_nCopyParent;
	CTypedPtrList<CPtrList,CFeedbackEntry*> m_feedbackQueue;
	int m_bOnSearchMap;
	int m_bRemovedFromMap;
	CGameSpriteLastUpdate m_cLastSpriteUpdate;
	int m_bSendSpriteUpdate;
	int m_nLastDamageTaken;
	int m_nDeadVisualEffectCountDown;
	int m_bForceVisibilityCheck;
	unsigned __int8 m_nVisualRange;
	int m_bPlayAnimationBattleCry;
	int m_bPlayAnimationSelectionSound;
	Array<unsigned __int8,10> m_aLevellupSpellsToPick;
	int m_nCrossAreaChaseCounter;
	int m_bDidAReequipAll;
	int m_bInEquip;
	char m_cFirstResSlot;
	int m_nNumColorRanges;
	int m_nNumColorEffects;
	int m_nNumWeaponImmunities;
	int m_bCheckedIfVisiblePause;
	int m_bCheckedSpecialAbilities;
	int m_bDroppedTempItem;
	int m_nSkippedUpdates;
	int m_bDelayUpdate;
	int m_nHalfSwingCounter;
	bool m_bInCopy;
	CTypedPtrList<CPtrList,CGameSprite::GroundItem*> m_lstVisibleGroundItems;
	int m_nGroundItemPage;
	float m_avgProcessAITime;
	int m_nMaxHitPointsOnceOnlyBonus;
	bool m_bOutline;

	CGameSprite() = delete;

	typedef void (__thiscall *type_Construct_Overload_FromData)(CGameSprite* pThis, byte* pCreature, int creatureSize, ushort type, uint expirationTime, ushort huntingRange, ushort followRange, uint timeOfDayVisible, CPoint startPos, ushort facing, int copyScript);
	static type_Construct_Overload_FromData p_Construct_Overload_FromData;

	typedef CGameSprite* (__thiscall *type_Copy)(CGameSprite* pThis, int bMarkItemsAsNonDroppable, int copyNonDroppable, int copyEffects, int copyScripts);
	static type_Copy p_Copy;

	typedef void (__thiscall *type_MakeGlobal)(CGameSprite* pThis, bool bReplace);
	static type_MakeGlobal p_MakeGlobal;

	typedef void (__thiscall *type_CheckQuickLists)(CGameSprite* pThis, CAbilityId* ab, short changeAmount, int remove, int removeSpellIfZero);
	static type_CheckQuickLists p_CheckQuickLists;

	typedef CGameEffectDamage* (__thiscall *type_Damage)(CGameSprite* pThis, CItem* curWeaponIn, CItem* pLauncher, int curAttackNum, int criticalDamage, CAIObjectType* type, short facing, short myFacing, CGameSprite* target, int lastSwing);
	static type_Damage p_Damage;

	typedef int (__thiscall *type_DisableOffhand)(CGameSprite* pThis, short itemType);
	static type_DisableOffhand p_DisableOffhand;

	typedef void (__thiscall *type_FeedBack)(CGameSprite* pThis, uint feedBackId, int int1, int int2, int int3, int ref1, int int4, CString* stringIn);
	static type_FeedBack p_FeedBack;

	typedef CDerivedStats* (__thiscall *type_GetActiveStats)(CGameSprite* pThis);
	static type_GetActiveStats p_GetActiveStats;

	typedef short (__thiscall *type_GetCasterLevel)(CGameSprite* pThis, CSpell* pSpell, int includeWildMage);
	static type_GetCasterLevel p_GetCasterLevel;

	typedef CGameButtonList* (__thiscall *type_GetInternalButtonList)(CGameSprite* pThis);
	static type_GetInternalButtonList p_GetInternalButtonList;

	typedef __int32 (__thiscall *type_GetKitMask)(CGameSprite* pThis);
	static type_GetKitMask p_GetKitMask;

	typedef CCreatureFileKnownSpell* (__thiscall *type_GetKnownSpellInnate)(CGameSprite* pThis, int nSpellLevel, int nKnownSpellIndex);
	static type_GetKnownSpellInnate p_GetKnownSpellInnate;

	typedef CCreatureFileKnownSpell* (__thiscall *type_GetKnownSpellMage)(CGameSprite* pThis, int nSpellLevel, int nKnownSpellIndex);
	static type_GetKnownSpellMage p_GetKnownSpellMage;

	typedef CCreatureFileKnownSpell* (__thiscall *type_GetKnownSpellPriest)(CGameSprite* pThis, int nSpellLevel, int nKnownSpellIndex);
	static type_GetKnownSpellPriest p_GetKnownSpellPriest;

	typedef CItem* (__thiscall *type_GetLauncher)(CGameSprite* pThis, Item_ability_st* curAbility, short* launcherSlot);
	static type_GetLauncher p_GetLauncher;

	typedef short (__thiscall *type_GetLauncherSlot)(CGameSprite* pThis, short slotNum, short abilityNum);
	static type_GetLauncherSlot p_GetLauncherSlot;

	typedef CString* (__thiscall *type_GetName)(CGameSprite* pThis, int ignoreSTRREFON);
	static type_GetName p_GetName;

	typedef uint (__thiscall *type_GetNameRef)(CGameSprite* pThis);
	static type_GetNameRef p_GetNameRef;

	typedef CGameButtonList* (__thiscall *type_GetQuickButtons)(CGameSprite* pThis, unsigned __int16 buttonType, unsigned __int8 existanceCheck);
	static type_GetQuickButtons p_GetQuickButtons;

	typedef void (__thiscall *type_PlaySound)(CGameSprite* pThis, byte soundID, int showText, int showCircle, int overrideOption);
	static type_PlaySound p_PlaySound;

	typedef void (__thiscall *type_ReadyOffInternalList)(CGameSprite* pThis, CButtonData* button, bool firstCall);
	static type_ReadyOffInternalList p_ReadyOffInternalList;

	typedef void (__thiscall *type_ReadySpell)(CGameSprite* pThis, CButtonData* button, bool firstCall);
	static type_ReadySpell p_ReadySpell;

	typedef int (__thiscall *type_ShouldAvertCriticalHit)(CGameSprite* pThis);
	static type_ShouldAvertCriticalHit p_ShouldAvertCriticalHit;

	typedef short (__thiscall *type_SpellPoint)(CGameSprite* pThis);
	static type_SpellPoint p_SpellPoint;

	typedef void (__thiscall *type_UpdateTarget)(CGameSprite* pThis, CGameObject* target);
	static type_UpdateTarget p_UpdateTarget;

	typedef void (__thiscall *type_MakeLocal)(CGameSprite* pThis);
	static type_MakeLocal p_MakeLocal;

	void Construct(byte* pCreature, int creatureSize, ushort type, uint expirationTime, ushort huntingRange, ushort followRange, uint timeOfDayVisible, CPoint startPos, ushort facing, int copyScript)
	{
		p_Construct_Overload_FromData(this, pCreature, creatureSize, type, expirationTime, huntingRange, followRange, timeOfDayVisible, startPos, facing, copyScript);
	}

	CGameSprite* Copy(int bMarkItemsAsNonDroppable, int copyNonDroppable, int copyEffects, int copyScripts)
	{
		return p_Copy(this, bMarkItemsAsNonDroppable, copyNonDroppable, copyEffects, copyScripts);
	}

	void MakeGlobal(bool bReplace)
	{
		p_MakeGlobal(this, bReplace);
	}

	void CheckQuickLists(CAbilityId* ab, short changeAmount, int remove, int removeSpellIfZero)
	{
		p_CheckQuickLists(this, ab, changeAmount, remove, removeSpellIfZero);
	}

	CGameEffectDamage* Damage(CItem* curWeaponIn, CItem* pLauncher, int curAttackNum, int criticalDamage, CAIObjectType* type, short facing, short myFacing, CGameSprite* target, int lastSwing)
	{
		return p_Damage(this, curWeaponIn, pLauncher, curAttackNum, criticalDamage, type, facing, myFacing, target, lastSwing);
	}

	int DisableOffhand(short itemType)
	{
		return p_DisableOffhand(this, itemType);
	}

	void FeedBack(uint feedBackId, int int1, int int2, int int3, int ref1, int int4, CString* stringIn)
	{
		p_FeedBack(this, feedBackId, int1, int2, int3, ref1, int4, stringIn);
	}

	CDerivedStats* GetActiveStats()
	{
		return p_GetActiveStats(this);
	}

	short GetCasterLevel(CSpell* pSpell, int includeWildMage)
	{
		return p_GetCasterLevel(this, pSpell, includeWildMage);
	}

	CGameButtonList* GetInternalButtonList()
	{
		return p_GetInternalButtonList(this);
	}

	__int32 GetKitMask()
	{
		return p_GetKitMask(this);
	}

	CCreatureFileKnownSpell* GetKnownSpellInnate(int nSpellLevel, int nKnownSpellIndex)
	{
		return p_GetKnownSpellInnate(this, nSpellLevel, nKnownSpellIndex);
	}

	CCreatureFileKnownSpell* GetKnownSpellMage(int nSpellLevel, int nKnownSpellIndex)
	{
		return p_GetKnownSpellMage(this, nSpellLevel, nKnownSpellIndex);
	}

	CCreatureFileKnownSpell* GetKnownSpellPriest(int nSpellLevel, int nKnownSpellIndex)
	{
		return p_GetKnownSpellPriest(this, nSpellLevel, nKnownSpellIndex);
	}

	CItem* GetLauncher(Item_ability_st* curAbility, short* launcherSlot)
	{
		return p_GetLauncher(this, curAbility, launcherSlot);
	}

	short GetLauncherSlot(short slotNum, short abilityNum)
	{
		return p_GetLauncherSlot(this, slotNum, abilityNum);
	}

	CString* GetName(int ignoreSTRREFON)
	{
		return p_GetName(this, ignoreSTRREFON);
	}

	uint GetNameRef()
	{
		return p_GetNameRef(this);
	}

	CGameButtonList* GetQuickButtons(unsigned __int16 buttonType, unsigned __int8 existanceCheck)
	{
		return p_GetQuickButtons(this, buttonType, existanceCheck);
	}

	void PlaySound(byte soundID, int showText, int showCircle, int overrideOption)
	{
		p_PlaySound(this, soundID, showText, showCircle, overrideOption);
	}

	void ReadyOffInternalList(CButtonData* button, bool firstCall)
	{
		p_ReadyOffInternalList(this, button, firstCall);
	}

	void ReadySpell(CButtonData* button, bool firstCall)
	{
		p_ReadySpell(this, button, firstCall);
	}

	int ShouldAvertCriticalHit()
	{
		return p_ShouldAvertCriticalHit(this);
	}

	short SpellPoint()
	{
		return p_SpellPoint(this);
	}

	void UpdateTarget(CGameObject* target)
	{
		p_UpdateTarget(this, target);
	}

	void MakeLocal()
	{
		p_MakeLocal(this);
	}

	uint64_t GetUUID();
	void Override_CheckIfVisible();
	CGameEffectDamage* Override_Damage(CItem* curWeaponIn, CItem* pLauncher, int curAttackNum, int criticalDamage, CAIObjectType* type, short facing, short myFacing, CGameSprite* target, int lastSwing);
	short Override_SetVisualRange(short newVisualRange);

	virtual void virtual_SetTarget_2(const CPoint*, int)
	{
	}

	virtual void virtual_SetAIType_2(const CAIObjectType*, int, int)
	{
	}

	virtual void virtual_ResetAITypeLive()
	{
	}

	virtual void virtual_ResetAIType()
	{
	}

	virtual void virtual_ProcessPendingTriggers(int)
	{
	}
};

struct CGameDoor : CGameAIBase
{
	struct vtbl : CGameAIBase::vtbl
	{
		vtbl() = delete;
	};

	CResRef m_resID;
	CRect m_rOpenBounding;
	CRect m_rClosedBounding;
	unsigned int m_cursorType;
	unsigned int m_dwFlags;
	CPoint* m_pOpenPolygon;
	unsigned __int16 m_nOpenPolygon;
	CPoint* m_pClosedPolygon;
	unsigned __int16 m_nClosedPolygon;
	CPoint* m_pOpenSearch;
	unsigned __int16 m_nOpenSearch;
	CPoint* m_pClosedSearch;
	unsigned __int16 m_nClosedSearch;
	CPoint m_ptDest1;
	CPoint m_ptDest2;
	CResRef m_scriptRes;
	CTiledObject m_tiledObject;
	LCharString<32> m_scriptName;
	LCharString<32> m_triggerName;
	__int16 m_hitPoints;
	__int16 m_armourClass;
	CResRef m_openSound;
	CResRef m_closeSound;
	unsigned __int16 m_trapDetectionDifficulty;
	unsigned __int16 m_trapDisarmingDifficulty;
	unsigned __int16 m_trapActivated;
	unsigned __int16 m_trapDetected;
	unsigned __int16 m_posXTrapOrigin;
	unsigned __int16 m_posYTrapOrigin;
	CResRef m_keyType;
	unsigned int m_detectionDifficulty;
	unsigned int m_lockDifficulty;
	__int16 m_drawPoly;
	CPoint m_ptOpenDest;
	CPoint m_ptClosedDest;
	CSound m_sndDoor;
	unsigned int m_strNotPickable;
	int m_usedDelay;
	unsigned __int8 m_probabilityRoll;

	CGameDoor() = delete;

	typedef void (__thiscall *type_SetDrawPoly)(CGameDoor* pThis, short time);
	static type_SetDrawPoly p_SetDrawPoly;

	void SetDrawPoly(short time)
	{
		p_SetDrawPoly(this, time);
	}
};

struct CGameContainer : CGameAIBase
{
	struct vtbl : CGameAIBase::vtbl
	{
		CPoint* (__fastcall *GetPoly)(CGameContainer*);
		__int16 (__fastcall *GetNPoly)(CGameContainer*);

		vtbl() = delete;
	};

	CRect m_rBounding;
	CPoint* m_pPolygon;
	unsigned __int16 m_nPolygon;
	CTypedPtrList<CPtrList,CItem*> m_lstItems;
	unsigned __int16 m_containerType;
	CPoint m_ptWalkToUse;
	Array<CVidCell,3> m_pileVidCell;
	unsigned __int8 m_nPileVidCell;
	unsigned __int8 m_bDeleteMe;
	CResRef m_scriptRes;
	unsigned __int16 m_lockDifficulty;
	unsigned int m_dwFlags;
	unsigned __int16 m_trapDetectionDifficulty;
	unsigned __int16 m_trapRemovalDifficulty;
	unsigned __int16 m_trapActivated;
	unsigned __int16 m_trapDetected;
	CPoint m_posTrapOrigin;
	unsigned __int16 m_triggerRange;
	LCharString<32> m_ownedBy;
	CResRef m_keyType;
	unsigned int m_breakDifficulty;
	__int16 m_drawPoly;
	unsigned int m_strNotPickable;
	int m_bJustCreated;
	int m_bNeedUpdate;
	unsigned __int8 m_probabilityRoll;

	CGameContainer() = delete;

	typedef void (__thiscall *type_SetDrawPoly)(CGameContainer* pThis, short time);
	static type_SetDrawPoly p_SetDrawPoly;

	void SetDrawPoly(short time)
	{
		p_SetDrawPoly(this, time);
	}

	virtual CPoint* virtual_GetPoly()
	{
		return *(CPoint**)nullptr;
	}

	virtual __int16 virtual_GetNPoly()
	{
		return *(__int16*)nullptr;
	}
};

struct CGameAIGame : CGameAIBase
{
	struct vtbl : CGameAIBase::vtbl
	{
		vtbl() = delete;
	};

	CGameAIGame() = delete;
};

struct CGameAIArea : CGameAIBase
{
	struct vtbl : CGameAIBase::vtbl
	{
		vtbl() = delete;
	};

	CGameAIArea() = delete;
};

struct CContingency
{
	CAITrigger m_cTrigger;
	CResRef m_cSpellRes;
	CResRef m_cSpellRes2;
	CResRef m_cSpellRes3;
	CAIObjectType m_cTarget;
	unsigned int m_dwFlags;
	CGameEffect m_parentEffect;
	unsigned int m_dwTarget;
	unsigned int m_dwCondition;
	unsigned int m_nLastCheck;

	CContingency() = delete;
};

inline void CString::Construct()
{
	m_pchData = *p_afxPchNil;
}

__forceinline int operator&(const CGameObjectType a, const CGameObjectType b) {
	return static_cast<__int8>(a) & static_cast<__int8>(b);
}
