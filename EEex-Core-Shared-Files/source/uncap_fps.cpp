
#include <algorithm>
#include <deque>

#include "coordinate_util.hpp"
#include "debug_window.hpp"
#include "EEex.h"
#include "lua_util.hpp"
#include "menu_util.hpp"
#include "time_util.hpp"

#ifndef _WIN32
// The game links SDL statically and binds no pattern for these: reach them through the executable's symbol table.
template<typename T>
static T exeFunction(const char* name)
{
	uintptr_t address = 0;
	if (FindExeSymbol(name, address) != ERROR_SUCCESS)
	{
		FPrint("[!][EEex.dll] %s not found in the executable\n", name);
	}
	return reinterpret_cast<T>(address);
}
#endif

//-----------------------------//
//          Constants          //
//-----------------------------//

constexpr TimeType AUTO_ZOOM_TARGET_TIME = 10 * 1000000LL / 30;

// Empirically derived; lower values increase the smoothness of the "snap" at the
// end of an exponential autoscroll at the cost of drawing out the autoscroll.
constexpr int EXP_SCROLL_THRESHOLD = 2500;

// Empirically derived; lower values decrease the time spent linear scrolling at the
// end of an exponential autoscroll, reducing smoothness for that period in exchange
// for making the exponential -> linear transition less jarring.
constexpr int EXP_SCROLL_MIN_STEP = 2500;

//---------------------------//
//          Structs          //
//---------------------------//

struct ExMenuStateOverrides
{
	bool bWorldActionbarOpen = false;
	bool bWorldDialogOpen    = false;
	bool bWorldMessagesOpen  = false;
	bool bWorldQuicklootOpen = false;
	float fZoom;
};

struct ExAdjustViewPositionOverrides
{
	ExMenuStateOverrides* pMenuStateOverrides;
	CPoint* pPos;
	CPoint* pPosExact;
	CRect* pViewPort;
};

enum class ExpScrollEndReason
{
	GRANULARITY,
	THRESHOLD,
	NORMAL,
};

struct ExpScrollResult
{
	bool bHadNonMinStep;
	ExpScrollEndReason endReason;
	int nStepCount;
};

////////////////////
// RollingAverage //
////////////////////

template<typename T>
class RollingAverage
{
	struct Entry
	{
		const TimeType timestamp;
		const T value;

		Entry(TimeType timestamp, T value) : timestamp(timestamp), value(value) {}
	};

	const TimeType timeWindow;

	T currentAverage = 0;
	std::deque<Entry> queue{};

public:
	RollingAverage(TimeType timeWindow);
	T get();
	T getLast();
	void push(TimeType currentTime, T value);
	void recalculate(TimeType currentTime);
};

template<typename T>
RollingAverage<T>::RollingAverage(TimeType timeWindow) : timeWindow(timeWindow) {}

template<typename T>
T RollingAverage<T>::get()
{
	return currentAverage;
}

template<typename T>
T RollingAverage<T>::getLast()
{
	return queue.back().value;
}

template<typename T>
void RollingAverage<T>::push(TimeType currentTime, T value)
{
	queue.emplace_back(currentTime, value);
}

template<typename T>
void RollingAverage<T>::recalculate(TimeType currentTime)
{
	const TimeType dropTime = currentTime - this->timeWindow;

	while (!queue.empty() && queue.front().timestamp < dropTime)
	{
		queue.pop_front();
	}

	T sum = 0;

	for (const Entry& entry : queue)
	{
		sum += entry.value;
	}

	currentAverage = sum / static_cast<T>(queue.size());
}

//////////////////////////////
// ExponentialMovingAverage //
//////////////////////////////

template<typename T>
class ExponentialMovingAverage
{
	double alpha = 0.15;
	double currentAverage = 0.0;
	bool initialized = false;

public:

	// alpha:
	//   0.0 = no response
	//   1.0 = instant response
	//
	// Recommended:
	//   0.10 - very smooth
	//   0.15 - good default
	//   0.20 - more reactive
	ExponentialMovingAverage(double alpha = 0.15);

	T update(T sample);
	T get() const;
	bool isInitialized() const;
	void Reset();
	void Reset(T value);
	void setAlpha(double alpha);
	double getAlpha() const;
};

template<typename T>
ExponentialMovingAverage<T>::ExponentialMovingAverage(double alpha)
	: alpha(std::clamp(alpha, 0.0, 1.0))
{}

template<typename T>
T ExponentialMovingAverage<T>::update(T sample)
{
	if (!initialized)
	{
		currentAverage = static_cast<double>(sample);
		initialized = true;
	}
	else
	{
		currentAverage += alpha * (static_cast<double>(sample) - currentAverage);
	}

	return static_cast<T>(currentAverage);
}

template<typename T>
T ExponentialMovingAverage<T>::get() const
{
	return static_cast<T>(currentAverage);
}

template<typename T>
bool ExponentialMovingAverage<T>::isInitialized() const
{
	return initialized;
}

template<typename T>
void ExponentialMovingAverage<T>::Reset()
{
	initialized = false;
	currentAverage = 0.0;
}

template<typename T>
void ExponentialMovingAverage<T>::Reset(T value)
{
	initialized = true;
	value = static_cast<double>(value);
}

template<typename T>
void ExponentialMovingAverage<T>::setAlpha(double alpha)
{
	alpha = std::clamp(alpha, 0.0, 1.0);
}

template<typename T>
double ExponentialMovingAverage<T>::getAlpha() const
{
	return alpha;
}

//---------------------------//
//          Globals          //
//---------------------------//

ExponentialMovingAverage<TimeType> averageFlipTime{};
RollingAverage<int> averageSyncUpdateDelta { 1000000 };
bool bAutoScrollFirstTick = false;
ExMenuStateOverrides beforeWorldScreenDeactivatedMenuStates{};
bool bFullTick = false;
bool bScreenShakeMagnitudeLocked = false;
bool bUncapFPSEnabled = false;
bool bVSyncEnabled = true;
TimeType nLastAutoZoomTime = 0;
TimeType nLastFlipEndTime = 0;
TimeType nLastFullTickStartTime = 0;
TimeType nLastScrollTime = 0;
TimeType nLastSyncUpdateTime = 0;
int nNumRendersNeededBeforeFlip = 1;
TimeType nRemainingAutoZoomTime = 0;
TimeType nRemainingScrollTime = 0;
TimeType nScreenShakeNextMagnitudeLockChange = 0;
TimeType nScreenShakeNextUpdateTime = 0;
int nScreenShakeSavedX = 0;
int nScreenShakeSavedY = 0;
TimeType nTargetNextFlipCallStartTime = 0;
TimeType nTargetNextFullTickStartTime = 0;
TimeType nTooltipEnableTime = 0;
TimeType nTransitionEndTime = 0;
TimeType nTransitionStartTime = 0;
CPoint ptMapPosExact;

//-----------------------------//
//          Functions          //
//-----------------------------//

///////////////////////////
// Miscellaneous Utility //
///////////////////////////

static DrawTone operator|(const DrawTone& a, const DrawTone b)
{
	return static_cast<DrawTone>(static_cast<__int32>(a) | static_cast<__int32>(b));
}

static DrawTone operator&(const DrawTone& a, const DrawTone b)
{
	return static_cast<DrawTone>(static_cast<__int32>(a) & static_cast<__int32>(b));
}

static SDL_Keymod operator|(const SDL_Keymod& a, const SDL_Keymod b)
{
	return static_cast<SDL_Keymod>(static_cast<__int32>(a) | static_cast<__int32>(b));
}

static SDL_Keymod operator&(const SDL_Keymod& a, const SDL_Keymod b)
{
	return static_cast<SDL_Keymod>(static_cast<__int32>(a) & static_cast<__int32>(b));
}

static SDL_WindowFlags operator|(const SDL_WindowFlags& a, const SDL_WindowFlags b)
{
	return static_cast<SDL_WindowFlags>(static_cast<__int32>(a) | static_cast<__int32>(b));
}

static SDL_WindowFlags operator&(const SDL_WindowFlags& a, const SDL_WindowFlags b)
{
	return static_cast<SDL_WindowFlags>(static_cast<__int32>(a) & static_cast<__int32>(b));
}

static bool operator==(const SDL_WindowFlags& a, const __int32 b)
{
	return static_cast<__int32>(a) == b;
}

///////////////////////
// Scrolling Utility //
///////////////////////

static void fitViewPosition(CInfinity* pInfinity, int* pX, int* pY, CRect* pViewPort,
	ExMenuStateOverrides* pMenuStateOverrides, bool bTheoretical)
{
	lua_State *const L = *p_g_lua;
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;
	CScreenWorld *const pWorld = pChitin->m_pEngineWorld;

	const bool bShowBlackSpace = pGame->m_options.m_bShowBlackSpace;
	const int nViewPortWidth = pViewPort->right - pViewPort->left;
	const int nViewPortHeight = pViewPort->bottom - pViewPort->top;

	bool bSetNoScrollCursor = false;

	const float fEffectiveZoom = pMenuStateOverrides == nullptr ? pInfinity->m_fZoom : pMenuStateOverrides->fZoom;

	//////////////////////////////////////
	// Calculate allowed horizontal OOB //
	//////////////////////////////////////

	const int nAllowedOOBHorizontalBase = bShowBlackSpace ? nViewPortWidth / 2 : 0;

	int nAllowedOOBLeft = nAllowedOOBHorizontalBase;
	int nAllowedOOBRight = nAllowedOOBHorizontalBase;

	if (!p_uiIsHidden())
	{
		if (p_uiIsMenuOnStack(EngineVal<CString, false>{ "LEFT_SIDEBAR" }))
		{
			lua_getglobal(L, "Infinity_GetArea");
			lua_pushstring(L, "leftSidebarBackground");
			lua_callk(L, 1, 4, 0, nullptr);
			lua_settop(L, -2);
			const lua_Number nLeftSidebarBackgroundWidth = lua_tonumberx(L, -1, nullptr);
			lua_settop(L, -4);

			nAllowedOOBLeft = static_cast<int>(nAllowedOOBHorizontalBase + nLeftSidebarBackgroundWidth * fEffectiveZoom);
		}

		if (p_uiIsMenuOnStack(EngineVal<CString, false>{ "RIGHT_SIDEBAR" }))
		{
			lua_getglobal(L, "Infinity_GetArea");
			lua_pushstring(L, "rightSidebarBackground");
			lua_callk(L, 1, 4, 0, nullptr);
			lua_settop(L, -2);
			const lua_Number nRightSidebarBackgroundWidth = lua_tonumberx(L, -1, nullptr);
			lua_settop(L, -4);

			nAllowedOOBRight = static_cast<int>(nAllowedOOBHorizontalBase + nRightSidebarBackgroundWidth * fEffectiveZoom);
		}
	}

	////////////////
	// Check left //
	////////////////

	const int nAllowedWidth = pInfinity->nAreaX + nAllowedOOBLeft + nAllowedOOBRight;

	if (nViewPortWidth > nAllowedWidth)
	{
		// Center
		const int nNewX = (nAllowedWidth - nViewPortWidth) / 2 - nAllowedOOBLeft;

		if (*pX != nNewX)
		{
			// Snap - Viewport width too large
			*pX = nNewX;

			if (!bTheoretical)
			{
				pInfinity->m_ptCurrentPosExact.x = *pX * 10000;
				//bSetNoScrollCursor = true;

				if (pInfinity->m_ptScrollDest.x != -1)
				{
					pInfinity->m_ptScrollDest.x = *pX;
				}
			}
		}
	}
	else if (*pX < -nAllowedOOBLeft)
	{
		// Snap - x too far left
		*pX = -nAllowedOOBLeft;

		if (!bTheoretical)
		{
			pInfinity->m_ptCurrentPosExact.x = *pX * 10000;
			bSetNoScrollCursor = true;

			if (pInfinity->m_ptScrollDest.x != -1)
			{
				pInfinity->m_ptScrollDest.x = *pX;
			}
		}
	}
	else
	{
		const int nMaxAllowedXRight = (pInfinity->nAreaX - nViewPortWidth) + nAllowedOOBRight;

		if (*pX > nMaxAllowedXRight)
		{
			// Snap - x too far right
			*pX = nMaxAllowedXRight;

			if (!bTheoretical)
			{
				pInfinity->m_ptCurrentPosExact.x = *pX * 10000;
				bSetNoScrollCursor = true;

				if (pInfinity->m_ptScrollDest.x != -1)
				{
					pInfinity->m_ptScrollDest.x = *pX;
				}
			}
		}
	}

	////////////////////////////////////
	// Calculate allowed vertical OOB //
	////////////////////////////////////

	const int nAllowedOOBVerticalBase = bShowBlackSpace ? nViewPortHeight / 2 : 0;

	int nAllowedOOBBottom = 0;

	if (!p_uiIsHidden())
	{
		// Vanilla Bugfix: Don't predicate the other y-menu checks behind the actionbar
		// |
		if (pMenuStateOverrides != nullptr ? pMenuStateOverrides->bWorldActionbarOpen : p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_ACTIONBAR" }))
		{
			nAllowedOOBBottom = static_cast<int>(60 * fEffectiveZoom);
		}

		if (pMenuStateOverrides != nullptr ? pMenuStateOverrides->bWorldQuicklootOpen : p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_QUICKLOOT" }))
		{
			nAllowedOOBBottom *= 2;
		}

		// Vanilla Bugfix: Always allow the viewport to scroll down to where the dialog target is visible
		// |
		// | const char* sBottomItemName = nullptr;
		// |
		// | if (pMenuStateOverrides != nullptr ? pMenuStateOverrides->bWorldDialogOpen : p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_DIALOG" }))
		// | {
		// | 	sBottomItemName = "worldDialogBackground";
		// | }
		// | else if (pMenuStateOverrides != nullptr ? pMenuStateOverrides->bWorldMessagesOpen : p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_MESSAGES" }))
		// | {
		// | 	sBottomItemName = "messagesRect";
		// | }
		// |
		// | if (sBottomItemName != nullptr)
		// | {
		// | 	lua_getglobal(L, "Infinity_GetArea");
		// | 	lua_pushstring(L, sBottomItemName);
		// | 	lua_callk(L, 1, 4, 0, nullptr);
		// | 	const lua_Number nBottomMenuHeight = lua_tonumberx(L, -1, nullptr);
		// | 	lua_settop(L, -5);
		// |
		// | 	nAllowedOOBBottom = static_cast<int>(nAllowedOOBBottom + nBottomMenuHeight * fEffectiveZoom);
		// | }
		// |
		if (pMenuStateOverrides != nullptr ? pMenuStateOverrides->bWorldMessagesOpen : p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_MESSAGES" }))
		{
			lua_getglobal(L, "Infinity_GetArea");
			lua_pushstring(L, "messagesRect");
			lua_callk(L, 1, 4, 0, nullptr);
			const int nEffectiveMessagesHeight = static_cast<int>(lua_tointeger(L, -1) * fEffectiveZoom);
			lua_settop(L, -5);

			nAllowedOOBBottom += nEffectiveMessagesHeight;
		}
		// |
		lua_getglobal(L, "nameToItem");                                                     // 1 [ ..., nameToItem ]
		lua_pushstring(L, "worldDialogBackground");                                         // 2 [ ..., nameToItem, "worldDialogBackground" ]
		lua_gettable(L, -2);                                                                // 2 [ ..., nameToItem, worldDialogBackgroundLUD ]
		uiItem *const pWorldDialogBackground = static_cast<uiItem*>(lua_touserdata(L, -1));
		lua_pop(L, 2);                                                                      // 0 [ ... ]
		// |
		if (pWorldDialogBackground != nullptr)
		{
			const int nWorldDialogBackgroundY = getMenuY(pWorldDialogBackground->menu) + pWorldDialogBackground->area.y;
			const int nEffectiveDialogHeight = nViewPortHeight - static_cast<int>(nWorldDialogBackgroundY * fEffectiveZoom);
			const int nAllowedOOBBottomForDialog = (std::max)(0, nEffectiveDialogHeight);

			nAllowedOOBBottom = (std::max)(nAllowedOOBBottom, nAllowedOOBBottomForDialog);
		}
	}

	nAllowedOOBBottom = (std::max)(nAllowedOOBVerticalBase, nAllowedOOBBottom);

	///////////////
	// Check top //
	///////////////

	const int nAllowedHeight = pInfinity->nAreaY + nAllowedOOBVerticalBase + nAllowedOOBBottom;

	if (nViewPortHeight > nAllowedHeight)
	{
		// Center
		const int nNewY = (nAllowedHeight - nViewPortHeight) / 2 - nAllowedOOBVerticalBase;

		if (*pY != nNewY)
		{
			// Snap - Viewport height too large
			*pY = nNewY;

			if (!bTheoretical)
			{
				pInfinity->m_ptCurrentPosExact.y = *pY * 10000;
				//bSetNoScrollCursor = true;

				if (pInfinity->m_ptScrollDest.y != -1)
				{
					pInfinity->m_ptScrollDest.y = *pY;
				}
			}
		}
	}
	else if (*pY < -nAllowedOOBVerticalBase)
	{
		// Snap - y too far up
		*pY = -nAllowedOOBVerticalBase;

		if (!bTheoretical)
		{
			pInfinity->m_ptCurrentPosExact.y = *pY * 10000;
			bSetNoScrollCursor = true;

			if (pInfinity->m_ptScrollDest.y != -1)
			{
				pInfinity->m_ptScrollDest.y = *pY;
			}
		}
	}
	else
	{
		const int nMaxAllowedYBottom = (pInfinity->nAreaY - nViewPortHeight) + nAllowedOOBBottom;

		if (*pY > nMaxAllowedYBottom)
		{
			// Snap - y too far down
			*pY = nMaxAllowedYBottom;

			if (!bTheoretical)
			{
				pInfinity->m_ptCurrentPosExact.y = *pY * 10000;
				bSetNoScrollCursor = true;

				if (pInfinity->m_ptScrollDest.y != -1)
				{
					pInfinity->m_ptScrollDest.y = *pY;
				}
			}
		}
	}

	/////////////////////////////////
	// Check "at world edge" state //
	/////////////////////////////////

	if (bSetNoScrollCursor)
	{
		CGameArea *const pArea = pGame->m_gameAreas[pGame->m_visibleArea];

		// Patch: Only reset the cursor if it is edge scrolling
		// |
		if (pArea != nullptr && pArea->m_nScrollState >= 1 && pArea->m_nScrollState <= 8)
		{
			pArea->m_nScrollState = 9;
			pChitin->m_pObjectCursor->SetCursor(6, 0, -1);
		}
	}
}

static void adjustViewPosition(CInfinity* pInfinity, byte nScrollState, ExAdjustViewPositionOverrides* pExOverrides)
{
	const uint nCurrentTick = p_SDL_GetTicks();
	// |
	// Patch: Scroll based on microsecond measurements (versus the millisecond-based vanilla implementation)
	// |
	// | const uint nDeltaT = nCurrentTick >= pInfinity->m_nLastTickCount
	// | 	? (std::min)(nCurrentTick - pInfinity->m_nLastTickCount, 500U)
	// | 	: 500U;
	// |
	pInfinity->m_nLastTickCount = nCurrentTick;
	// |
	const TimeType nCurrentTime = getTime();
	const int nScrollUpdateDelta = static_cast<int>(nCurrentTime - nLastScrollTime);
	const int nDeltaT = (std::max)(1, (std::min)(nScrollUpdateDelta, 500000));
	nLastScrollTime = nCurrentTime;

	// Not scrolling
	if (nScrollState == 0)
	{
		return;
	}

	// Hit edge of scrollable area
	if (nScrollState == 9)
	{
		return;
	}

	// Patch: Allow theoretical movement
	// |
	if (pExOverrides == nullptr)
	{
		// Stop auto scrolling
		pInfinity->m_ptScrollDest.x = -1;
		pInfinity->m_ptScrollDest.y = -1;
	}

	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;

	const float fEffectiveZoom = pExOverrides == nullptr ? pInfinity->m_fZoom : pExOverrides->pMenuStateOverrides->fZoom;

	const int nSpeedBase = static_cast<int>(
		static_cast<float>(*CVidMode::p_SCREENHEIGHT)         // Internal resolution height
		/ pChitin->cVideo.pCurrentMode->nHeight               // Window height
		/ (*CInfinity::p_MAXZOOM_OUT + 1.0f - fEffectiveZoom) // Zoom factor
		* pGame->GetScrollSpeed());                           // Scroll speed

	// Patch: Scroll based on microsecond measurements (versus the millisecond-based vanilla implementation)
	// |
	// | const int nSpeedFast   = nSpeedBase * 200;
	// | const int nSpeedMedium = nSpeedBase * 150;
	// | const int nSpeedSlow   = nSpeedBase * 100;
	// |
	const float nSpeedSlow   = nSpeedBase * 0.1f;
	const float nSpeedMedium = nSpeedSlow * 1.5f;
	const float nSpeedFast   = nSpeedSlow * 2.0f;

	// Vanilla Bugfix: Don't reset exact-coordinate movement
	// |
	// | const int nExactX = pInfinity->nNewX * 10000;
	// | const int nExactY = pInfinity->nNewY * 10000;
	// |
	// | pInfinity->m_ptCurrentPosExact.x = nExactX;
	// | pInfinity->m_ptCurrentPosExact.y = nExactY;
	// |
	CPoint *const pPosExact = pExOverrides == nullptr ? &pInfinity->m_ptCurrentPosExact : pExOverrides->pPosExact;
	int nExactX = pPosExact->x;
	int nExactY = pPosExact->y;

	// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
	// |
	// | int nDestX;
	// | int nDestY;

	switch (nScrollState)
	{
		case 1: // Up
		{
			const int nExactDestY = nExactY - static_cast<int>(nDeltaT * nSpeedMedium);

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | nDestX = nExactX / 10000;
			// | nDestY = nExactDestY / 10000;

			nExactY = nExactDestY;
			break;
		}
		case 2: // Right + Up
		{
			const int nExactDestX = nExactX + static_cast<int>(nDeltaT * nSpeedMedium);
			const int nExactDestY = nExactY - static_cast<int>(nDeltaT * nSpeedSlow);

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | nDestX = nExactDestX / 10000;
			// | nDestY = nExactDestY / 10000;

			nExactX = nExactDestX;
			nExactY = nExactDestY;
			break;
		}
		case 3: // Right
		{
			const int nExactDestX = nExactX + static_cast<int>(nDeltaT * nSpeedFast);

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | nDestX = nExactDestX / 10000;
			// | nDestY = nExactY / 10000;

			nExactX = nExactDestX;
			break;
		}
		case 4: // Right + Down
		{
			const int nExactDestX = nExactX + static_cast<int>(nDeltaT * nSpeedMedium);
			const int nExactDestY = nExactY + static_cast<int>(nDeltaT * nSpeedSlow);

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | nDestX = nExactDestX / 10000;
			// | nDestY = nExactDestY / 10000;

			nExactX = nExactDestX;
			nExactY = nExactDestY;
			break;
		}
		case 5: // Down
		{
			const int nExactDestY = nExactY + static_cast<int>(nDeltaT * nSpeedMedium);

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | nDestX = nExactX / 10000;
			// | nDestY = nExactDestY / 10000;

			nExactY = nExactDestY;
			break;
		}
		case 6: // Left + Down
		{
			const int nExactDestX = nExactX - static_cast<int>(nDeltaT * nSpeedMedium);
			const int nExactDestY = nExactY + static_cast<int>(nDeltaT * nSpeedSlow);

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | nDestX = nExactDestX / 10000;
			// | nDestY = nExactDestY / 10000;

			nExactX = nExactDestX;
			nExactY = nExactDestY;
			break;
		}
		case 7: // Left
		{
			const int nExactDestX = nExactX - static_cast<int>(nDeltaT * nSpeedFast);

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | nDestX = nExactDestX / 10000;
			// | nDestY = nExactY / 10000;

			nExactX = nExactDestX;
			break;
		}
		case 8: // Left + Up
		{
			const int nExactDestX = nExactX - static_cast<int>(nDeltaT * nSpeedMedium);
			const int nExactDestY = nExactY - static_cast<int>(nDeltaT * nSpeedSlow);

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | nDestX = nExactDestX / 10000;
			// | nDestY = nExactDestY / 10000;

			nExactX = nExactDestX;
			nExactY = nExactDestY;
			break;
		}
		default:
		{
			return;
		}
	}

	// Patch: Allow theoretical movement
	// |
	if (pExOverrides == nullptr)
	{
		// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
		// |
		// | pInfinity->FitViewPosition(&nDestX, &nDestY, &pInfinity->rViewPort);
		// | pInfinity->nNewX = nDestX;
		// | pInfinity->nNewY = nDestY;
		// |
		pPosExact->x = nExactX;
		pPosExact->y = nExactY;
		setViewPositionFromExact(pInfinity);
	}
	else
	{
		const int nX = nExactX / 10000;
		const int nY = nExactY / 10000;

		int nFitX = nX;
		int nFitY = nY;
		fitViewPosition(pInfinity, &nFitX, &nFitY, pExOverrides->pViewPort, pExOverrides->pMenuStateOverrides, true);

		if (nFitX != nX)
		{
			nExactX = nFitX * 10000;
		}

		if (nFitY != nY)
		{
			nExactY = nFitY * 10000;
		}

		CPoint *const pPos = pExOverrides->pPos;
		pPos->x = nFitX;
		pPos->y = nFitY;

		pPosExact->x = nExactX;
		pPosExact->y = nExactY;
	}
}

static int clampStep(int distance, int speed, int minStep)
{
	if (std::abs(distance) <= std::abs(minStep)) return distance;
	const int nStep = distance / speed;
	return nStep >= 0 ? (std::max)(minStep, nStep) : (std::min)(nStep, -minStep);
}

static ExpScrollResult expScrollNumSteps(int src, int dst, int minStep, int threshold, int speed)
{
	if (dst > src)
	{
		minStep = -minStep;
	}

	int nStepAmount = (src - dst) / speed;

	if (nStepAmount == 0)
	{
		return { false, ExpScrollEndReason::GRANULARITY, 1 }; // Hit granularity limit; no progress can be made at higher speeds
	}

	bool hadNonMinStep = false;
	int nStepCount = 2;

	for (int cur = src;; ++nStepCount)
	{
		if (std::abs(nStepAmount) < std::abs(minStep))
		{
			nStepAmount = minStep;
		}
		else
		{
			hadNonMinStep = true;
		}

		cur -= nStepAmount;

		if (std::abs(cur - dst) <= threshold)
		{
			return { hadNonMinStep, ExpScrollEndReason::THRESHOLD, nStepCount };
		}

		nStepAmount = (cur - dst) / speed;

		if (nStepAmount == 0)
		{
			return { hadNonMinStep, ExpScrollEndReason::NORMAL, nStepCount };
		}
	}
}

static int expScrollScaleSpeedToTime(int src, int dst, int minStep, int threshold, int microsecondDelta, TimeType targetMicroseconds)
{
	if (std::abs(src - dst) <= threshold)
	{
		return 1;
	}

	for (int speed = 1;; ++speed)
	{
		const ExpScrollResult result = expScrollNumSteps(src, dst, minStep, threshold, speed);
		const ExpScrollEndReason endReason = result.endReason;
		const int nSteps = result.nStepCount;

		if (!result.bHadNonMinStep || endReason == ExpScrollEndReason::GRANULARITY || nSteps * microsecondDelta >= targetMicroseconds)
		{
			return speed;
		}
	}
}

/////////////////
// SDL Utility //
/////////////////

static int getWindowRefreshRate()
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	SDL_Window *const pWindow = pChitin->cVideo.pCurrentMode->m_pWindow;
#ifdef _WIN32
	SDL_VideoDisplay *const pVideoDisplay = p_SDL_GetDisplayForWindow(pWindow);
	return pVideoDisplay->current_mode.refresh_rate;
#else
	// SDL_GetDisplayForWindow is file-static in the Linux build
	struct DisplayMode { unsigned int format; int w; int h; int refresh_rate; void* driverdata; }; // SDL_DisplayMode
	static const auto getWindowDisplayMode = exeFunction<int(*)(SDL_Window*, DisplayMode*)>("SDL_GetWindowDisplayMode");
	DisplayMode mode;
	return getWindowDisplayMode != nullptr && getWindowDisplayMode(pWindow, &mode) == 0 && mode.refresh_rate > 0
		? mode.refresh_rate : 60; // the vsync pacing divides by it
#endif
}

static bool isFullscreen()
{
	SDL_Window *const pWindow = (*p_g_pBaldurChitin)->cVideo.pCurrentMode->m_pWindow;
	return (p_SDL_GetWindowFlags(pWindow) & (SDL_WindowFlags::SDL_WINDOW_FULLSCREEN | SDL_WindowFlags::SDL_WINDOW_FULLSCREEN_DESKTOP)) != 0;
}

///////////////////
// Lua Functions //
///////////////////

TimeType EEex::GetMicroseconds()
{
	return getTime() - getInitTime();
}

void EEex::SetUncapFPSEnabled(bool bEnabled)
{
	if (bUncapFPSEnabled == bEnabled)
	{
		return;
	}

	lua_State *const L = sharedState().LuaState();

	// Perform full Lua GC so the new Lua GC strategy is starting with a clean base.
	lua_gc(L, LUA_GCCOLLECT, 0); // Might be completing a partially done GC pass.
	lua_gc(L, LUA_GCCOLLECT, 0); // Runs a full pass, reclaiming all available memory.

	if (bEnabled)
	{
		lua_gc(L, LUA_GCSTOP, 0);
	}
	else
	{
		lua_gc(L, LUA_GCRESTART, 0);
	}

	bUncapFPSEnabled = bEnabled;
}

void EEex::SetVSyncEnabled(bool bEnable, bool bResetDevice)
{
#ifdef _WIN32 // the Linux engine renders with OpenGL only
	if (*p_g_drawBackend == RendererType::RENDERER_DX9)
	{
		p_d3d->d3dpp.PresentationInterval = bEnable ? D3DPRESENT_INTERVAL_DEFAULT : D3DPRESENT_INTERVAL_IMMEDIATE;
		p_d3d->forceReset = true;

		if (bResetDevice)
		{
			CBaldurChitin* const pChitin = *p_g_pBaldurChitin;
			CVidMode* const pVidMode = pChitin->cVideo.pCurrentMode;
			pChitin->OnResizeWindow(pVidMode->nWidth, pVidMode->nHeight);
		}
	}
	else
#endif
	{
		p_SDL_GL_SetSwapInterval(bEnable);
	}

	bVSyncEnabled = bEnable;
}

void EEex::UpdateLastScrollTime()
{
	nLastScrollTime = getTime();
}

void EEex::OpenDebugWindow()
{
	if (!IsDebugWindowOpen())
	{
		CreateDebugWindow();
	}
}

///////////
// Hooks //
///////////

void EEex::Fix_Hook_HandleMiddleMouseDrag(SDL_Event* pEvent)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;
	CInfinity *const pInfinity = &pGame->m_gameAreas[pGame->m_visibleArea]->m_cInfinity;

	if (EEex::UncapFPS_RemoveMiddleMouseScrollMultiplier)
	{
		CPoint exactWorldCoordinateSpacePoint;
		cursorToExactWorldCoordinateSpace(pInfinity, pEvent->motion.xrel, pEvent->motion.yrel, &exactWorldCoordinateSpacePoint);

		pInfinity->m_ptCurrentPosExact.x -= exactWorldCoordinateSpacePoint.x;
		pInfinity->m_ptCurrentPosExact.y -= exactWorldCoordinateSpacePoint.y;
	}
	else
	{
		pInfinity->m_ptCurrentPosExact.x -= static_cast<int>(pEvent->motion.xrel * 10000 * pInfinity->m_fZoom);
		pInfinity->m_ptCurrentPosExact.y -= static_cast<int>(pEvent->motion.yrel * 10000 * pInfinity->m_fZoom);
	}

	// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
	// |
	// | pInfinity->SetViewPosition(pInfinity->m_ptCurrentPosExact.x / 10000, pInfinity->m_ptCurrentPosExact.y / 10000, 0);
	// |
	setViewPositionFromExact(pInfinity);

	pChitin->m_pEngineWorld->m_bMButtonDragged = 1;
}

void EEex::UncapFPS_Hook_OnAfterAreaEdgeScrollPossiblyStarted(CGameArea* pArea)
{
	if (pArea->m_nScrollState < 1 || pArea->m_nScrollState > 8)
	{
		// Not edge scrolling
		return;
	}

	int nTestOffsetX = 0;
	int nTestOffsetY = 0;

	switch (pArea->m_nScrollState)
	{
		case 1:                    nTestOffsetY = -1; break; //         Up
		case 2: nTestOffsetX =  1; nTestOffsetY = -1; break; // Right + Up
		case 3: nTestOffsetX =  1;                    break; // Right
		case 4: nTestOffsetX =  1; nTestOffsetY =  1; break; // Right + Down
		case 5:                    nTestOffsetY =  1; break; //         Down
		case 6: nTestOffsetX = -1; nTestOffsetY =  1; break; // Left  + Down
		case 7: nTestOffsetX = -1;                    break; // Left
		case 8: nTestOffsetX = -1; nTestOffsetY = -1; break; // Left  + Up
	}

	CInfinity *const pInfinity = &pArea->m_cInfinity;

	const int nTestX = pInfinity->nNewX + nTestOffsetX;
	const int nTestY = pInfinity->nNewY + nTestOffsetY;

	int nFitX = nTestX;
	int nFitY = nTestY;
	fitViewPosition(pInfinity, &nFitX, &nFitY, &pInfinity->rViewPort, nullptr, true);

	if (nFitX != nTestX || nFitY != nTestY)
	{
		// Already hit the edge of the scrollable area. Preemptively stop the scrolling state so
		// the "scrolling" cursor doesn't flash - which can happen with the uncapped fps because
		// the scrolling system was reworked to operate on exact coordinates, which might take a
		// few frames for its small movements to accumulate to a full pixel, where the usual edge
		// detection takes place.

		pArea->m_nScrollState = 9;
		(*p_g_pBaldurChitin)->m_pObjectCursor->SetCursor(6, 0, -1);
	}
}

static void setShaderResolution()
{
	CVidMode *const pVidMode = (*p_g_pBaldurChitin)->cVideo.pCurrentMode;

	const GLint nProgramLocation = p_gl->programs[0].p;

	const GLint uResolutionXLocation = (*p_glGetUniformLocation)(nProgramLocation, "uResolutionX");
	(*p_glUniform1i)(uResolutionXLocation, pVidMode->nWidth);

	const GLint uResolutionYLocation = (*p_glGetUniformLocation)(nProgramLocation, "uResolutionY");
	(*p_glUniform1i)(uResolutionYLocation, pVidMode->nHeight);
}

void EEex::UncapFPS_Hook_OnAfterDrawInit()
{
	//setShaderResolution();

	lua_State *const L = *p_g_lua;
	luaCallProtected(L, 0, 0, [&](int _)
	{
		lua_getglobal(L, "EEex_UncapFPS_LuaHook_OnAfterDrawInit");
	});
}

void EEex::UncapFPS_Hook_OnAfterWindowResized()
{
	lua_State *const L = *p_g_lua;
	luaCallProtected(L, 0, 0, [&](int _)
	{
		lua_getglobal(L, "EEex_Menu_LuaHook_OnWindowSizeChanged");
	});

	//setShaderResolution();
}

void EEex::UncapFPS_Hook_OnBeforeWorldScreenDeactivated()
{
	beforeWorldScreenDeactivatedMenuStates.bWorldActionbarOpen = p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_ACTIONBAR" });
	beforeWorldScreenDeactivatedMenuStates.bWorldDialogOpen    = p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_DIALOG"    });
	beforeWorldScreenDeactivatedMenuStates.bWorldMessagesOpen  = p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_MESSAGES"  });
	beforeWorldScreenDeactivatedMenuStates.bWorldQuicklootOpen = p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_QUICKLOOT" });
}

static TimeType getScreenShakeMagnitudeLockChangeInterval()
{
	return 1000000 * 8 / *CChitin::p_TIMER_UPDATES_PER_SECOND;
}

void CInfinity::Override_SetScreenShake(int bScreenShake, ushort duration, CPoint* screenShakeDelta)
{
	this->m_bScreenShake = bScreenShake;

	this->m_screenShakeDelta.x = screenShakeDelta->x * 1024;
	this->m_screenShakeDelta.y = screenShakeDelta->y * 1024;

	this->m_screenShakeDecrease.x = std::abs(this->m_screenShakeDelta.x) / duration;
	this->m_screenShakeDecrease.y = std::abs(this->m_screenShakeDelta.y) / duration;

	// Patch: Handle screen shakes using time (not ticks)
	// |
	const TimeType nTime = getTime();
	bScreenShakeMagnitudeLocked = rand() % 2 == 0;
	nScreenShakeNextMagnitudeLockChange = nTime + (rand() % getScreenShakeMagnitudeLockChangeInterval());
	nScreenShakeNextUpdateTime = nTime;
}

void EEex::UncapFPS_Hook_HandleScreenShake(CInfinity* pInfinity)
{
	nScreenShakeSavedX = pInfinity->nNewX;
	nScreenShakeSavedY = pInfinity->nNewY;
	pInfinity->SetViewPosition(pInfinity->nNewX + pInfinity->m_screenShakeDelta.x / 1024, pInfinity->nNewY + pInfinity->m_screenShakeDelta.y / 1024, 1);

	// Patch: Handle screen shakes using time (not ticks)
	// |
	const TimeType nTime = getTime();
	// |
	if (nTime >= nScreenShakeNextMagnitudeLockChange)
	{
		bScreenShakeMagnitudeLocked = !bScreenShakeMagnitudeLocked;
		nScreenShakeNextMagnitudeLockChange += getScreenShakeMagnitudeLockChangeInterval();
	}
	// |
	if (nTime < nScreenShakeNextUpdateTime)
	{
		return;
	}
	// |
	nScreenShakeNextUpdateTime += 1000000 / *CChitin::p_TIMER_UPDATES_PER_SECOND;

	// Patch: Handle screen shakes using time (not ticks)
	// |
	// | if (pInfinity->m_screenShakeDelta.x < 1 || (nGameTime & 7) > 3) // nGameTime: Eight ticks on, Eight ticks off
	// |
	if (pInfinity->m_screenShakeDelta.x < 1 || bScreenShakeMagnitudeLocked) // nGameTime: Eight ticks on, Eight ticks off
	{
		pInfinity->m_screenShakeDelta.x = -pInfinity->m_screenShakeDelta.x;
	}
	else
	{
		const int nEffectiveShakeDeltaX = (std::min)(pInfinity->m_screenShakeDelta.x, pInfinity->m_screenShakeDecrease.x);
		pInfinity->m_screenShakeDelta.x = nEffectiveShakeDeltaX - pInfinity->m_screenShakeDelta.x; // Flips delta sign

		if ((p_rand() & 0x7FFF) * 2 < 0x8000) // 50% chance to flip sign again
		{
			pInfinity->m_screenShakeDelta.x = -pInfinity->m_screenShakeDelta.x;
		}
	}

	// Patch: Handle screen shakes using time (not ticks)
	// |
	// | if (pInfinity->m_screenShakeDelta.y < 1 || (nGameTime & 7) > 3) // nGameTime: Eight ticks on, Eight ticks off
	// |
	if (pInfinity->m_screenShakeDelta.y < 1 || bScreenShakeMagnitudeLocked) // nGameTime: Eight ticks on, Eight ticks off
	{
		pInfinity->m_screenShakeDelta.y = -pInfinity->m_screenShakeDelta.y;
	}
	else
	{
		const int nEffectiveShakeDeltaY = (std::min)(pInfinity->m_screenShakeDelta.y, pInfinity->m_screenShakeDecrease.y);
		pInfinity->m_screenShakeDelta.y = nEffectiveShakeDeltaY - pInfinity->m_screenShakeDelta.y; // Flips delta sign

		if ((p_rand() & 0x7FFF) * 2 < 0x8000) // 50% chance to flip sign again
		{
			pInfinity->m_screenShakeDelta.y = -pInfinity->m_screenShakeDelta.y;
		}
	}
}

void EEex::UncapFPS_Hook_HandleScreenShakePost(CInfinity* pInfinity)
{
	pInfinity->FitViewPosition(&nScreenShakeSavedX, &nScreenShakeSavedY, &pInfinity->rViewPort);

	pInfinity->nNewX = nScreenShakeSavedX;
	pInfinity->nNewY = nScreenShakeSavedY;

	pInfinity->m_ptCurrentPosExact.x = nScreenShakeSavedX * 10000;
	pInfinity->m_ptCurrentPosExact.y = nScreenShakeSavedY * 10000;

	pInfinity->m_updateListenPosition = 1;

	if (pInfinity->m_screenShakeDelta.x == 0 && pInfinity->m_screenShakeDelta.y == 0)
	{
		pInfinity->m_bScreenShake = 0;
	}
}

void EEex::UncapFPS_Hook_HandleTransitionMenuFade()
{
	p_DrawDisable(DrawFeature::DRAW_TEXTURE_2D);
	p_DrawEnable(DrawFeature::DRAW_BLEND);
	p_DrawBlendFunc(DrawBlend::DRAW_SRC_ALPHA, DrawBlend::DRAW_ONE_MINUS_SRC_ALPHA);
	p_DrawColor(p_transition->opacity << 24);

	const CRect rScreen { 0, 0, *CVidMode::p_SCREENWIDTH, *CVidMode::p_SCREENHEIGHT };
	p_DrawQuad(&rScreen, &rScreen);

	p_DrawDisable(DrawFeature::DRAW_BLEND);

	// Patch: Handle uncapped fps
	// |
	// | if (p_transition->state == 1)
	// | {
	// | 	p_transition->opacity += 75;
	// | }
	// | else if (p_transition->state == 2)
	// | {
	// | 	p_transition->opacity -= 75;
	// | }
	// |
	// | if (p_transition->opacity <= 0)
	// | {
	// | 	p_transition->state = 0;
	// | 	p_transition->opacity = 0;
	// | 	p_transition->prevMenu = nullptr;
	// | 	p_transition->newMenu = nullptr;
	// | }
	// | else if (p_transition->opacity >= 255)
	// | {
	// | 	p_transition->state = 2;
	// | 	p_transition->opacity = 255;
	// |
	// | 	p_uiPop(p_transition->prevMenu->name);
	// | 	p_uiPush(p_transition->newMenu->name);
	// | }
	// |
	const TimeType nCurrentTime = getTime();
	// |
	if (nCurrentTime >= nTransitionEndTime)
	{
		if (p_transition->state == 1)
		{
			nTransitionStartTime = nCurrentTime;
			nTransitionEndTime = nTransitionStartTime + 133333;

			p_transition->state = 2;
			p_transition->opacity = 255;

			p_uiPop(p_transition->prevMenu->name);
			p_uiPush(p_transition->newMenu->name);
		}
		else if (p_transition->state == 2)
		{
			p_transition->state = 0;
			p_transition->opacity = 0;
			p_transition->prevMenu = nullptr;
			p_transition->newMenu = nullptr;
		}
	}
	else
	{
		const TimeType nCurrentProgress = nCurrentTime - nTransitionStartTime;
		const TimeType nTotalDistance = nTransitionEndTime - nTransitionStartTime;
		const float fPercent = static_cast<float>(nCurrentProgress) / nTotalDistance;

		if (p_transition->state == 1)
		{
			p_transition->opacity = static_cast<int>(255 * fPercent);
		}
		else if (p_transition->state == 2)
		{
			p_transition->opacity = 255 - static_cast<int>(255 * fPercent);
		}
	}
}

///////////////
// Overrides //
///////////////

void EEex::Override_DrawReadPixels(int x, int y, int width, int height, byte* pixels)
{
	// Patch: The following calls corrupt the engine's buffer. This normally doesn't matter because the engine always
	// |      renders after processing input / running the logic routine, which restores the buffer to a normal state.
	// |      EEex's FPS uncap code doesn't necessarily render after these events, allowing the corrupted buffer to be
	// |      presented. Set `nNumRendersNeededBeforeFlip` here so that the fps uncap code doesn't flip this corrupted
	// |      buffer, instead waiting for the next frame to render. Missing a frame doesn't matter here because this
	// |      routine is only called when saving.
	// |
	if (*p_g_drawBackend == RendererType::RENDERER_DX9)
	{
		nNumRendersNeededBeforeFlip = 2;
		p_DrawReadPixels_DX(x, y, width, height, pixels);
	}
	else
	{
		nNumRendersNeededBeforeFlip = 1;
		p_DrawReadPixels_GL(x, y, width, height, pixels);
	}
}

static void trackSyncUpdateDelta(TimeType nStartTime)
{
	const int nSyncUpdateDelta = static_cast<int>(nStartTime - nLastSyncUpdateTime);
	nLastSyncUpdateTime = nStartTime;
	averageSyncUpdateDelta.push(nStartTime, nSyncUpdateDelta);
	averageSyncUpdateDelta.recalculate(nStartTime);
}

static void scheduleFullTick(const TimeType nEndTime, const TimeType nLateBy)
{
	const TimeType nIdealFrameInterval = 1000000 / *CChitin::p_TIMER_UPDATES_PER_SECOND;
	nTargetNextFullTickStartTime += nIdealFrameInterval + (nLateBy / 10);
}

static void doSyncUpdate(CChitin *const pChitin, lua_State *const L)
{
	nNumRendersNeededBeforeFlip = (std::max)(1, nNumRendersNeededBeforeFlip);

	for (; nNumRendersNeededBeforeFlip > 0; --nNumRendersNeededBeforeFlip)
	{
		const TimeType nRenderStartTime = getTime();
		pChitin->virtual_SynchronousUpdate();
		const TimeType nRenderEndTime = getTime();

		if (IsDebugWindowOpen())
		{
			rollingRenderTime.Plot("Render Time", nRenderEndTime, nRenderEndTime - nRenderStartTime);
		}

		if (bUncapFPSEnabled)
		{
			const TimeType nLuaGCStartTime = getTime();
			lua_gc(L, LUA_GCSTEP, EEex::UncapFPS_LuaGCSteps);
			const TimeType nLuaGCEndTime = getTime();

			if (IsDebugWindowOpen())
			{
				rollingLuaGCTime.Plot("Lua GC Time", nLuaGCEndTime, nLuaGCEndTime - nLuaGCStartTime);
			}
		}
	}
}

static void checkDoSyncUpdate(CChitin *const pChitin, lua_State *const L)
{
	pChitin->m_displayStale = 1;

	if (pChitin->m_displayStale == 1)
	{
		pChitin->m_displayStale = 0;
		pChitin->m_bInSyncUpdate = 1;

		doSyncUpdate(pChitin, L);

		pChitin->m_bInSyncUpdate = 0;
		pChitin->m_AIStale = 1;
	}
}

static void flip(CChitin *const pChitin)
{
	if (nNumRendersNeededBeforeFlip > 0)
	{
		return;
	}

	nNumRendersNeededBeforeFlip = 1;

	const TimeType nFlipStartTime = getTime();
	pChitin->cVideo.pCurrentMode->Flip(true);
	const TimeType nFlipEndTime = getTime();

	const TimeType nTimeBetweenFlipEnds = nFlipEndTime - nLastFlipEndTime;
	nLastFlipEndTime = nFlipEndTime;

	if (IsDebugWindowOpen())
	{
		rollingTimeBetweenFlipEnds.Plot("Time Between Flip Ends", nFlipEndTime, nTimeBetweenFlipEnds);
	}

	const TimeType nFlipTimeTaken = nFlipEndTime - nFlipStartTime;
	averageFlipTime.update(nFlipTimeTaken);

	if (IsDebugWindowOpen())
	{
		rollingFlipTime.Plot("Flip Time", nFlipEndTime, nFlipTimeTaken);
	}

	if (bVSyncEnabled)
	{
		const int nWindowRefreshRate = getWindowRefreshRate();
		const bool bIsFullscreen = isFullscreen();
		const int nVSyncMaxHz = EEex::UncapFPS_FullscreenVRR && bIsFullscreen ? nWindowRefreshRate - 3 : nWindowRefreshRate;

		const TimeType nTargetFlipHz = EEex::UncapFPS_FPSLimitEnabled ? (std::min)(EEex::UncapFPS_FPSLimit, nVSyncMaxHz) : nVSyncMaxHz;
		const TimeType nTargetNextFlipCallEndTime = nFlipEndTime + (1000000 / nTargetFlipHz);

		nTargetNextFlipCallStartTime = nTargetNextFlipCallEndTime - averageFlipTime.get();
	}
	else if (EEex::UncapFPS_FPSLimitEnabled)
	{
		const TimeType nTargetNextFlipCallEndTime = nFlipEndTime + (1000000 / EEex::UncapFPS_FPSLimit);
		nTargetNextFlipCallStartTime = nTargetNextFlipCallEndTime - averageFlipTime.get();
	}
	else
	{
		nTargetNextFlipCallStartTime = nFlipEndTime;
	}
}

static int CChitin_InitInstance(CChitin* pThis)
{
	EngineVal<CString> sVersion = CChitin::GetVersionString();
	p_SDL_Log("%s %s\n", CChitin::p_m_sGameName->m_pchData, sVersion->m_pchData);

	for (auto pNode = pThis->lEngines.m_pNodeHead; pNode != nullptr; pNode = pNode->pNext)
	{
		CWarp *const pWarp = pNode->data;

		if (pWarp != nullptr)
		{
			pWarp->virtual_EngineInitialized();
		}
	}

	if (pThis->pStartingEngine == nullptr)
	{
		pThis->virtual_ShutDown(-1, nullptr, nullptr);
	}
	else
	{
		pThis->virtual_SelectEngine(pThis->pStartingEngine);
	}

	CVidMode *const pVidMode = pThis->cVideo.pCurrentMode;
	pThis->OnResizeWindow(pVidMode->nWidth, pVidMode->nHeight);

	pThis->bServicingEnabled = 1;

	*CChitin::p_TIMER_UPDATES_PER_SECOND = p_BGGetPrivateProfileInt("Program Options", "Maximum Frame Rate", 30);

	if (*CChitin::p_TIMER_UPDATES_PER_SECOND > 90)
	{
		*CChitin::p_TIMER_UPDATES_PER_SECOND = 30;
	}

	const int nLogFrameTimes = p_BGGetPrivateProfileInt("Graphics", "Log Frame Times", 0);

	if (nLogFrameTimes > 0)
	{
		const time_t time = _time64(nullptr);
		const tm *const pLocalTime = _localtime64(&time);

		const char *const sFilePath = p_va("home:/framelog_%02d_%2d_%d_%02d-%02d-%02d.csv", pLocalTime->tm_mon, pLocalTime->tm_mday,
			1900 + pLocalTime->tm_year, pLocalTime->tm_hour, pLocalTime->tm_min, pLocalTime->tm_sec);

		const char *const sRealFilePath = p_dimmResolveFileName(sFilePath);
		pThis->m_fFrameTimeLog = fopen(sRealFilePath, "wb");

		const char *const sFirstLogLine = p_va("timestamp,render,game,path,avg\n");
		fwrite(sFirstLogLine, strlen(sFirstLogLine), 1, pThis->m_fFrameTimeLog);
	}

	if (nLogFrameTimes == 2)
	{
		pThis->m_bLogFrames = 1;
	}

	return 1;
}

int CChitin::Override_WinMain()
{
	this->m_sCommandLine = "";
	this->ParseCommandLine();

	if (!this->virtual_InitializeServices())
	{
		this->virtual_ShutDown(-1, nullptr, nullptr);
	}

	this->virtual_LoadOptions();
	CChitin_InitInstance(this);

	while (true)
	{
		// Patch: Moved into CChitin::Update() so the uncap code can control when it executes
		// |
		// | this->ProcessEvents();
		// |
		this->Update();
	}
}

void CChitin::Override_Update()
{
	const bool bManualFrameControl = this->m_bManualFrameControl;
	bool bFlipped = false;

	if (bUncapFPSEnabled && getTime() >= nTargetNextFlipCallStartTime && !bManualFrameControl)
	{
		flip(this);
		bFlipped = true;
	}

	this->ProcessEvents();

	//////////////////////////////////////////////////////////////////////
	// Dump Lua values that were not properly cleaned up from the stack //
	//////////////////////////////////////////////////////////////////////

	lua_State *const L = *p_g_lua;

	for (int nIndex = lua_gettop(L); nIndex > 0; --nIndex)
	{
		const int nType = lua_type(L, nIndex);

		if (nType == LUA_TBOOLEAN)
		{
			p_SDL_Log("%d: %s", nIndex, lua_toboolean(L, nIndex) ? "true" : "false");
		}
		else if (nType == LUA_TNUMBER)
		{
			p_SDL_Log("%d: %g", nIndex, lua_tonumberx(L, nIndex, nullptr));
		}
		else if (nType == LUA_TSTRING)
		{
			p_SDL_Log("%d: %s", nIndex, lua_tolstring(L, nIndex, nullptr));
		}
		else
		{
			const char *const sTypeName = lua_typename(L, nType);

			if (sTypeName != nullptr)
			{
				p_SDL_Log("%d: %s", nIndex, sTypeName);
			}
			else
			{
				p_SDL_Log("%d: %d", nIndex, nType);
			}
		}
	}

	const TimeType nStartTime = getTime();

	// Patch: Run "full ticks" at 30tps like normal, and (if uncapped) run in-between "light" ticks that only render the game
	// |
	if (!bUncapFPSEnabled || nStartTime >= nTargetNextFullTickStartTime || bManualFrameControl)
	{
		if (IsDebugWindowOpen())
		{
			rollingTimeBetweenFullUpdates.Plot("Time Between Full Updates", nStartTime, nStartTime - nLastFullTickStartTime);
			rollingFullUpdatePhase.Plot("Full Update Phase", nStartTime, nStartTime - nLastFlipEndTime);
			rollingFullUpdateLateBy.Plot("Full Update Late By", nStartTime, nStartTime - nTargetNextFullTickStartTime);
		}

		nLastFullTickStartTime = nStartTime;

		trackSyncUpdateDelta(nStartTime);
		bFullTick = true;

		/////////////////
		// Search tick //
		/////////////////

		const uint nSearchStart = p_SDL_GetTicks();

		p_SearchThreadMain();

		this->m_nSearchTimer = p_SDL_GetTicks() - nSearchStart;

		/////////////////
		// Fade sounds //
		/////////////////

		p_fadeSounds();

		////////////////
		// Logic tick //
		////////////////

		const uint nAsyncStartTicks = p_SDL_GetTicks();

		const TimeType nLogicStart = getTime();
		this->virtual_AsynchronousUpdate(0, 0, 0, 0, 0);
		const TimeType nLogicEnd = getTime();

		this->m_nGameTimer = p_SDL_GetTicks() - nAsyncStartTicks;

		if (IsDebugWindowOpen())
		{
			rollingLogicTime.Plot("Logic Time", nLogicEnd, nLogicEnd - nLogicStart);
		}

		/////////////////
		// Render tick //
		/////////////////

		const uint nSyncStart = p_SDL_GetTicks();

		// The saved `bManualFrameControl` value MUST be used here due to the above `this->virtual_AsynchronousUpdate()` call,
		// which might have unset `bManualFrameControl`. The back buffer holds an invalid frame in this situation; by using the
		// saved `bManualFrameControl` value we always render, preventing that invalid frame from being flipped.
		if (!bUncapFPSEnabled || bManualFrameControl)
		{
			checkDoSyncUpdate(this, L);

			if (!bManualFrameControl)
			{
				flip(this);
			}
		}

		this->m_nRenderTimer = p_SDL_GetTicks() - nSyncStart;

		//////////////////
		// Network tick //
		//////////////////

		this->cNetwork.ThreadLoop();

		////////////////////
		// All ticks done //
		////////////////////

		this->m_nFullFrameTimer = p_SDL_GetTicks() - nSearchStart;

		/////////////////////
		// tick_cucumber() //
		/////////////////////

		if (this->m_bEnableCucumber)
		{
			lua_getglobal(L, "tick_cucumber");

			if (lua_pcallk(L, 0, 0, 0, 0, nullptr) != LUA_OK)
			{
				p_SDL_Log("CUCUMBER: %s", lua_tolstring(L, -1, nullptr));
				lua_settop(L, -2);
			}
		}

		////////////////
		// Delay loop //
		////////////////

		const TimeType nFullUpdateEndTime = getTime();

		if (IsDebugWindowOpen())
		{
			rollingFullUpdateTime.Plot("Full Update Time", nFullUpdateEndTime, nFullUpdateEndTime - nStartTime);
		}

		// Patch: Don't sleep to target 30fps when uncapped
		// |
		if (!bUncapFPSEnabled)
		{
			const int nTargetMilliseconds = 1000 / *CChitin::p_TIMER_UPDATES_PER_SECOND;

			if (this->m_nFullFrameTimer < nTargetMilliseconds && !this->m_bManualFrameControl)
			{
				p_SDL_Delay(nTargetMilliseconds - this->m_nFullFrameTimer);
			}
		}
		else
		{
			const TimeType nEndTime = getTime();
			const TimeType nLateBy = nStartTime - nTargetNextFullTickStartTime;

			scheduleFullTick(nEndTime, nLateBy);
		}

		/////////////////////
		// Log frame times //
		/////////////////////

		if
		(
			this->m_fFrameTimeLog != nullptr
			&&
			(
				(p_SDL_GetModState() & (SDL_Keymod::KMOD_RSHIFT | SDL_Keymod::KMOD_LSHIFT)) != SDL_Keymod::KMOD_NONE
				||
				this->m_bLogFrames
			)
		)
		{
			const char *const buffer = p_va("%d,%d,%d,%d,%d\n", p_SDL_GetTicks(), this->m_nRenderTimer, this->m_nGameTimer, this->m_nSearchTimer, this->m_nFullFrameTimer);

			size_t size = 0;
			for (; buffer[size] != '\0'; ++size);

			p_fwrite(buffer, size, 1, this->m_fFrameTimeLog);
		}
	}

	// NOT ELSE IF: The engine needs to render after every flip, even if we are (maybe temporarily) running slower than the logic rate due to some heavy computation.
	if (bFlipped)
	{
		const TimeType nStartTime = getTime();

		trackSyncUpdateDelta(nStartTime);
		bFullTick = false;

		checkDoSyncUpdate(this, L);
	}

	// Patch: If uncapped, sleep for a small amount so the main update loop doesn't hog the CPU
	// |
	if (bUncapFPSEnabled && EEex::UncapFPS_BusyWaitThreshold != 0 && !this->m_bManualFrameControl)
	{
		const TimeType nNextTick = (std::min)(nTargetNextFullTickStartTime, nTargetNextFlipCallStartTime);
		const TimeType nDelayMilliseconds = (nNextTick - getTime()) / 1000;

		if (nDelayMilliseconds >= EEex::UncapFPS_BusyWaitThreshold)
		{
			p_SDL_Delay(static_cast<uint>(nDelayMilliseconds - EEex::UncapFPS_BusyWaitThreshold));
		}
	}
}

void CGameArea::Override_RenderZoomed()
{
	// Patch:
	// |
	EEex::UncapFPS_Hook_OnBeforeAreaRendered();

	const int nViewPortLeft   = this->m_cInfinity.rViewPort.left;
	const int nViewPortTop    = this->m_cInfinity.rViewPort.top;
	const int nViewPortRight  = this->m_cInfinity.rViewPort.right;
	const int nViewPortBottom = this->m_cInfinity.rViewPort.bottom;

	const int nViewPortNotZoomedLeft   = this->m_cInfinity.rViewPortNotZoomed.left;
	const int nViewPortNotZoomedTop    = this->m_cInfinity.rViewPortNotZoomed.top;
	const int nViewPortNotZoomedRight  = this->m_cInfinity.rViewPortNotZoomed.right;
	const int nViewPortNotZoomedBottom = this->m_cInfinity.rViewPortNotZoomed.bottom;

	p_DrawBeginScaled(
		nViewPortLeft,
		nViewPortTop,
		nViewPortRight - nViewPortLeft,
		nViewPortBottom - nViewPortTop,
		nViewPortNotZoomedLeft,
		nViewPortNotZoomedTop,
		nViewPortNotZoomedRight - nViewPortNotZoomedLeft,
		nViewPortNotZoomedBottom - nViewPortNotZoomedTop
	);

	this->Render((*p_g_pBaldurChitin)->cVideo.pCurrentMode);

	// Patch: Allow text objects to access the scaled projection matrix. Currently unused.
	// |
	// | p_DrawEndScaled();
	// |
	for (auto pNode = this->m_lGameTextObjects.m_pNodeHead; pNode != nullptr; pNode = pNode->pNext)
	{
		CGameObject* pGameTextObject;

		if (CGameObjectArray::GetShare(pNode->data, &pGameTextObject) == 0)
		{
			pGameTextObject->virtual_Render(this, nullptr);
		}
	}
	// |
	this->m_lGameTextObjects.RemoveAll();
	// |
	p_DrawEndScaled();
}

void CInfinity::Override_AdjustViewPosition(byte nScrollState)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CWarp *const pActiveEngine = pChitin->pActiveEngine;

	// Vanilla Bugfix: Scrolling keys should actually work on the map screen
	// |
	if (pActiveEngine != pChitin->m_pEngineMap)
	{
		const CPoint nOldPosExact = this->m_ptCurrentPosExact;
		CScreenWorld *const pScreenWorld = pChitin->m_pEngineWorld;

		// Patch: Don't adjust view position if autozooming
		// |
		if (pActiveEngine != pScreenWorld || !pScreenWorld->m_bAutoZooming)
		{
			adjustViewPosition(this, nScrollState, nullptr);
		}

		if (IsDebugWindowOpen())
		{
			const TimeType nScrollDeltaTime = getTime();
			const CPoint nPosExactDelta { this->m_ptCurrentPosExact.x - nOldPosExact.x, this->m_ptCurrentPosExact.y - nOldPosExact.y };

			rollingScrollDeltaX.Plot("Scroll", nScrollDeltaTime, std::abs(nPosExactDelta.x));
			rollingScrollDeltaY.Plot("Scroll", nScrollDeltaTime, std::abs(nPosExactDelta.y));
		}
	}
	else
	{
		CScreenWorld *const pScreenWorld = pChitin->m_pEngineWorld;
		CRect *const pOriginalViewPort = &pScreenWorld->m_rOriginalViewPort;

		beforeWorldScreenDeactivatedMenuStates.fZoom = pScreenWorld->m_fOriginalZoom;

		CPoint ptOriginal { ptMapPosExact.x / 10000, ptMapPosExact.y / 10000 };

		ExAdjustViewPositionOverrides state;
		state.pMenuStateOverrides = &beforeWorldScreenDeactivatedMenuStates;
		state.pPos                = &ptOriginal;
		state.pPosExact           = &ptMapPosExact;
		state.pViewPort           = pOriginalViewPort;

		adjustViewPosition(this, nScrollState, &state);

		const int nViewPortWidth = pOriginalViewPort->right - pOriginalViewPort->left;
		const int nViewPortHeight = pOriginalViewPort->bottom - pOriginalViewPort->top;

		pScreenWorld->m_ptOriginalView.x = ptOriginal.x + nViewPortWidth / 2;
		pScreenWorld->m_ptOriginalView.y = ptOriginal.y + nViewPortHeight / 2;
	}
}

// Vanilla Implementation - So broken it's been rewritten

//void CInfinity::Override_FitViewPosition(int* pX, int* pY, CRect* pViewPort)
//{
//	lua_State *const L = *p_g_lua;
//	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
//	CInfGame *const pGame = pChitin->m_pObjectGame;
//
//	const bool bShowBlackSpace = pGame->m_options.m_bShowBlackSpace;
//	const int nViewPortWidth = pViewPort->right - pViewPort->left;
//	const int nViewPortHeight = pViewPort->bottom - pViewPort->top;
//
//	bool bSnapped = false;
//
//	//////////////////////////////////////
//	// Calculate allowed horizontal OOB //
//	//////////////////////////////////////
//
//	const int nAllowedOOBHorizontalBase = bShowBlackSpace ? nViewPortWidth / 2 : 0;
//
//	int nAllowedOOBLeft = nAllowedOOBHorizontalBase;
//	int nAllowedOOBRight = nAllowedOOBHorizontalBase;
//
//	if (!p_uiIsHidden())
//	{
//		if (p_uiIsMenuOnStack(EngineVal<CString, false>{ "LEFT_SIDEBAR" }))
//		{
//			lua_getglobal(L, "Infinity_GetArea");
//			lua_pushstring(L, "leftSidebarBackground");
//			lua_callk(L, 1, 4, 0, nullptr);
//			lua_settop(L, -2);
//			const lua_Number nLeftSidebarBackgroundWidth = lua_tonumberx(L, -1, nullptr);
//			lua_settop(L, -4);
//
//			nAllowedOOBLeft = static_cast<int>(nAllowedOOBHorizontalBase + nLeftSidebarBackgroundWidth * this->m_fZoom);
//		}
//
//		if (p_uiIsMenuOnStack(EngineVal<CString, false>{ "RIGHT_SIDEBAR" }))
//		{
//			lua_getglobal(L, "Infinity_GetArea");
//			lua_pushstring(L, "rightSidebarBackground");
//			lua_callk(L, 1, 4, 0, nullptr);
//			lua_settop(L, -2);
//			const lua_Number nRightSidebarBackgroundWidth = lua_tonumberx(L, -1, nullptr);
//			lua_settop(L, -4);
//
//			nAllowedOOBRight = static_cast<int>(nAllowedOOBHorizontalBase + nRightSidebarBackgroundWidth * this->m_fZoom);
//		}
//	}
//
//	////////////////
//	// Check left //
//	////////////////
//
//	const int nNegAllowedOOBLeft = -nAllowedOOBLeft;
//
//	if (*pX < nNegAllowedOOBLeft)
//	{
//		// Snap - x too far left
//		*pX = nNegAllowedOOBLeft;
//		                          // Vanilla Bug: Not snapping exact coord
//		bSnapped = true;
//
//		// Vanilla Bug: Not clamping auto scroll
//	}
//
//	/////////////////
//	// Check right //
//	/////////////////
//
//	int nMaxAllowedXRight = (this->nAreaX - nViewPortWidth) + nAllowedOOBRight;
//	bool bNeedHorizontalSnap = false;
//
//	if (*pX < 0)
//	{
//		// Horizontally center if the area width is smaller than the viewport
//		if (*pX >= nMaxAllowedXRight / 2)
//		{
//			nMaxAllowedXRight /= 2;
//			bNeedHorizontalSnap = true;
//		}
//	}
//	else if (*pX > nMaxAllowedXRight)
//	{
//		bNeedHorizontalSnap = true;
//	}
//
//	if (bNeedHorizontalSnap)
//	{
//		// TODO: What is this doing?
//		if (nMaxAllowedXRight > 0)
//		{
//			nMaxAllowedXRight = (std::min)(*pX, nMaxAllowedXRight);
//		}
//
//		// Snap - x too far right
//		*pX = nMaxAllowedXRight;
//		this->m_ptCurrentPosExact.x = nMaxAllowedXRight * 10000;
//		bSnapped = true;
//
//		if (this->m_ptScrollDest.x != -1)
//		{
//			this->m_ptScrollDest.x = *pX;
//		}
//	}
//
//	////////////////////////////////////
//	// Calculate allowed vertical OOB //
//	////////////////////////////////////
//
//	const int nAllowedOOBVerticalBase = bShowBlackSpace ? nViewPortHeight / 2 : 0;
//
//	int nAllowedOOBBottom = 0;
//
//	if (!p_uiIsHidden() && p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_ACTIONBAR" }))
//	{
//		nAllowedOOBBottom = static_cast<int>(60 * this->m_fZoom);
//
//		if (p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_QUICKLOOT" }))
//		{
//			nAllowedOOBBottom *= 2;
//		}
//
//		const char* sBottomItemName = nullptr;
//
//		if (p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_DIALOG" }))
//		{
//			sBottomItemName = "worldDialogBackground";
//		}
//		else if (p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_MESSAGES" }))
//		{
//			sBottomItemName = "messagesRect";
//		}
//
//		if (sBottomItemName != nullptr)
//		{
//			lua_getglobal(L, "Infinity_GetArea");
//			lua_pushstring(L, sBottomItemName);
//			lua_callk(L, 1, 4, 0, nullptr);
//			const lua_Number nBottomMenuHeight = lua_tonumberx(L, -1, nullptr);
//			lua_settop(L, -5);
//
//			nAllowedOOBBottom = static_cast<int>(nAllowedOOBBottom + nBottomMenuHeight * this->m_fZoom);
//		}
//	}
//
//	nAllowedOOBBottom = (std::max)(nAllowedOOBVerticalBase, nAllowedOOBBottom);
//
//	///////////////
//	// Check top //
//	///////////////
//
//	const int nNegAllowedOOBVerticalBase = -nAllowedOOBVerticalBase;
//
//	if (*pY < nNegAllowedOOBVerticalBase)
//	{
//		// Snap - y too far up
//		*pY = nNegAllowedOOBVerticalBase;
//		this->m_ptCurrentPosExact.y = nNegAllowedOOBVerticalBase; // Vanilla Bug: Setting exact coordinates without multiplying by 10,000
//		bSnapped = true;
//
//		// Vanilla Bug: Not clamping auto scroll
//	}
//
//	//////////////////
//	// Check bottom //
//	//////////////////
//
//	int nMaxAllowedYBottom = (this->nAreaY - nViewPortHeight) + nAllowedOOBBottom;
//
//	bool bNeedVerticalSnap = false;
//
//	if (*pY < 0)
//	{
//		// Vertically center if the area width is smaller than the viewport
//		if (*pY >= nMaxAllowedYBottom / 2)
//		{
//			nMaxAllowedYBottom /= 2;
//			bNeedVerticalSnap = true;
//		}
//	}
//	else if (*pY > nMaxAllowedYBottom)
//	{
//		bNeedVerticalSnap = true;
//	}
//
//	if (bNeedVerticalSnap)
//	{
//		// Snap - y too far down
//		*pY = nMaxAllowedYBottom;
//		this->m_ptCurrentPosExact.y = nMaxAllowedYBottom * 10000;
//		bSnapped = true;
//
//		if (this->m_ptScrollDest.y != -1)
//		{
//			this->m_ptScrollDest.y = *pY;
//		}
//	}
//
//	/////////////////////////////////
//	// Check "at world edge" state //
//	/////////////////////////////////
//
//	if (bSnapped)
//	{
//		CGameArea *const pArea = pGame->m_gameAreas[pGame->m_visibleArea];
//
//		if (pArea != nullptr)
//		{
//			pArea->m_nScrollState = 9;
//		}
//
//		pChitin->m_pObjectCursor->SetCursor(6, 0, -1);
//	}
//}

void CInfinity::Override_FitViewPosition(int* pX, int* pY, CRect* pViewPort)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;

	// Vanilla Bugfix: Don't fit the view if the game is transitioning between engines or the local map is zooming.
	// |
	if (!pChitin->bEngineActive || pChitin->m_pEngineWorld->m_bAutoZooming)
	{
		return;
	}

	CScreenWorld *const pScreenWorld = pChitin->m_pEngineWorld;

	// Vanilla Bugfix: Don't fit view when autoscrolling for dialog
	// |
	if (pScreenWorld->m_bInDialog)
	{
		return;
	}

	fitViewPosition(this, pX, pY, pViewPort, nullptr, false);
}

// Used by:
//
//     CGameAIBase::MoveView()
//         CGameAIBase::MoveViewPoint()     | action 49  | speed: m_specificID
//         CGameAIBase::MoveViewObject()    | action 50  | speed: m_specificID
//         CGameSprite::LeaveAreaLUA()      | action 110 | speed: -1
//         CGameSprite::LeaveAreaLUAEntry() | action 350 | speed: -1
//                                          |            |
//     CGameDialogEntry::Display()          | Dialog     | speed: 0 or -4

void CInfinity::Override_Scroll(CPoint ptDest, short speed)
{
	const int nCurrentTick = p_SDL_GetTicks();
	// |
	// Patch: Scroll based on microsecond measurements (versus the millisecond-based vanilla implementation)
	// |
	// | const uint nDeltaT = nCurrentTick >= this->m_nLastTickCount
	// | 	? (std::min)(nCurrentTick - this->m_nLastTickCount, 500U)
	// | 	: 500U;
	// |
	this->m_nLastTickCount = nCurrentTick;
	// |
	const TimeType nCurrentTime = getTime();
	const int nScrollUpdateDelta = bAutoScrollFirstTick ? averageSyncUpdateDelta.getLast() : static_cast<int>(nCurrentTime - nLastScrollTime);
	const int nDeltaT = (std::max)(1, (std::min)(nScrollUpdateDelta, 500000));
	bAutoScrollFirstTick = false;
	nLastScrollTime = nCurrentTime;

	const int nOldX = this->nNewX;
	const int nOldY = this->nNewY;
	const int nSpeedAbs = static_cast<short>(abs(speed));

	if (speed < 0)
	{
		// Exponential scroll that moves by `delta / speed` every tick

		nRemainingScrollTime = (std::max)(0LL, nRemainingScrollTime - nDeltaT);

		// Patch: Scroll via exact coordinates
		// |
		// | const int nStepX = (this->nNewX - ptDest.x) / nSpeedAbs;
		// | const int nStepY = (this->nNewY - ptDest.y) / nSpeedAbs;
		// |
		const int nExactDestX = ptDest.x * 10000;
		const int nExactDestY = ptDest.y * 10000;
		// |
		const int nExactDeltaX = this->m_ptCurrentPosExact.x - nExactDestX;
		const int nExactDeltaY = this->m_ptCurrentPosExact.y - nExactDestY;
		// |
		const int nScaledSpeedX = expScrollScaleSpeedToTime(this->m_ptCurrentPosExact.x, nExactDestX, EXP_SCROLL_MIN_STEP, EXP_SCROLL_THRESHOLD, nDeltaT, nRemainingScrollTime);
		const int nScaledSpeedY = expScrollScaleSpeedToTime(this->m_ptCurrentPosExact.y, nExactDestY, EXP_SCROLL_MIN_STEP, EXP_SCROLL_THRESHOLD, nDeltaT, nRemainingScrollTime);
		// |
		const int nStepX = clampStep(nExactDeltaX, nScaledSpeedX, EXP_SCROLL_MIN_STEP);
		const int nStepY = clampStep(nExactDeltaY, nScaledSpeedY, EXP_SCROLL_MIN_STEP);

		//FPrint("Time remaining: %lld, nDeltaT: %d, (%d/%d)=%d (%d/%d)=%d\n", nRemainingScrollTime, nDeltaT, nExactDeltaX, nScaledSpeedX, nStepX, nExactDeltaY, nScaledSpeedY, nStepY);

		// Vanilla Bugfix - Only end if both x and y scrolling is done
		// |
		// | if (nStepX == 0 || nStepY == 0)
		// | if (nStepX == 0 && nStepY == 0) // <-- Fix
		// |
		// Patch: Implement threshold to stop exponential scrolling from executing extremely small movements near the target
		// |
		if
		(
			(nStepX == 0 && nStepY == 0)
			||
			(std::abs(nExactDeltaX) <= EXP_SCROLL_THRESHOLD && std::abs(nExactDeltaY) <= EXP_SCROLL_THRESHOLD)
		)
		{
			// Vanilla Bugfix: Snapping to final destination should also set exact coordinates
			// |
			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | int nDestX = ptDest.x;
			// | int nDestY = ptDest.y;
			// | this->FitViewPosition(&nDestX, &nDestY, &this->rViewPort);
			// | this->nNewX = nDestX;
			// | this->nNewY = nDestY;
			// |
			setViewPositionToExact(this, nExactDestX, nExactDestY);

			// Stop auto scrolling
			this->m_ptScrollDest.x = -1;
			this->m_ptScrollDest.y = -1;
		}
		else
		{
			// Patch: Scroll via exact coordinates
			// |
			// | int nDestX = this->nNewX - nStepX;
			// | int nDestY = this->nNewY - nStepY;
			// | this->FitViewPosition(&nDestX, &nDestY, &this->rViewPort);
			// | this->nNewX = nDestX;
			// | this->nNewY = nDestY;
			// |
			// | this->m_ptCurrentPosExact.x = nDestX * 10000;
			// | this->m_ptCurrentPosExact.y = nDestY * 10000;
			// |
			this->m_ptCurrentPosExact.x -= nStepX;
			this->m_ptCurrentPosExact.y -= nStepY;

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | int nDestX = this->m_ptCurrentPosExact.x / 10000;
			// | int nDestY = this->m_ptCurrentPosExact.y / 10000;
			// | this->FitViewPosition(&nDestX, &nDestY, &this->rViewPort);
			// | this->nNewX = nDestX;
			// | this->nNewY = nDestY;
			// |
			setViewPositionFromExact(this);
		}
	}
	else if (speed == 0)
	{
		// Moving instantly

		// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
		// |
		// | int nDestX = ptDest.x;
		// | int nDestY = ptDest.y;
		// | this->FitViewPosition(&nDestX, &nDestY, &this->rViewPort);
		// | this->nNewX = nDestX;
		// | this->nNewY = nDestY;
		// |
		// | this->m_ptCurrentPosExact.x = nDestX * 10000;
		// | this->m_ptCurrentPosExact.y = nDestY * 10000;
		// |
		setViewPositionToExact(this, ptDest.x * 10000, ptDest.y * 10000);

		// Stop auto scrolling
		this->m_ptScrollDest.x = -1;
		this->m_ptScrollDest.y = -1;
		return;
	}
	else
	{
		const int nExactDestX = ptDest.x * 10000;
		const int nExactDestY = ptDest.y * 10000;

		const int nExactDestDeltaX = nExactDestX - this->m_ptCurrentPosExact.x;
		const int nExactDestDeltaY = nExactDestY - this->m_ptCurrentPosExact.y;

		// Patch: Scroll based on microsecond measurements (versus the millisecond-based vanilla implementation)
		// |
		// | const int nSpeedExactSlow   = nSpeedAbs * nDeltaT * 100;
		// | const int nSpeedExactMedium = nSpeedAbs * nDeltaT * 150;
		// | const int nSpeedExactFast   = nSpeedAbs * nDeltaT * 200;
		// |
		const float nSpeedExactBase = nSpeedAbs * nDeltaT * 0.1f;
		const int nSpeedExactSlow   = static_cast<int>(nSpeedExactBase);
		const int nSpeedExactMedium = static_cast<int>(nSpeedExactBase * 1.5f);
		const int nSpeedExactFast   = static_cast<int>(nSpeedExactBase * 2.0f);

		if (nExactDestDeltaX < -nSpeedExactFast || nExactDestDeltaX > nSpeedExactFast)
		{
			// Not moving fast enough horizontally to complete

			if (nExactDestDeltaX > 0 && nExactDestDeltaY <= 6 && nExactDestDeltaY >= -nSpeedExactMedium)
			{
				// Moving right and (down <= 6 or up vertically fast enough to complete)
				//
				// Why does moving down have the weird hardcoded threshold?
				//     Vanilla Bug: Allows the scroll to overshoot for one frame.

				this->m_ptCurrentPosExact.x += nSpeedExactFast;
				this->m_ptCurrentPosExact.y = nExactDestY;
			}
			else if (nExactDestDeltaX < 0 && nExactDestDeltaY <= 6 && nExactDestDeltaY >= -nSpeedExactMedium)
			{
				// Moving left and (down <= 6 or up vertically fast enough to complete)
				//
				// Why does moving down have the weird hardcoded threshold?
				//     Vanilla Bug: Allows the scroll to overshoot for one frame.

				this->m_ptCurrentPosExact.x -= nSpeedExactFast;
				this->m_ptCurrentPosExact.y = nExactDestY;
			}
			else if (nExactDestDeltaX > 0 && nExactDestDeltaY > 0)
			{
				// Moving right and down
				this->m_ptCurrentPosExact.x += nSpeedExactMedium;
				this->m_ptCurrentPosExact.y += nSpeedExactSlow;
			}
			else if (nExactDestDeltaX < 0 && nExactDestDeltaY > 0)
			{
				// Moving left and down
				this->m_ptCurrentPosExact.x -= nSpeedExactMedium;
				this->m_ptCurrentPosExact.y += nSpeedExactSlow;
			}
			else if (nExactDestDeltaX > 0 && nExactDestDeltaY < 0)
			{
				// Moving right and up
				this->m_ptCurrentPosExact.x += nSpeedExactMedium;
				this->m_ptCurrentPosExact.y -= nSpeedExactSlow;
			}
			else if (nExactDestDeltaX < 0 && nExactDestDeltaY < 0)
			{
				// Moving left and up
				this->m_ptCurrentPosExact.x -= nSpeedExactMedium;
				this->m_ptCurrentPosExact.y -= nSpeedExactSlow;
			}

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | int nDestX = this->m_ptCurrentPosExact.x / 10000;
			// | int nDestY = this->m_ptCurrentPosExact.y / 10000;
			// | this->FitViewPosition(&nDestX, &nDestY, &this->rViewPort);
			// | this->nNewX = nDestX;
			// | this->nNewY = nDestY;
			// |
			setViewPositionFromExact(this);
		}
		else if (nExactDestDeltaY >= -nSpeedExactMedium && nExactDestDeltaY <= nSpeedExactMedium)
		{
			// Moving fast enough horizontally to complete, moving vertically fast enough to complete

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | this->m_ptCurrentPosExact.x = nExactDestX;
			// | this->m_ptCurrentPosExact.y = nExactDestY;
			// |
			// | int nDestX = this->m_ptCurrentPosExact.x / 10000;
			// | int nDestY = this->m_ptCurrentPosExact.y / 10000;
			// | this->FitViewPosition(&nDestX, &nDestY, &this->rViewPort);
			// | this->nNewX = nDestX;
			// | this->nNewY = nDestY;
			// |
			setViewPositionToExact(this, nExactDestX, nExactDestY);

			// Stop auto scrolling
			this->m_ptScrollDest.x = -1;
			this->m_ptScrollDest.y = -1;
			return;
		}
		else
		{
			// Moving fast enough horizontally to complete, not moving vertically fast enough to complete

			this->m_ptCurrentPosExact.x = nExactDestX;
			this->m_ptCurrentPosExact.y = nExactDestDeltaY <= 0
				? this->m_ptCurrentPosExact.y - nSpeedExactMedium  // Moving up
				: this->m_ptCurrentPosExact.y + nSpeedExactMedium; // Moving down

			// Vanilla Bugfix: Properly reset exact coordinates if CInfinity::FitViewPosition() snaps
			// |
			// | int nDestX = this->m_ptCurrentPosExact.x / 10000;
			// | int nDestY = this->m_ptCurrentPosExact.y / 10000;
			// | this->FitViewPosition(&nDestX, &nDestY, &this->rViewPort);
			// | this->nNewX = nDestX;
			// | this->nNewY = nDestY;
			// |
			setViewPositionFromExact(this);
		}
	}

	// Vanilla bug: This failsafe can't be triggered due to `m_nScrollAttempts` being immediately reset
	if (nOldX == this->nNewX && nOldY == this->nNewY && this->m_nScrollAttempts++ == 10)
	{
		this->m_ptScrollDest.x = -1;
		this->m_ptScrollDest.y = -1;
	}

	this->m_nScrollAttempts = 0;
}

void CInfinity::Override_SetScrollDest(CPoint* ptDest)
{
	// Patch: Keep track of "last scroll time" in microseconds
	// |
	nLastScrollTime = getTime();
	bAutoScrollFirstTick = true;

	this->m_ptScrollDest = *ptDest;
	this->m_nLastTickCount = p_SDL_GetTicks();

	CInfGame *const pGame = (*p_g_pBaldurChitin)->m_pObjectGame;
	CInfinity *const pInfinity = &pGame->m_gameAreas[pGame->m_visibleArea]->m_cInfinity;

	// Vanilla Bugfix: Use proper OOB handling instead of the following approximation
	// |
	// | if (!pGame->m_options.m_bShowBlackSpace)
	// | {
	// | 	if (this->m_ptScrollDest.x < 0)
	// | 	{
	// | 		this->m_ptScrollDest.x = 0;
	// | 	}
	// | 	else if (this->m_ptScrollDest.x > pInfinity->nAreaX)
	// | 	{
	// | 		this->m_ptScrollDest.x = pInfinity->nAreaX;
	// | 	}
	// |
	// | 	if (this->m_ptScrollDest.y < 0)
	// | 	{
	// | 		this->m_ptScrollDest.y = 0;
	// | 	}
	// | 	else if (this->m_ptScrollDest.y > pInfinity->nAreaY)
	// | 	{
	// | 		this->m_ptScrollDest.y = pInfinity->nAreaY;
	// | 	}
	// | }

	int nFitX = this->m_ptScrollDest.x;
	int nFitY = this->m_ptScrollDest.y;
	fitViewPosition(this, &nFitX, &nFitY, &pInfinity->rViewPort, nullptr, true);
	this->m_ptScrollDest.x = nFitX;
	this->m_ptScrollDest.y = nFitY;
}

void CScreenWorld::Override_EndDialog(byte bForceExecution, byte fullEnd)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;
	CMessageHandler *const pMessageHandler = &pChitin->m_cMessageHandler;

	this->m_nPartySizeCheckStartDelay = 6;
	this->m_bIgnoreDisplayTextTop = 0;
	this->m_comingOutOfDialog = 50;

	if (!this->m_bInControlOfDialog)
	{
		if (!bForceExecution)
		{
			return;
		}
	}
	else
	{
		CMessageExitDialogMode *const pExitDialogModeMessage = newEngineObj<CMessageExitDialogMode>(this->m_bDialogPressedAButton, -1, -1);
		pMessageHandler->AddMessage(pExitDialogModeMessage, this->m_dialogPausing);

		this->m_pCurrentDialog->ResetDialogStates();
	}

	//////////////////
	// Reset cursor //
	//////////////////

	pGame->m_tempCursor = 4;

	///////////////////////////////////////////////
	// Handle pause state + interface autohiding //
	///////////////////////////////////////////////

	if (!this->m_dialogPausing)
	{
		pGame->m_worldTime.StartTime();
		this->m_bPaused = false;
	}
	else if (this->m_nAutoHideInterface != 0)
	{
		--this->m_nAutoHideInterface;

		if (pChitin->m_bDropPanels && !p_uiIsHidden())
		{
			p_uiSetHidden(true);
		}
	}

	////////////////////
	// Set input mode //
	////////////////////

	pGame->m_gameSave.SetInputMode(0xFFFFFFFF);

	/////////////////////////////////////
	// Send CMessageUpdateMachineState //
	/////////////////////////////////////

	CMessageUpdateMachineState *const pMessageUpdateMachineState = newEngineObj<CMessageUpdateMachineState>(
		0xFFFFFFFF, pChitin->cNetwork.m_idLocalPlayer, pChitin->cNetwork.m_idLocalPlayer);

	pMessageHandler->AddMessage(pMessageUpdateMachineState, 0);

	////////////////
	// Set cursor //
	////////////////

	pChitin->m_pObjectCursor->SetCursor(0, 0, -1);

	///////////////////////////////
	// Host multiplayer handling //
	///////////////////////////////

	if (pChitin->cNetwork.m_bConnectionEstablished == 1 && pChitin->cNetwork.m_bIsHost == 1)
	{
		this->m_dwLastDialogTickCount = p_SDL_GetTicks();

		CMultiplayerSettings *const pMultiplayerSettings = &pGame->m_multiPlayerSettings;
		pMultiplayerSettings->m_nHostPermittedDialogDelay = 0;
		pMultiplayerSettings->m_bHostPermittedDialog = false;
		pMultiplayerSettings->m_idHostPermittedDialog = 0;
	}

	/////////////////////////////////////////
	// Switch back to dialog starting area //
	/////////////////////////////////////////

	EngineVal<CString> sDialogStartArea{};
	this->m_dialogStartArea.CopyToString(&*sDialogStartArea);

	EngineVal<CString, false> sDialogStartAreaTemp { &*sDialogStartArea };
	CGameArea *const pDialogStartArea = pGame->GetArea(sDialogStartAreaTemp);

	if (pDialogStartArea != nullptr)
	{
		CGameArea* pVisibleArea = pGame->m_gameAreas[pGame->m_visibleArea];

		if (pDialogStartArea != pVisibleArea)
		{
			pVisibleArea->m_bPicked = false;
			pVisibleArea->m_iPicked = -1;
			pVisibleArea->m_nToolTip = 0;

			pVisibleArea->OnDeactivation();
			pGame->SetVisibleArea(pDialogStartArea->m_id);
			pVisibleArea = pGame->m_gameAreas[pGame->m_visibleArea];
			pVisibleArea->OnActivation();
		}

		CInfinity *const pInfinity = &pVisibleArea->m_cInfinity;

		// Vanilla Bug: This doesn't do anything?
		// |
		int nViewX;
		int nViewY;
		pInfinity->GetViewPosition(&nViewX, &nViewY);

		this->m_dialogStartPos.x += pInfinity->rViewPort.left;
		this->m_dialogStartPos.y += pInfinity->rViewPort.top;
	}

	////////////////
	// End dialog //
	////////////////

	this->m_pCurrentDialog->EndDialog();

	// Vanilla Bugfix: Delay resetting `CScreenWorld::m_bInDialog` so changes in menu visibility doesn't cause viewport fit
	// |
	// | this->m_bInDialog = false;

	///////////////////////
	// Reset Lua globals //
	///////////////////////

	lua_State *const L = *p_g_lua;

	lua_createtable(L, 0, 0);
	lua_setglobal(L, "worldPlayerDialogChoices");

	lua_pushstring(L, "");
	lua_setglobal(L, "worldNPCDialogText");

	////////////////////
	// Reset UI state //
	////////////////////

	if
	(
		p_uiIsMenuOnStack(EngineVal<CString, false>{ "WORLD_DIALOG" })
		&&
		(
			pChitin->pActiveEngine != pChitin->m_pEngineCreateChar
			||
			pChitin->m_pEngineCreateChar->virtual_GetEngineState() != 6
		)
	)
	{
		p_uiPop("WORLD_DIALOG");
		p_uiPush("WORLD_ACTIONBAR");

		if (p_uiIsMenuOnStack(EngineVal<CString, false>{ "JOURNAL" }))
		{
			p_uiPop("JOURNAL");
			p_uiPush("JOURNAL");
		}
	}

	// Vanilla Bugfix: Delay resetting `CScreenWorld::m_bInDialog` so changes in menu visibility doesn't cause viewport fit
	// |
	this->m_bInDialog = false;
}

void CScreenWorld::Override_StartScroll(CPoint dest, short speed)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;
	CInfinity *const pInfinity = &pGame->m_gameAreas[pGame->m_visibleArea]->m_cInfinity;

	if (speed < 0)
	{
		// Patch: Scale exponential scrolling speed to make it approximate vanilla timings (which is based around 30fps)
		// |
		const int nExactDestX = dest.x * 10000;
		const int nExactDestY = dest.y * 10000;
		// |
		const int nExactDistanceX = std::abs(nExactDestX - pInfinity->m_ptCurrentPosExact.x);
		const int nExactDistanceY = std::abs(nExactDestY - pInfinity->m_ptCurrentPosExact.y);
		// |
		const int nNormalTimeX = expScrollNumSteps(pInfinity->m_ptCurrentPosExact.x, nExactDestX, EXP_SCROLL_MIN_STEP, EXP_SCROLL_THRESHOLD, -speed).nStepCount * 1000000 / 30;
		const int nNormalTimeY = expScrollNumSteps(pInfinity->m_ptCurrentPosExact.y, nExactDestY, EXP_SCROLL_MIN_STEP, EXP_SCROLL_THRESHOLD, -speed).nStepCount * 1000000 / 30;
		// |
		nRemainingScrollTime = (std::max)(nNormalTimeX, nNormalTimeY);
		speed = -1;
	}
	else if (speed > 0)
	{
		speed = static_cast<short>(speed * *CChitin::p_TIMER_UPDATES_PER_SECOND / 24);
	}

	pInfinity->SetScrollDest(&dest);
	pInfinity->m_autoScrollSpeed = speed;
}

static void renderTileTexture(CVidTile* pTile, int nTextureId, CRect* rDest, int x, int y, uint dwFlags)
{
	CResTile *const pRes = pTile->pRes;
	pRes->tis->Demand();

	int nTextureLeft;
	int nTextureTop;

	if (pRes->tis->nSize == 12)
	{
		// PVRZ based
		const uintptr_t nData = reinterpret_cast<uintptr_t>(pRes->tis->pData);
		nTextureLeft = *reinterpret_cast<int*>(nData + static_cast<uintptr_t>(pRes->tileIndex) * 0xC + 0x4);
		nTextureTop  = *reinterpret_cast<int*>(nData + static_cast<uintptr_t>(pRes->tileIndex) * 0xC + 0x8);
	}
	else
	{
		// Palette based
		nTextureLeft = 0;
		nTextureTop  = 0;
	}

	const int nTextureRight  = nTextureLeft + 64;
	const int nTextureBottom = nTextureTop  + 64;

	const int nTileRight  = x + 64;
	const int nTileBottom = y + 64;

	uint nSavedColor;

	if (nTextureId == 0)
	{
		p_DrawDisable(DrawFeature::DRAW_TEXTURE_2D);
		nSavedColor = p_DrawColor(0xFF000000);
	}
	else if (nTextureId != -1)
	{
		p_DrawBindTexture(nTextureId);
	}

	p_DrawPushState();

	DrawTone drawTone = (dwFlags & 0x80000) != 0 ? DrawTone::DRAW_TONE_GREY : DrawTone::DRAW_TONE_NORMAL;

	if ((*p_g_pBaldurChitin)->m_bRenderTilesLinear)
	{
		drawTone = DrawTone::DRAW_TONE_SEAM;
	}

	p_DrawColorTone(drawTone);
	p_DrawBegin(DrawMode::DRAW_TRIANGLES);

	if (nTextureId != 0)
	{
		p_DrawTexCoord(nTextureLeft, nTextureTop);
	}

	p_DrawVertex(x, y);

	if (nTextureId != 0)
	{
		p_DrawTexCoord(nTextureLeft, nTextureBottom);
	}

	p_DrawVertex(x, nTileBottom);

	if (nTextureId != 0)
	{
		p_DrawTexCoord(nTextureRight, nTextureTop);
	}

	p_DrawVertex(nTileRight, y);

	if (nTextureId != 0)
	{
		p_DrawTexCoord(nTextureRight, nTextureTop);
	}

	p_DrawVertex(nTileRight, y);

	if (nTextureId != 0)
	{
		p_DrawTexCoord(nTextureLeft, nTextureBottom);
	}

	p_DrawVertex(x, nTileBottom);

	if (nTextureId != 0)
	{
		p_DrawTexCoord(nTextureRight, nTextureBottom);
	}

	p_DrawVertex(nTileRight, nTileBottom);
	p_DrawEnd();

	if (nTextureId == 0)
	{
		p_DrawColor(nSavedColor);
	}

	p_DrawPopState();
}

static void renderTileTextureDebug(CVidTile* pTile, int nTextureId, CRect* rDest, int x, int y, uint dwFlags)
{
	p_DrawDisable(DrawFeature::DRAW_TEXTURE_2D);
	p_DrawPushState();

	uint nSavedColor;

	if (pTile->pRes->tileIndex % 2 == 0)
	{
		nSavedColor = p_DrawColor(0xFF0C879B);
	}
	else
	{
		nSavedColor = p_DrawColor(0xFF8B008B);
	}

	p_DrawBegin(DrawMode::DRAW_TRIANGLES);

	const int nTileRight  = x + 64;
	const int nTileBottom = y + 64;

	p_DrawVertex(x, y);
	p_DrawVertex(x, nTileBottom);
	p_DrawVertex(nTileRight, y);
	p_DrawVertex(nTileRight, y);
	p_DrawVertex(x, nTileBottom);
	p_DrawVertex(nTileRight, nTileBottom);

	p_DrawEnd();
	p_DrawColor(nSavedColor);
	p_DrawPopState();
}

void CVidTile::Override_RenderTexture(int nTextureId, CRect* rDest, int x, int y, uint dwFlags)
{
	renderTileTexture(this, nTextureId, rDest, x, y, dwFlags);
	//renderTileTextureDebug(this, nTextureId, rDest, x, y, dwFlags);
}

int __cdecl EEex::Override_Infinity_TransitionMenu(lua_State* L)
{
	const char *const sTargetMenuName = lua_tolstring(L, 1, nullptr);
	const int nTargetPanel = static_cast<int>(lua_tointeger(L, 2));
	const int nTargetState = static_cast<int>(lua_tointeger(L, 3));

	uiMenu *const pTargetMenu = p_findMenu(sTargetMenuName, nTargetPanel, nTargetState);
	uiMenu *const pCurrentMenu = getStackMenu(getMenuStackTop());

	if (pTargetMenu != nullptr)
	{
		if (pCurrentMenu != nullptr)
		{
			// Patch: Handle uncapped fps
			// |
			nTransitionStartTime = getTime();
			nTransitionEndTime = nTransitionStartTime + 133333;

			p_transition->state = 1;
			p_transition->prevMenu = pCurrentMenu;
			p_transition->newMenu = pTargetMenu;
		}
		else
		{
			p_uiPush(pTargetMenu->name);
		}
	}
	else if (pCurrentMenu != nullptr)
	{
		p_uiPop(pCurrentMenu->name);
	}

	return 0;
}

void __cdecl EEex::Override_uiDrawMenuStack()
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CScreenWorld *const pWorld = pChitin->m_pEngineWorld;

	if
	(
		(pChitin->pActiveEngine == pWorld && p_uiIsHidden())
		||
		pWorld->m_bWaitToRender
	)
	{
		return;
	}

	const uint nTooltipDelay = pChitin->m_pObjectGame->m_options.m_toolTips;

	// |
	// Patch: Enable UI tooltips based on microsecond measurements (versus the tick-based vanilla implementation)
	// |
	// | if
	// | (
	// |     (!pChitin->m_bIsTouchUI || *p_fingerDown)
	// |     &&
	// |     nTooltipDelay != 99 && static_cast<uint>(p_tooltip->count) > nTooltipDelay
	// | )
	// | {
	// |     p_tooltip->on = true;
	// | }
	// |
	// | ++p_tooltip->count;
	// |
	const TimeType nCurTime = getTime();
	// |
#ifdef _WIN32
	if (p_tooltip->count == nTooltipDelay || (GetAsyncKeyState(VK_TAB) & 0x8000) != 0)
#else
	static const auto getKeyboardState = exeFunction<const unsigned char*(*)(int*)>("SDL_GetKeyboardState");
	if (p_tooltip->count == nTooltipDelay || (getKeyboardState != nullptr && getKeyboardState(nullptr)[43 /* SDL_SCANCODE_TAB */] != 0))
#endif
	{
		// Pressing tab (to force the tooltip) sets `p_tooltip->count = nTooltipDelay`, which has been detected.
		// This patch also directly checks the TAB key state, which is a bit hacky, but the vanilla implementation
		// has an annoying flicker to the tooltip if the tab key is held down while the mouse is moved. The engine
		// usually waits a tick to display the tooltip, but this patch immediately enables the tooltip to prevent
		// flicker.
		p_tooltip->count = -1;
		nTooltipEnableTime = nCurTime;
	}
	else if (p_tooltip->count == 0)
	{
		// Engine has started the tooltip timer. The default implementation never immediately enables the tooltip,
		// but this patch can do so for `nTooltipDelay == 0` to prevent flicker when the mouse is moved.
		p_tooltip->count = -1;
		nTooltipEnableTime = nCurTime + nTooltipDelay * 33333LL;
	}
	// |
	if
	(
		(!pChitin->m_bIsTouchUI || *p_fingerDown)
		&&
		nTooltipDelay != 99 && nCurTime >= nTooltipEnableTime
	)
	{
		p_tooltip->on = true;
	}

	const SDL_Rect rWindow { 0, 0, *CVidMode::p_SCREENWIDTH, *CVidMode::p_SCREENHEIGHT };

	if (uiMenu *const g_backgroundMenu = *p_g_backgroundMenu; g_backgroundMenu != nullptr)
	{
		p_drawMenu(g_backgroundMenu, &rWindow);
	}

	for (int nMenuIndex = 0; ; ++nMenuIndex)
	{
		uiMenu *const pMenu = getStackMenu(nMenuIndex);
		if (pMenu == nullptr) break;
		p_drawMenu(pMenu, &rWindow);
	}

	if (uiMenu *const g_overlayMenu = *p_g_overlayMenu; g_overlayMenu != nullptr)
	{
		p_drawMenu(g_overlayMenu, &rWindow);
	}

	p_drawTop(&rWindow);
	p_uiHandleTooltip();
}

//-----------------------------------//
//          Local Map Fixes          //
//-----------------------------------//

void static handleAreaAutoZoom()
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CScreenWorld *const pScreenWorld = pChitin->m_pEngineWorld;
	CInfGame *const pGame = pChitin->m_pObjectGame;
	CGameArea *const pArea = pGame->m_gameAreas[pGame->m_visibleArea];
	CInfinity *const pInfinity = &pArea->m_cInfinity;

	if (!pScreenWorld->m_bAutoZooming)
	{
		// Vanilla Bugfix: Maintain centering for small areas when the user resizes UI elements that allow OOB
		// |
		if (pChitin->pActiveEngine != pChitin->m_pEngineMap)
		{
			int x = pInfinity->nNewX;
			int y = pInfinity->nNewY;
			pInfinity->FitViewPosition(&x, &y, &pInfinity->rViewPort);
			pInfinity->nNewX = x;
			pInfinity->nNewY = y;
		}

		return;
	}

	// Patch: Keep track of auto zoom time delta
	// |
	const TimeType nCurrentTime = getTime();
	const TimeType nDeltaT = nCurrentTime - nLastAutoZoomTime;
	nLastAutoZoomTime = nCurrentTime;

	// Patch: Calculate zoom percentage using time (instead of a static number of ticks)
	// |
	nRemainingAutoZoomTime = (std::max)(0LL, nRemainingAutoZoomTime - nDeltaT);

	CRect *const pViewPort = &pInfinity->rViewPort;

	// Patch: Calculate zoom percentage using time (instead of a static number of ticks)
	// |
	if (nRemainingAutoZoomTime == 0)
	{
		// Patch: Calculate zoom percentage using time (instead of a static number of ticks)
		// |
		// | pScreenWorld->m_nZoomCurStep = 0;

		pInfinity->SetZoom(pScreenWorld->m_fTargetZoom);

		const int nViewPortWidth  = pViewPort->right - pViewPort->left;
		const int nViewPortHeight = pViewPort->bottom - pViewPort->top;

		const int nTargetX = (pScreenWorld->m_ptTarget.x - nViewPortWidth / 2) * 10000;
		const int nTargetY = (pScreenWorld->m_ptTarget.y - nViewPortHeight / 2) * 10000;
		// |
		setViewPositionToExact(pInfinity, nTargetX, nTargetY);

		pScreenWorld->m_bAutoZooming = 0;

		// Patch: Don't hitch if resuming a scroll state
		// |
		nLastScrollTime = nCurrentTime;
	}
	else
	{
		const float fPercentComplete = (AUTO_ZOOM_TARGET_TIME - nRemainingAutoZoomTime) / static_cast<float>(AUTO_ZOOM_TARGET_TIME);

		const float fZoomRange   = pScreenWorld->m_fTargetZoom - pScreenWorld->m_fPreviousZoom;
		const float fNewZoom     = pScreenWorld->m_fPreviousZoom + fZoomRange * fPercentComplete;

		pInfinity->SetZoom(fNewZoom);

		const int nPreviousX = pScreenWorld->m_ptPreviousView.x;
		const int nPreviousY = pScreenWorld->m_ptPreviousView.y;

		const int nViewPortWidth  = pViewPort->right - pViewPort->left;
		const int nViewPortHeight = pViewPort->bottom - pViewPort->top;

		const int nDeltaX = pScreenWorld->m_ptTarget.x - nPreviousX;
		const int nDeltaY = pScreenWorld->m_ptTarget.y - nPreviousY;

		// Patch: Scroll via exact coordinates
		// |
		// | const int nNewX = (nPreviousX - nViewPortWidth / 2) + static_cast<int>(nDeltaX * fZoomPercent);
		// | const int nNewY = (nPreviousY - nViewPortHeight / 2) + static_cast<int>(nDeltaY * fZoomPercent);
		// |
		// | pInfinity->SetViewPosition(nNewX, nNewY, 1);
		// |
		pInfinity->m_ptCurrentPosExact.x = (nPreviousX - nViewPortWidth / 2) * 10000 + static_cast<int>(nDeltaX * 10000 * fPercentComplete);
		pInfinity->m_ptCurrentPosExact.y = (nPreviousY - nViewPortHeight / 2) * 10000 + static_cast<int>(nDeltaY * 10000 * fPercentComplete);
		// |
		setViewPositionFromExact(pInfinity);
	}

	// Patch: Handle uncapped fps
	// |
	pArea->m_cGameAreaNotes.UpdateButtonPositions();
}

static void zoomOutToLocalMap(TimeType nCurrentTime, bool bOverwriteOriginal, bool bForceInstant)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CScreenWorld *const pScreenWorld = pChitin->m_pEngineWorld;
	CInfGame *const pGame = pChitin->m_pObjectGame;
	CInfinity *const pInfinity = &pGame->m_gameAreas[pGame->m_visibleArea]->m_cInfinity;
	CRect *const pViewPort = &pInfinity->rViewPort;

	lua_State *const L = *p_g_lua;
	lua_getglobal(L, "Infinity_GetArea");
	lua_pushstring(L, "AREA_MAP_BACKGROUND");
	lua_callk(L, 1, 4, 0, nullptr);
	const lua_Integer nAreaMapBackgroundHeight = lua_tointeger(L, -1);
	lua_settop(L, -5);

	const int nViewPortWidth = pViewPort->right - pViewPort->left;
	const int nViewPortHeight = pViewPort->bottom - pViewPort->top;

	const float fViewPortWidthPercentOfArea = static_cast<short>(pInfinity->nAreaX) / static_cast<float>(nViewPortWidth);
	const float fViewPortHeightPercentOfArea = static_cast<short>(pInfinity->nAreaY) / (nViewPortHeight - nAreaMapBackgroundHeight * pInfinity->m_fZoom);

	const float fViewPortPercentOfArea = (std::max)(fViewPortWidthPercentOfArea, fViewPortHeightPercentOfArea);

	// Vanilla Bugfix: Improve auto zoom criteria so multiple auto zooms aren't initiated in succession
	// |
	// | if (fViewPortPercentOfArea > 0.999f && fViewPortPercentOfArea < 1.001f)
	// | {
	// |	return;
	// | }
	// |
	const CPoint ptPreviousView {
		pInfinity->nNewX + nViewPortWidth / 2,
		pInfinity->nNewY + nViewPortHeight / 2
	};

	const float fPreviousZoom = pInfinity->m_fZoom;

	const CPoint ptTarget {
		static_cast<short>(pInfinity->nAreaX) / 2,
		static_cast<short>(pInfinity->nAreaY) / 2 - static_cast<int>(nAreaMapBackgroundHeight * 0.5f * fViewPortPercentOfArea * pInfinity->m_fZoom)
	};

	const float fTargetZoom = fViewPortPercentOfArea * pInfinity->m_fZoom;
	// |
	if (ptPreviousView.x == ptTarget.x && ptPreviousView.y == ptTarget.y && std::abs(fPreviousZoom - fTargetZoom) < 0.01f)
	{
		return;
	}

	pScreenWorld->m_ptPreviousView    = ptPreviousView;
	pScreenWorld->m_rPreviousViewPort = *pViewPort;
	pScreenWorld->m_fPreviousZoom     = fPreviousZoom;

	pScreenWorld->m_ptTarget    = ptTarget;
	pScreenWorld->m_fTargetZoom = fTargetZoom;

	//FPrint("ZoomToMap() initial - previous: (%04d,%04d) %f, target: (%04d,%04d) %f\n",
	//	pScreenWorld->m_ptPreviousView.x, pScreenWorld->m_ptPreviousView.y, pScreenWorld->m_fPreviousZoom,
	//	pScreenWorld->m_ptTarget.x, pScreenWorld->m_ptTarget.y, pScreenWorld->m_fTargetZoom
	//);

	if (bOverwriteOriginal)
	{
		// Patch: Maintain map engine viewport position separately
		// |
		ptMapPosExact.x = pInfinity->m_ptCurrentPosExact.x;
		ptMapPosExact.y = pInfinity->m_ptCurrentPosExact.y;

		pScreenWorld->m_ptOriginalView    = ptPreviousView;
		pScreenWorld->m_rOriginalViewPort = *pViewPort;
		pScreenWorld->m_fOriginalZoom     = pScreenWorld->m_fPreviousZoom;
	}

	// Patch: Scroll via exact coordinates
	// |
	// | pScreenWorld->m_nZoomCurStep = 0;
	// |
	pScreenWorld->m_bAutoZooming = true;
	// |
	nRemainingAutoZoomTime = AUTO_ZOOM_TARGET_TIME;
	nLastAutoZoomTime = nCurrentTime;

	if (bForceInstant || pGame->m_options.m_bAreaMapZoom == 0)
	{
		// Patch: Scroll via exact coordinates
		// |
		// | pScreenWorld->m_nZoomCurStep = 10;
		// |
		nRemainingAutoZoomTime = 0;
	}
}

///////////
// Hooks //
///////////

void EEex::UncapFPS_Hook_OnAfterAreaActivated(CGameArea* pArea)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;

	if (pChitin->pActiveEngine != pChitin->m_pEngineMap)
	{
		return;
	}

	zoomOutToLocalMap(getTime(), true, true);
}

void EEex::UncapFPS_Hook_OnBeforeAreaDeactivated(CGameArea* pArea)
{
	// Vanilla Bugfix: Hovering over an object while opening the local map shouldn't prevent area changes
	// |
	pArea->m_iPicked = -1;

	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;

	if (pChitin->pActiveEngine != pChitin->m_pEngineMap)
	{
		return;
	}

	CInfinity *const pInfinity = &pArea->m_cInfinity;
	CScreenWorld *const pScreenWorld = pChitin->m_pEngineWorld;

	pInfinity->SetZoom(pScreenWorld->m_fOriginalZoom);

	CRect *const pViewPort = &pInfinity->rViewPort;
	const int nViewPortWidth  = pViewPort->right - pViewPort->left;
	const int nViewPortHeight = pViewPort->bottom - pViewPort->top;

	pInfinity->m_ptCurrentPosExact.x = (pScreenWorld->m_ptOriginalView.x - nViewPortWidth / 2) * 10000;
	pInfinity->m_ptCurrentPosExact.y = (pScreenWorld->m_ptOriginalView.y - nViewPortHeight / 2) * 10000;
	setViewPositionFromExact(pInfinity);
}

void EEex::UncapFPS_Hook_OnBeforeAreaRendered()
{
	lua_State *const L = *p_g_lua;
	luaCallProtected(L, 0, 0, [&](int _)
	{
		lua_getglobal(L, "EEex_UncapFPS_LuaHook_CheckKeyboardScroll");
	});

	handleAreaAutoZoom();
}

///////////////
// Overrides //
///////////////

void CScreenMap::Override_CenterViewPort(CPoint* ptPoint)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;
	CInfinity *const pInfinity = &pGame->m_gameAreas[pGame->m_visibleArea]->m_cInfinity;
	CScreenWorld *const pWorld = pChitin->m_pEngineWorld;

	CPoint worldPoint;
	pInfinity->ScreenToWorld(&worldPoint, ptPoint);

	CRect *const pOriginalViewPort = &pWorld->m_rOriginalViewPort;
	const int nOriginalViewPortCenterX = (pOriginalViewPort->right - pOriginalViewPort->left) / 2;
	const int nOriginalViewPortCenterY = (pOriginalViewPort->bottom - pOriginalViewPort->top) / 2;

	int nX = worldPoint.x - nOriginalViewPortCenterX;
	int nY = worldPoint.y - nOriginalViewPortCenterY;
	// |
	// Patch: Directly call EEex's reimplementation (instead of the shim) to force fit even though the map engine is active
	// |
	beforeWorldScreenDeactivatedMenuStates.fZoom = pWorld->m_fOriginalZoom;
	fitViewPosition(pInfinity, &nX, &nY, &pWorld->m_rOriginalViewPort, &beforeWorldScreenDeactivatedMenuStates, true);

	// Patch: Maintain map engine viewport position separately
	// |
	ptMapPosExact.x = nX * 10000;
	ptMapPosExact.y = nY * 10000;

	pWorld->m_ptOriginalView.x = nX + nOriginalViewPortCenterX;
	pWorld->m_ptOriginalView.y = nY + nOriginalViewPortCenterY;
}

void CScreenWorld::Override_ResetZoom()
{
	this->m_ptPreviousView = this->m_ptTarget;
	this->m_fPreviousZoom  = this->m_fTargetZoom;

	this->m_ptTarget    = this->m_ptOriginalView;
	this->m_fTargetZoom = this->m_fOriginalZoom;

	//FPrint("ResetZoom() reverse - previous: (%04d,%04d) %f, target: (%04d,%04d) %f\n",
	//	this->m_ptPreviousView.x, this->m_ptPreviousView.y, this->m_fPreviousZoom,
	//	this->m_ptTarget.x, this->m_ptTarget.y, this->m_fTargetZoom
	//);

	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;
	CInfinity *const pInfinity = &pGame->m_gameAreas[pGame->m_visibleArea]->m_cInfinity;

	const TimeType nCurrentTime = getTime();

	if (!this->m_bAutoZooming)
	{
		this->m_bAutoZooming = true;

		// Patch: Scroll via exact coordinates
		// |
		// | this->m_nZoomCurStep = 0;
		// |
		nRemainingAutoZoomTime = AUTO_ZOOM_TARGET_TIME;
		nLastAutoZoomTime = nCurrentTime;

		if (pGame->m_options.m_bAreaMapZoom == 0)
		{
			// Patch: Scroll via exact coordinates
			// |
			// | this->m_nZoomCurStep = 10;
			// |
			nRemainingAutoZoomTime = 0;
		}
	}
	else
	{
		// Patch: Scroll via exact coordinates
		// |
		// | this->m_nZoomCurStep = 10 - this->m_nZoomCurStep;
		// |
		nRemainingAutoZoomTime = AUTO_ZOOM_TARGET_TIME - nRemainingAutoZoomTime;
		nLastAutoZoomTime = nCurrentTime;
	}
}

void CScreenWorld::Override_ZoomToMap(bool bOverwriteOriginal)
{
	CBaldurChitin *const pChitin = *p_g_pBaldurChitin;
	CInfGame *const pGame = pChitin->m_pObjectGame;
	CInfinity *const pInfinity = &pGame->m_gameAreas[pGame->m_visibleArea]->m_cInfinity;

	const TimeType nCurrentTime = getTime();

	if (!this->m_bAutoZooming)
	{
		zoomOutToLocalMap(nCurrentTime, bOverwriteOriginal, false);
	}
	else
	{
		// Vanilla Bugfix: Properly reverse
		// |
		// | this->m_ptPreviousView = this->m_ptTarget;
		// | this->m_fPreviousZoom  = this->m_fTargetZoom;
		// |
		// | this->m_ptTarget    = this->m_ptOriginalView;
		// | this->m_fTargetZoom = this->m_fOriginalZoom;
		// |
		const CPoint previousViewTemp = this->m_ptPreviousView;
		const float fPreviousZoomTemp = this->m_fPreviousZoom;
		// |
		this->m_ptPreviousView = this->m_ptTarget;
		this->m_fPreviousZoom  = this->m_fTargetZoom;
		// |
		this->m_ptTarget = previousViewTemp;
		this->m_fTargetZoom = fPreviousZoomTemp;

		//FPrint("ZoomToMap() reverse - previous: (%04d,%04d) %f, target: (%04d,%04d) %f\n",
		//	this->m_ptPreviousView.x, this->m_ptPreviousView.y, this->m_fPreviousZoom,
		//	this->m_ptTarget.x, this->m_ptTarget.y, this->m_fTargetZoom
		//);

		// Patch: Scroll via exact coordinates
		// |
		// | this->m_nZoomCurStep = 10 - this->m_nZoomCurStep;
		// |
		nRemainingAutoZoomTime = AUTO_ZOOM_TARGET_TIME - nRemainingAutoZoomTime;
		nLastAutoZoomTime = nCurrentTime;
	}
}

//----------------------------------//
//          Initialization          //
//----------------------------------//

void initUncapFPS()
{
	const TimeType initTime = getInitTime();
	nLastFlipEndTime = initTime;
	nLastFullTickStartTime = initTime;
	nLastScrollTime = initTime;
	nLastSyncUpdateTime = initTime;
	nTargetNextFullTickStartTime = initTime;

	EEex::UncapFPS_LuaGCSteps = 50;
}

void EEex::OnTargetExecutableInitialized()
{
	//EngineVal<CString> sVersion = CChitin::GetVersionString();
	//FPrint("Engine Version: \"%s\"\n", sVersion->m_pchData);
}
