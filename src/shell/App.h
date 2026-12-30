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

#ifndef RUBIDIUM_SHELL_APP_H
#define RUBIDIUM_SHELL_APP_H

#include <SDL3/SDL_events.h>

namespace RUBIDIUM
{
   class APPFRAME;

   class ISDLWINDOW
   {
   public:
      virtual ~ISDLWINDOW () = default;

      virtual SDL_WindowID SDLWindowID () const = 0;
      virtual void         HandleEvent (SDL_Event& Event) = 0;
   };

   class IAPPWINDOW
   {
   public:
      virtual ~IAPPWINDOW () = default;

      virtual void Window_OnCreate  (APPFRAME* pAppFrame, APPFRAME* pAppFrame_From, int& nX, int& nY, int& nWidth, int& nHeight, bool& bMaximized) = 0;
      virtual void Window_OnDestroy (APPFRAME* pAppFrame) = 0;
      virtual void Window_OnFocus   (APPFRAME* pAppFrame) = 0;
      virtual void Window_OnBlur    (APPFRAME* pAppFrame) = 0;
      virtual void Window_OnNew     (APPFRAME* pAppFrame_From, SNEEZE::CONTEXT::eSESSION eSession) = 0;
      virtual void Window_OnExit    () = 0;
   };

   class IUPDATER;
   class UPDATER_NATIVE;
   class RELEASE_NOTES_RML;
   class APP : public SNEEZE::IENGINE
   {
   public:
      explicit APP (std::string sHomePath, ILOGGER* pILogger);
      ~APP ();

      virtual int Run () = 0;

      // === SDL Window Registry
      void SDLWindow_Register   (ISDLWINDOW* pSDLWindow);
      void SDLWindow_Unregister (ISDLWINDOW* pSDLWindow);
      void SDLWindow_Translate  (SDL_Event& Event);
      static bool SDLWindow_Filter (void* pParam, SDL_Event* pEvent);

      // True while SDLWindow_Filter is dispatching an event -- i.e. we are inside
      // SDL's event watch, which fires synchronously from within Cocoa's own
      // resize / fullscreen-transition callbacks. Presenting to a Metal drawable
      // in that window (as an RmlUi/SDL_Renderer dialog would) crashes while the
      // drawable is being recreated, so those windows skip GPU work here and let
      // the main loop repaint them once the callback unwinds.
      static bool InWindowFilter ();

      // === Settings (settings.json)
      //
      // Settings () returns a copy of the whole document. Settings (sPath,
      // jValue) sets the value at a JSON pointer ("/developer/guides/orbit")
      // and writes settings.json before it returns, so no change waits for a
      // clean exit; setting a value it already holds writes nothing. Any
      // thread may call either.
      nlohmann::json Settings () const;
      void           Settings (const std::string& sPath, const nlohmann::json& jValue);

      // === URL history (persisted under "url_history" in settings.json,
      //     unique, most-recent first, capped at 250). Shared by every chrome's
      //     address-bar dropdown. UrlHistory_Match returns the entries whose
      //     text contains sQuery (case-insensitive); an empty query returns
      //     the full list.
      std::vector<std::string> UrlHistory ()     const;
      std::vector<std::string> UrlHistory_Match (const std::string& sQuery) const;
      void                     UrlHistory_Add (const std::string& sUrl);
      void                     UrlHistory_Remove (const std::string& sUrl);

      // === Movement speed (WASD travel distance)
      //
      // Persisted under "movement.scale" as a multiplier (kMovementScaleMin ..
      // kMovementScaleMax, default kMovementScaleDefault). The '+'/'-'/'/' keys
      // and the Settings "Speed" slider both drive this single value; the
      // canvas feeds it to the engine each frame.
      static constexpr float kMovementScaleMin     = 0.1f;
      static constexpr float kMovementScaleMax     = 10.0f;
      static constexpr float kMovementScaleDefault = 1.0f;    // startup / '/' reset

      float MovementScale () const;
      void  MovementScale (float fScale);

      // === Notches
      //
      // The tab's zoom (VIEWPORT::Zoom) and the movement speed step in notches
      // of a tenth of a decade (1, 1.26, 1.58, 2, ...): Ctrl+'+'/'-' and each
      // Ctrl+wheel notch step the zoom one, '+'/'-' the speed.
      static constexpr int   kNotchPerDecade       = 10;

      // === The user's presentation defaults (Settings "Save as my defaults")
      //
      // Persisted under "defaults" in settings.json (ambient, zoom, spread,
      // timescale, trail_length) and handed to the engine at startup and on
      // save. A value the user never saved is absent, so the engine uses its
      // built-in default.
      SNEEZE::ENGINE::USER_DEFAULT User_Default () const;
      void                         User_Default (const SNEEZE::ENGINE::USER_DEFAULT& Default);

      // === Accessors
      std::string const & sHomePath ()   const &;
      std::string const & sFontFamily () const &;
      LOGGER*             Logger ()       const;

      // === Modifiers
      void sFontFamily (const std::string& _sFontFamily);

      bool CreateUpdater (IUPDATER* pNotify);
      void DestroyUpdater ();
      void CheckForUpdate ();
      void ApplyUpdate ();
      void SkipUpdate ();

      // Shown once after an update: if RubidiumSetup staged release notes for the
      // running build, display a modal "Release Notes" popup (owned by pOwner, the
      // main window's native handle) and clear the pending entry.
      void ShowReleaseNotesIfUpdated (void* pOwner);

      // Show the saved release notes for the running build (ellipsis menu).
      void ShowReleaseNotes (void* pOwner);

      // True while the "Release Notes" popup is open. Polled by the SDL chrome each
      // frame (APPFRAME_SDL::ProcessInput) to enforce in-app modality, since
      // windowing-system modality is unreliable for borderless SDL windows.
      bool IsReleaseNotesOpen () const;

      // SDL platforms: true while a text field (URL bar, inspector search, etc.)
      // should capture WASD-style movement keys. Win32 always returns false
      // (Canvas polls GetAsyncKeyState and checks the native URL Edit itself).
      virtual bool MovementKeysSuppressed () const;

   private:
      bool PresentReleaseNotes (const std::string& sVersion, const std::string& sNotes, void* pOwner, bool bMarkSeen);

      // Writes m_jSettings to settings.json through a temporary file renamed
      // over it, so a crash mid-write never leaves a truncated file. The
      // caller holds m_mxSettings.
      void Settings_Save () const;

      // Set only while SDLWindow_Filter (the SDL event watch) is dispatching --
      // see InWindowFilter (). Static: the watch is a single app-wide callback.
      static bool s_bInWindowFilter;

   public: // IENGINE
      std::string const & sAppDataPath ()       const  & override;
      std::string const & sRenderer ()          const  & override;
      void Log (eLOGLEVEL Level, const std::string& sModule, const std::string& sMessage) override;

   protected:
      // The LOGGER depends on the ILOGGER backend, so it must be torn down
      // first. DestroyLogger() deletes m_pLogger, then m_pILogger (the backend
      // APP was given), and is idempotent; ~APP calls it.
      void DestroyLogger ();

      std::string          m_sHomePath;
      UPDATER_NATIVE*      m_pUpdater;
      RELEASE_NOTES_RML*   m_pReleaseNotes;
      ILOGGER*             m_pILogger;

   private:
      std::string          m_sFontFamily;
      nlohmann::json       m_jSettings;
      mutable std::mutex   m_mxSettings;
      LOGGER*              m_pLogger;
      std::unordered_map<SDL_WindowID, ISDLWINDOW*> m_mapSDLWindow;

      bool                 m_bApplyUpdate;
   };
}

#include "shell/AppFrame.h"
#include "canvas/Canvas.h"

#endif // RUBIDIUM_SHELL_APP_H
