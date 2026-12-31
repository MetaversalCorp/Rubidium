// Copyright 2026 Metaversal Corporation
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//
// APPFRAME_SDL -- the SDL-backed browser frame and tab manager (macOS, Linux,
// iOS, Android). Mirrors the Win32 APPFRAME_NATIVE: it owns an array of
// per-tab objects (APPFRAMETAB_SDL) and switches the active tab.
//
// On Linux it also owns a CHROME_RML window (tab strip + URL bar) and the
// per-tab Filament canvases are reparented as X11 children of the chrome
// window. On macOS / iOS / Android there is no chrome window: a single tab is
// created whose canvas reuses the host SDL window directly.
//
// Windows uses its own direct-Win32 APPFRAME_NATIVE class that does not
// derive from APPFRAME_SDL.

#include "shell/ChromeRml.h"
#include "shell/AppFrameTab_SDL.h"
#include "settings_ui/SettingsRml.h"

#include <SDL3/SDL_events.h>

#ifndef RUBIDIUM_SHELL_APPFRAME_SDL_H
#define RUBIDIUM_SHELL_APPFRAME_SDL_H

struct SDL_Window;

namespace RUBIDIUM {

#define TAB_MAX_COUNT 24

class APPFRAME_SDL : public APPFRAME, public ICHROME_HOST, public ISETTINGS_HOST
{
public:
   APPFRAME_SDL (IAPPWINDOW* pController, SNEEZE::ENGINE* pSneeze, LOGGER* pLogger);
   ~APPFRAME_SDL () override;

   bool Initialize (int nWidth, int nHeight, const char* sTitle, SNEEZE::CONTEXT::eSESSION eSession = SNEEZE::CONTEXT::kSESSION_PERSISTENT);
   void Shutdown ();

   void ProcessInput ()   override;
   void ToggleInspector () override;
   void Reload (bool bReset);

   // Track viewport movement keys from SDL key events routed to any window in
   // this frame (chrome, canvas, inspector). The canvas child rarely receives
   // keyboard focus, so polling SDL_GetKeyboardState there is unreliable.
   void ApplyMovementKeyEvent (SDL_Event& Event);

   // Send a key or text event to the text field in the HUD or the scene that has
   // the keyboard. True when it was taken.
   bool Typing (SDL_Event& Event);

   // True while a text field in this frame should capture WASD movement keys.
   bool MovementKeysSuppressed () const;

   void* NativeWindow () const override;
   void* Init (APPFRAME* pAppFrame_From, SNEEZE::CONTEXT::eSESSION eSession = SNEEZE::CONTEXT::kSESSION_PERSISTENT) override;

   // ICHROME_HOST
   void Chrome_OnTabSelect (int nTabIx)              override;
   void Chrome_OnTabClose  (int nTabIx)              override;
   void Chrome_OnTabAdd    ()                        override;
   void Chrome_OnUrlSubmit (const std::string& sUrl) override;
   void Chrome_OnExit      ()                        override;
   void Chrome_OnNewWindow (SNEEZE::CONTEXT::eSESSION eSession) override;
   void Chrome_OnToggleInspector ()                  override;
   void Chrome_OnSetLogLevel (int nLevel)            override;
   int  Chrome_LogLevel () const                     override;
   void Chrome_OnSettings ()                         override;
   void Chrome_OnReleaseNotes ()                     override;
   void Chrome_OnUpdate ()                           override;
   std::vector<std::string> Chrome_UrlHistory (const std::string& sQuery) const override;

   // ISETTINGS_HOST
   SNEEZE::VIEWPORT* Settings_Viewport ()            override;

   // True if nWindowID is this frame's chrome window or its active tab's
   // canvas window -- used to scope global hotkeys (F12) to the focused frame.
   bool OwnsWindowID (SDL_WindowID nWindowID) const;

#if defined(RUBIDIUM_PLATFORM_LINUX) || defined(RUBIDIUM_PLATFORM_MACOS)
   void DismissChromeMenuIfClickOutside (SDL_Event& Event);
#endif

#if defined(RUBIDIUM_PLATFORM_MACOS)
   // macOS: the Filament Metal view is a subview of the chrome window, so mouse
   // events over the 3D viewport arrive with the chrome window's ID. Forward
   // the ones below the chrome strip to the active tab's canvas. Returns true
   // when the event was consumed and must not also reach chrome RmlUi.
   bool RouteViewportMouse (SDL_Event& Event);
#endif

protected:
   void FrameTabAdd    ();
   void FrameTabClose  (int nTabIx);
   void FrameTabActive (int nTabIx, bool bHideOld);
   void FrameTabsRefresh ();

   void* ParentNativeHandle () const;
   int   ContentTop () const;
   bool  HostWindowSize (int& nWidth, int& nHeight) const;
   void  TypingFollow ();

   SNEEZE::ENGINE*           m_pSneeze;

   CHROME_RML*               m_pChrome;
   SDL_Window*               m_pWindow;

   APPFRAMETAB_SDL*          m_apTab[TAB_MAX_COUNT];
   int                       m_nTabCount;
   int                       m_nTabIx_Active;

   // One Settings window per browser window, showing its tab in front.
   SETTINGS_RML*             m_pSettingsRml;

   SNEEZE::CONTEXT::eSESSION m_eSession;
   bool                      m_bOpen;

   // Previous frame's canvas mouse-button state, for the rising-edge test that
   // releases address-bar focus on the first click into the 3D view.
   bool                      m_bCanvasMouseDown;

   // The window taking text for a field in the HUD or the scene, 0 for none,
   // and the place it was last given for an on-screen keyboard.
   SDL_WindowID              m_nWindowID_Typing;
   SDL_Rect                  m_rcTyping;

#if defined(RUBIDIUM_PLATFORM_MACOS)
   // macOS: true while a button pressed in the viewport is still held, so a
   // drag that moves up over the chrome keeps feeding the canvas (SDL captures
   // the pointer to the chrome window on button-down).
   bool                      m_bCanvasCapture;
#endif
};

} // namespace RUBIDIUM

#endif // RUBIDIUM_SHELL_APPFRAME_SDL_H
