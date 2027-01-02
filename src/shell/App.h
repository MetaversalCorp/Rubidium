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

      // === Storage
      //
      // What the browser itself remembers, in a silo of its own (the engine keeps
      // its own settings, ENGINE::CONFIG). Open from just after the engine has
      // initialized until just before it is deleted. Opening it also sets the log
      // level.
      //
      //    PERMANENT_DEVICE  window.browser, window.inspector, updater,
      //                      release_notes, logger.level, developer.console
      //    PERMANENT_USER    homepage, overlays.directory, and the five below
      //    TEMPORARY_USER    the five below, from incognito tabs
      //
      //    url_history               where the user has been
      //    site.<url>                the name and icon found there
      //    view.<primary>            what the user has set for it
      //    overlays.global           the overlays every primary offers
      //    overlays.primary.<primary>  this one's own, and their order
      //
      // <url> and <primary> are hashes (TABHUD, which keeps all but the first).
      //
      // Storage_Get returns jDefault when nothing of its type is stored at the
      // path. Storage_Set reaches the disk before it returns, and writes nothing
      // when the value is the one already stored. Any thread may call any of them.
      void           Storage_Open  (SNEEZE::ENGINE* pSneeze);
      void           Storage_Close ();
      nlohmann::json Storage_Get   (SNEEZE::eSILO_SCOPE eScope, const std::string& sPath, const nlohmann::json& jDefault) const;
      void           Storage_Set   (SNEEZE::eSILO_SCOPE eScope, const std::string& sPath, const nlohmann::json& jValue);
      bool           Storage_Has   (SNEEZE::eSILO_SCOPE eScope, const std::string& sPath) const;
      void           Storage_Remove (SNEEZE::eSILO_SCOPE eScope, const std::string& sPath);

      // === URL history (unique, most-recent first, capped at 250), for every
      //     tab's drawer. An incognito session adds to a history of its own,
      //     which is gone when the browser exits, and lists it ahead of the
      //     normal one. UrlHistory_Match returns the entries
      //     whose text contains sQuery (case-insensitive); an empty query
      //     returns the full list. UrlHistory_Remove removes from both.
      std::vector<std::string> UrlHistory        (SNEEZE::CONTEXT::eSESSION eSession) const;
      std::vector<std::string> UrlHistory_Match  (const std::string& sQuery, SNEEZE::CONTEXT::eSESSION eSession) const;
      void                     UrlHistory_Add    (const std::string& sUrl, SNEEZE::CONTEXT::eSESSION eSession);
      void                     UrlHistory_Remove (const std::string& sUrl);

      // === Movement speed (WASD travel distance)
      //
      // A multiplier (kMovementScaleMin .. kMovementScaleMax, default
      // kMovementScaleDefault) the engine keeps (ENGINE::CONFIG::fMoveScale).
      // The '+'/'-'/'/' keys and the Settings "Speed" slider both drive this
      // single value; the canvas feeds it to the viewport each frame.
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

      // SDL platforms: true while a text field in a window of its own (the
      // inspector's search) should capture WASD-style movement keys. Win32
      // always returns false.
      virtual bool MovementKeysSuppressed () const;

   private:
      bool PresentReleaseNotes (const std::string& sVersion, const std::string& sNotes, void* pOwner, bool bMarkSeen);

      // Moves what an earlier version left in settings.json into the browser's
      // storage and the engine's, and deletes the file.
      void Settings_Import ();

      std::vector<std::string> UrlHistory_Read (SNEEZE::eSILO_SCOPE eScope) const;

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
      SNEEZE::ENGINE*      m_pSneeze;
      SNEEZE::SILO*        m_pSilo;
      LOGGER*              m_pLogger;
      std::unordered_map<SDL_WindowID, ISDLWINDOW*> m_mapSDLWindow;

      bool                 m_bApplyUpdate;
   };
}

#include "shell/AppFrame.h"
#include "canvas/Canvas.h"

#endif // RUBIDIUM_SHELL_APP_H
