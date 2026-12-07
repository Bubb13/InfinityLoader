#pragma once
// Linux only. The game links SDL 2.0.4 statically and exports none of it, so every SDL function EEex calls goes through
// a pointer that resolveSdlFunctions() (debug_window.cpp) fills from the executable's symbol table. CMake force-includes
// this into imgui_impl_sdl2.cpp; it must come after <SDL.h> so the declarations there stay intact.

#include <SDL.h>
#include <SDL_syswm.h>

#define IL_SDL_FUNCTIONS(X) \
	X(CaptureMouse) X(CreateSystemCursor) X(CreateWindow) X(free) X(FreeCursor) X(GameControllerClose) \
	X(GameControllerGetAxis) X(GameControllerGetButton) X(GameControllerOpen) X(GetClipboardText) \
	X(GetCurrentVideoDriver) X(GetDisplayDPI) X(GetGlobalMouseState) X(GetKeyboardFocus) X(GetKeyName) \
	X(GetMouseFocus) X(GetPerformanceCounter) X(GetPerformanceFrequency) X(GetRelativeMouseMode) \
	X(GetRendererOutputSize) X(GetScancodeName) X(GetTicks) X(GetVersion) X(GetWindowDisplayIndex) \
	X(GetWindowFlags) X(GetWindowFromID) X(GetWindowID) X(GetWindowPosition) X(GetWindowSize) \
	X(GL_GetCurrentContext) X(GL_GetDrawableSize) X(GL_SwapWindow) X(HasClipboardText) X(IsGameController) \
	X(NumJoysticks) X(SetClipboardText) X(SetCursor) X(SetEventFilter) X(SetHint) X(SetTextInputRect) \
	X(ShowCursor) X(StartTextInput) X(StopTextInput) X(WarpMouseInWindow)

namespace il_sdl {
#define IL_SDL_DECLARE(name) inline decltype(&::SDL_##name) name = nullptr;
IL_SDL_FUNCTIONS(IL_SDL_DECLARE)
#undef IL_SDL_DECLARE
}

#define SDL_CaptureMouse (*il_sdl::CaptureMouse)
#define SDL_CreateSystemCursor (*il_sdl::CreateSystemCursor)
#define SDL_CreateWindow (*il_sdl::CreateWindow)
#define SDL_free (*il_sdl::free)
#define SDL_FreeCursor (*il_sdl::FreeCursor)
#define SDL_GameControllerClose (*il_sdl::GameControllerClose)
#define SDL_GameControllerGetAxis (*il_sdl::GameControllerGetAxis)
#define SDL_GameControllerGetButton (*il_sdl::GameControllerGetButton)
#define SDL_GameControllerOpen (*il_sdl::GameControllerOpen)
#define SDL_GetClipboardText (*il_sdl::GetClipboardText)
#define SDL_GetCurrentVideoDriver (*il_sdl::GetCurrentVideoDriver)
#define SDL_GetDisplayDPI (*il_sdl::GetDisplayDPI)
#define SDL_GetGlobalMouseState (*il_sdl::GetGlobalMouseState)
#define SDL_GetKeyboardFocus (*il_sdl::GetKeyboardFocus)
#define SDL_GetKeyName (*il_sdl::GetKeyName)
#define SDL_GetMouseFocus (*il_sdl::GetMouseFocus)
#define SDL_GetPerformanceCounter (*il_sdl::GetPerformanceCounter)
#define SDL_GetPerformanceFrequency (*il_sdl::GetPerformanceFrequency)
#define SDL_GetRelativeMouseMode (*il_sdl::GetRelativeMouseMode)
#define SDL_GetRendererOutputSize (*il_sdl::GetRendererOutputSize)
#define SDL_GetScancodeName (*il_sdl::GetScancodeName)
#define SDL_GetTicks (*il_sdl::GetTicks)
#define SDL_GetVersion (*il_sdl::GetVersion)
#define SDL_GetWindowDisplayIndex (*il_sdl::GetWindowDisplayIndex)
#define SDL_GetWindowFlags (*il_sdl::GetWindowFlags)
#define SDL_GetWindowFromID (*il_sdl::GetWindowFromID)
#define SDL_GetWindowID (*il_sdl::GetWindowID)
#define SDL_GetWindowPosition (*il_sdl::GetWindowPosition)
#define SDL_GetWindowSize (*il_sdl::GetWindowSize)
#define SDL_GL_GetCurrentContext (*il_sdl::GL_GetCurrentContext)
#define SDL_GL_GetDrawableSize (*il_sdl::GL_GetDrawableSize)
#define SDL_GL_SwapWindow (*il_sdl::GL_SwapWindow)
#define SDL_HasClipboardText (*il_sdl::HasClipboardText)
#define SDL_IsGameController (*il_sdl::IsGameController)
#define SDL_NumJoysticks (*il_sdl::NumJoysticks)
#define SDL_SetClipboardText (*il_sdl::SetClipboardText)
#define SDL_SetCursor (*il_sdl::SetCursor)
#define SDL_SetEventFilter (*il_sdl::SetEventFilter)
#define SDL_SetHint (*il_sdl::SetHint)
#define SDL_SetTextInputRect (*il_sdl::SetTextInputRect)
#define SDL_ShowCursor (*il_sdl::ShowCursor)
#define SDL_StartTextInput (*il_sdl::StartTextInput)
#define SDL_StopTextInput (*il_sdl::StopTextInput)
#define SDL_WarpMouseInWindow (*il_sdl::WarpMouseInWindow)

// Our SDL headers enable no video driver, so SysWMinfo's union is 4 bytes and the game's SDL would write its X11/Wayland
// handles past it. ImGui only reads the result on Windows and macOS.
#define SDL_GetWindowWMInfo(window, info) SDL_FALSE
