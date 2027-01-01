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

#include "release_notes/ReleaseNotesRml.h"
#include "version.h"
#include "Brand.h"

using namespace RUBIDIUM;

static const char* g_szLogLevels[LOGGER::kLOGLEVEL_COUNT] = { "trace", "info", "warning", "error", "off" };

static void GetRubidiumPath (std::string& sPath)
{
   sPath += "/" PRODUCT_APPDATA_DIR;
   std::filesystem::create_directories (sPath);
}

// ---------------------------------------------------------------------------
// CLASS: APP
// ---------------------------------------------------------------------------

APP::APP (std::string sHomePath, ILOGGER* pILogger) :
   m_sHomePath (std::move (sHomePath)),
   m_pILogger (pILogger),
   m_pSneeze (nullptr),
   m_pSilo (nullptr),
   m_pLogger (new LOGGER (pILogger)),
   m_bApplyUpdate (false),
   m_pUpdater (nullptr),
   m_pReleaseNotes (nullptr)
{
   GetRubidiumPath (m_sHomePath);
}

APP::~APP () 
{ 
   DestroyLogger ();

   // Fallback: ApplyUpdate() spawns while m_pUpdater is still alive. If the
   // updater was already destroyed, ~APP is the last chance to launch apply.
   if (m_bApplyUpdate)
   {
      UPDATER_NATIVE Updater (nullptr);

      Updater.SpawnApply ();
   }
}

void APP::DestroyLogger ()
{
   delete m_pLogger;
   m_pLogger = nullptr;

   delete m_pILogger;
   m_pILogger = nullptr;
}

// ---------------------------------------------------------------------------
// Storage
// ---------------------------------------------------------------------------

void APP::Storage_Open (SNEEZE::ENGINE* pSneeze)
{
   m_pSneeze = pSneeze;

   m_pSilo = m_pSneeze->Storage ()->Silo_Open (m_sHomePath + "/Browser", m_pSneeze->Path_Session () + "/Browser", SNEEZE::ENGINE::sUSER_DEFAULT);
   m_pSilo->Attach ();

   Settings_Import ();

   std::string sLevel = Storage_Get (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "logger.level", g_szLogLevels[LOGGER::kLOGLEVEL_Info]).get<std::string> ();

   for (int nLevel = 0; nLevel < LOGGER::kLOGLEVEL_COUNT; nLevel++)
   {
      if (sLevel == g_szLogLevels[nLevel])
         m_pLogger->LogLevel (static_cast<LOGGER::eLOGLEVEL> (nLevel));
   }
}

void APP::Storage_Close ()
{
   if (m_pSilo)
   {
      m_pSilo->Detach ();

      m_pSneeze->Storage ()->Silo_Close (m_pSilo);
      m_pSilo = nullptr;
   }

   m_pSneeze = nullptr;
}

nlohmann::json APP::Storage_Get (SNEEZE::eSILO_SCOPE eScope, const std::string& sPath, const nlohmann::json& jDefault) const
{
   nlohmann::json jValue;

   if (m_pSilo)
      jValue = m_pSilo->Get (eScope, sPath);

   bool bMatch = jValue.is_number () ? jDefault.is_number () : (jValue.type () == jDefault.type ());

   return bMatch ? jValue : jDefault;
}

void APP::Storage_Set (SNEEZE::eSILO_SCOPE eScope, const std::string& sPath, const nlohmann::json& jValue)
{
   if (m_pSilo  &&  m_pSilo->Get (eScope, sPath) != jValue)
      m_pSilo->Set (eScope, sPath, jValue);
}

// ---------------------------------------------------------------------------
// Import of settings.json, where earlier versions kept everything
// ---------------------------------------------------------------------------

static void Settings_Copy (const nlohmann::json& jFrom, const char* pszFrom, nlohmann::json& jTo, const char* pszTo)
{
   nlohmann::json::json_pointer pFrom (pszFrom);

   if (jFrom.contains (pFrom))
      jTo[nlohmann::json::json_pointer (pszTo)] = jFrom[pFrom];
}

static void Settings_Read (const nlohmann::json& jFrom, const char* pszFrom, bool& bValue)
{
   nlohmann::json::json_pointer pFrom (pszFrom);

   if (jFrom.contains (pFrom)  &&  jFrom[pFrom].is_boolean ())
      bValue = jFrom[pFrom].get<bool> ();
}

static bool Settings_Read (const nlohmann::json& jFrom, const char* pszFrom, float& fValue)
{
   nlohmann::json::json_pointer pFrom (pszFrom);
   bool                         bResult = jFrom.contains (pFrom)  &&  jFrom[pFrom].is_number ();

   if (bResult)
      fValue = jFrom[pFrom].get<float> ();

   return bResult;
}

// The device's document is written last and all at once, so finding anything in
// it means the import was finished, and an interrupted one starts over. The file
// is deleted only once both documents are on disk.

void APP::Settings_Import ()
{
   std::string     sPathname = m_sHomePath + "/settings.json";
   std::error_code ec;

   if (std::filesystem::exists (sPathname, ec))
   {
      bool bImported = !m_pSilo->Get (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "").empty ();

      if (!bImported)
      {
         std::ifstream  file (sPathname);
         nlohmann::json jSettings = nlohmann::json::parse (file, nullptr, false);

         if (jSettings.is_object ())
         {
            SNEEZE::ENGINE::CONFIG        Config;
            SNEEZE::ENGINE::USER_DEFAULT& Default = Config.Default;
            nlohmann::json                jUser   = nlohmann::json::object ();
            nlohmann::json                jDevice = nlohmann::json::object ();

            m_pSneeze->GetConfig (Config);

            Settings_Read (jSettings, "/developer/guides/body",  Config.bGuides_Body);
            Settings_Read (jSettings, "/developer/guides/orbit", Config.bGuides_Orbit);
            Settings_Read (jSettings, "/developer/labels/body",  Config.bLabels_Body);
            Settings_Read (jSettings, "/developer/hud",          Config.bHud);
            Settings_Read (jSettings, "/movement/scale",         Config.fMoveScale);

            Default.bAmbient     = Settings_Read (jSettings, "/defaults/ambient",      Default.fAmbient);
            Default.bZoom        = Settings_Read (jSettings, "/defaults/zoom",         Default.fZoom);
            Default.bSpread      = Settings_Read (jSettings, "/defaults/spread",       Default.fSpread);
            Default.bTimeScale   = Settings_Read (jSettings, "/defaults/timescale",    Default.fTimeScale);
            Default.bTrailLength = Settings_Read (jSettings, "/defaults/trail_length", Default.fTrailLength);

            m_pSneeze->SetConfig (Config);

            // settings.json always held a home page, chosen or not.
            if (!jSettings.contains ("homepage")  ||  jSettings["homepage"] != PRODUCT_HOME_URL)
               Settings_Copy (jSettings, "/homepage", jUser, "/homepage");

            Settings_Copy (jSettings, "/url_history",       jUser,   "/url_history");

            Settings_Copy (jSettings, "/window",            jDevice, "/window/browser");
            Settings_Copy (jSettings, "/inspector_rml",     jDevice, "/window/inspector");
            Settings_Copy (jSettings, "/settings_window",   jDevice, "/window/settings");
            Settings_Copy (jSettings, "/updater",           jDevice, "/updater");
            Settings_Copy (jSettings, "/release_notes",     jDevice, "/release_notes");
            Settings_Copy (jSettings, "/logger",            jDevice, "/logger");
            Settings_Copy (jSettings, "/developer/console", jDevice, "/developer/console");

            m_pSilo->Set (SNEEZE::kSILO_SCOPE_PERMANENT_USER,   "", jUser);
            m_pSilo->Set (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "", jDevice);

            m_pSilo->Detach ();
            m_pSilo->Attach ();

            bImported = std::filesystem::exists (m_pSilo->Pathname (SNEEZE::kSILO_SCOPE_PERMANENT_USER,   "json"), ec)  &&
                        std::filesystem::exists (m_pSilo->Pathname (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "json"), ec);
         }
      }

      if (bImported)
         std::filesystem::remove (sPathname, ec);
      else
         m_pLogger->Log (LOGGER::kLOGLEVEL_Warning, "App", "Could not import " + sPathname);
   }
}

// ---------------------------------------------------------------------------
// URL history
// ---------------------------------------------------------------------------

static const size_t kURL_HISTORY_MAX = 250;

std::vector<std::string> APP::UrlHistory_Read (SNEEZE::eSILO_SCOPE eScope) const
{
   std::vector<std::string> asUrl;

   for (const nlohmann::json& jEntry : Storage_Get (eScope, "url_history", nlohmann::json::array ()))
   {
      if (jEntry.is_string ())
         asUrl.push_back (jEntry.get<std::string> ());
   }

   return asUrl;
}

std::vector<std::string> APP::UrlHistory (SNEEZE::CONTEXT::eSESSION eSession) const
{
   std::vector<std::string> asUrl = UrlHistory_Read (SNEEZE::kSILO_SCOPE_PERMANENT_USER);

   if (eSession == SNEEZE::CONTEXT::kSESSION_TRANSITORY)
   {
      std::vector<std::string> asSession = UrlHistory_Read (SNEEZE::kSILO_SCOPE_TEMPORARY_USER);

      for (const std::string& sUrl : asSession)
         asUrl.erase (std::remove (asUrl.begin (), asUrl.end (), sUrl), asUrl.end ());

      asUrl.insert (asUrl.begin (), asSession.begin (), asSession.end ());
   }

   return asUrl;
}

std::vector<std::string> APP::UrlHistory_Match (const std::string& sQuery, SNEEZE::CONTEXT::eSESSION eSession) const
{
   std::vector<std::string> asUrl;
   std::vector<std::string> asHistory = UrlHistory (eSession);
   std::string              sNeedle;
   size_t                   nFirst = sQuery.find_first_not_of (" \t\r\n");
   size_t                   nLast  = sQuery.find_last_not_of  (" \t\r\n");

   if (nFirst != std::string::npos)
      sNeedle = UTILS::ToLowerEx (sQuery.substr (nFirst, nLast - nFirst + 1));

   if (sNeedle.empty ())
   {
      asUrl = asHistory;
   }
   else
   {
      for (size_t nUrl = 0; nUrl < asHistory.size (); nUrl++)
      {
         std::string sHaystack = UTILS::ToLowerEx (asHistory[nUrl]);

         if (sHaystack.find (sNeedle) != std::string::npos)
            asUrl.push_back (asHistory[nUrl]);
      }
   }

   return asUrl;
}

void APP::UrlHistory_Add (const std::string& sUrl, SNEEZE::CONTEXT::eSESSION eSession)
{
   // Trim surrounding whitespace; an empty / blank URL is never recorded.
   size_t nFirst = sUrl.find_first_not_of (" \t\r\n");
   size_t nLast  = sUrl.find_last_not_of  (" \t\r\n");

   if (nFirst != std::string::npos)
   {
      SNEEZE::eSILO_SCOPE      eScope   = (eSession == SNEEZE::CONTEXT::kSESSION_TRANSITORY) ? SNEEZE::kSILO_SCOPE_TEMPORARY_USER : SNEEZE::kSILO_SCOPE_PERMANENT_USER;
      std::string              sTrimmed = sUrl.substr (nFirst, nLast - nFirst + 1);
      std::vector<std::string> asUrl    = UrlHistory_Read (eScope);

      // Drop any existing exact duplicate so the URL re-surfaces at the top.
      asUrl.erase (std::remove (asUrl.begin (), asUrl.end (), sTrimmed), asUrl.end ());
      asUrl.insert (asUrl.begin (), sTrimmed);

      if (asUrl.size () > kURL_HISTORY_MAX)
         asUrl.resize (kURL_HISTORY_MAX);

      Storage_Set (eScope, "url_history", asUrl);
   }
}

void APP::UrlHistory_Remove (const std::string& sUrl)
{
   for (SNEEZE::eSILO_SCOPE eScope : { SNEEZE::kSILO_SCOPE_PERMANENT_USER, SNEEZE::kSILO_SCOPE_TEMPORARY_USER })
   {
      std::vector<std::string> asUrl = UrlHistory_Read (eScope);
      auto                     it    = std::remove (asUrl.begin (), asUrl.end (), sUrl);

      if (it != asUrl.end ())
      {
         asUrl.erase (it, asUrl.end ());

         Storage_Set (eScope, "url_history", asUrl);
      }
   }
}

// ---------------------------------------------------------------------------
// Movement speed
// ---------------------------------------------------------------------------

float APP::MovementScale () const
{
   SNEEZE::ENGINE::CONFIG Config;

   m_pSneeze->GetConfig (Config);

   return std::clamp (Config.fMoveScale, kMovementScaleMin, kMovementScaleMax);
}

void APP::MovementScale (float fScale)
{
   SNEEZE::ENGINE::CONFIG Config;

   m_pSneeze->GetConfig (Config);
   Config.fMoveScale = std::clamp (fScale, kMovementScaleMin, kMovementScaleMax);
   m_pSneeze->SetConfig (Config);
}

std::string const & APP::sFontFamily () const &
{
   return m_sFontFamily;
}

std::string const & APP::sHomePath () const &
{
   return m_sHomePath;
}

LOGGER* APP::Logger () const
{
   return m_pLogger;
}

void APP::sFontFamily (const std::string& _sFontFamily)
{
   m_sFontFamily = _sFontFamily;
}

// ---------------------------------------------------------------------------
// SDL Window Registry
// ---------------------------------------------------------------------------

void APP::SDLWindow_Register (ISDLWINDOW* pSDLWindow)
{
   m_mapSDLWindow[pSDLWindow->SDLWindowID ()] = pSDLWindow;
}

void APP::SDLWindow_Unregister (ISDLWINDOW* pSDLWindow)
{
   m_mapSDLWindow.erase (pSDLWindow->SDLWindowID ());
}

void APP::SDLWindow_Translate (SDL_Event& Event)
{
   SDL_WindowID nWindowID = 0;

   switch (Event.type)
   {
      case SDL_EVENT_MOUSE_MOTION:                 nWindowID = Event.motion.windowID;  break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
      case SDL_EVENT_MOUSE_BUTTON_UP:              nWindowID = Event.button.windowID;  break;
      case SDL_EVENT_MOUSE_WHEEL:                  nWindowID = Event.wheel.windowID;   break;
      case SDL_EVENT_KEY_DOWN:
      case SDL_EVENT_KEY_UP:                       nWindowID = Event.key.windowID;     break;
      case SDL_EVENT_TEXT_INPUT:                   nWindowID = Event.text.windowID;    break;
      case SDL_EVENT_WINDOW_MOVED:
      case SDL_EVENT_WINDOW_RESIZED:
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
      case SDL_EVENT_WINDOW_MOUSE_LEAVE:
      case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
      case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
      case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
      case SDL_EVENT_WINDOW_FOCUS_GAINED:
      case SDL_EVENT_WINDOW_FOCUS_LOST:
      case SDL_EVENT_WINDOW_SHOWN:
      case SDL_EVENT_WINDOW_EXPOSED:               nWindowID = Event.window.windowID;  break;
   }

   if (nWindowID != 0)
   {
      auto it = m_mapSDLWindow.find (nWindowID);
      if (it != m_mapSDLWindow.end ())
         it->second->HandleEvent (Event);
   }
}

bool APP::s_bInWindowFilter = false;

bool APP::InWindowFilter ()
{
   return s_bInWindowFilter;
}

bool APP::SDLWindow_Filter (void* pParam, SDL_Event* pEvent)
{
   SDL_WindowID nWindowID = 0;

   switch (pEvent->type)
   {
      case SDL_EVENT_WINDOW_EXPOSED:                                                            // 516 - Window has been exposed and should be redrawn, and can be redrawn directly from event watchers for this event. data1 is 1 for live-resize expose events, 0 otherwise.
      case SDL_EVENT_WINDOW_SHOWN:
      case SDL_EVENT_WINDOW_MOVED:
      case SDL_EVENT_WINDOW_RESIZED:               nWindowID = pEvent->window.windowID; break;  // 518 - Window has been resized to data1xdata2
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:                                                 // 519 - The pixel size of the window has changed to data1xdata2
      case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED:                                          break;  // 533 - The window safe area has been changed
   }

   if (nWindowID != 0)
   {
      auto pApp = static_cast<APP*>(pParam);

      auto it = pApp->m_mapSDLWindow.find (nWindowID);
      if (it != pApp->m_mapSDLWindow.end ())
      {
         // This runs synchronously inside Cocoa's resize / fullscreen-transition
         // callbacks. Mark it so RmlUi/SDL_Renderer dialogs skip presenting to a
         // Metal drawable mid-transition (a crash); the main loop repaints them.
         s_bInWindowFilter = true;
         it->second->HandleEvent (*pEvent);
         s_bInWindowFilter = false;
      }
   }

   return true;
}

// ---------------------------------------------------------------------------
// IENGINE
// ---------------------------------------------------------------------------

std::string const& APP::sAppDataPath () const&
{
   return m_sHomePath;
}

std::string const& APP::sRenderer () const&
{
   static const std::string sRenderer ("halogen");
   return sRenderer;
}

void APP::Log (SNEEZE::IENGINE::eLOGLEVEL Level, const std::string& sModule, const std::string& sMessage)
{
   m_pLogger->Log (static_cast<LOGGER::eLOGLEVEL> (Level), sModule, sMessage);
}

bool APP::CreateUpdater (IUPDATER* pNotify)
{
   m_pUpdater = new UPDATER_NATIVE (pNotify);

   return m_pUpdater->Initialize ();
}

void APP::DestroyUpdater ()
{
   // Destroy the "Release Notes" popup here (called before SDL_Quit in the shell
   // Run () sequence) so RMLUI_SDL tears its window down while SDL is still up.
   delete m_pReleaseNotes;
   m_pReleaseNotes = nullptr;

   delete m_pUpdater;
   m_pUpdater = nullptr;
}

bool APP::PresentReleaseNotes (const std::string& sVersion, const std::string& sNotes, void* pOwner, bool bMarkSeen)
{
   bool bResult = false;

   if (!sNotes.empty ())
   {
      delete m_pReleaseNotes;
      m_pReleaseNotes = new RELEASE_NOTES_RML ();

      if (m_pReleaseNotes->Initialize (sVersion, sNotes))
      {
         m_pReleaseNotes->SetOwner (pOwner);
         m_pReleaseNotes->Show ();

         if (m_pReleaseNotes->IsOpen ())
         {
            m_pLogger->Log (LOGGER::kLOGLEVEL_Info, "App", "Showing release notes for " + sVersion);
            bResult = true;

            if (bMarkSeen  &&  m_pUpdater)
               m_pUpdater->ClearReleaseNotes ();
         }
         else
         {
            m_pLogger->Log (LOGGER::kLOGLEVEL_Warning, "App", "Release notes window failed to open for " + sVersion);
         }
      }
      else
      {
         m_pLogger->Log (LOGGER::kLOGLEVEL_Warning, "App", "Release notes window failed to initialize for " + sVersion);
      }
   }

   return bResult;
}

void APP::ShowReleaseNotesIfUpdated (void* pOwner)
{
   if (m_pUpdater)
   {
      std::string sVersion;
      std::string sNotes;

      if (m_pUpdater->PendingReleaseNotes (sVersion, sNotes))
      {
         if (!PresentReleaseNotes (sVersion, sNotes, pOwner, true))
         {
            if (sNotes.empty ())
            {
               m_pLogger->Log (LOGGER::kLOGLEVEL_Info, "App", "Pending release notes for " + sVersion + " have empty body; skipping");
               m_pUpdater->ClearReleaseNotes ();
            }
         }
      }
      else
      {
         // Already seen for this version, or offline on first launch -- still
         // save the notes so the ellipsis menu can show them later.
         m_pUpdater->EnsureReleaseNotesCached ();
      }
   }
}

void APP::ShowReleaseNotes (void* pOwner)
{
   if (m_pUpdater)
   {
      std::string sVersion;
      std::string sNotes;

      m_pUpdater->EnsureReleaseNotesCached ();

      if (m_pUpdater->SavedReleaseNotes (sVersion, sNotes))
      {
         if (!PresentReleaseNotes (sVersion, sNotes, pOwner, false))
         {
            if (sNotes.empty ())
               m_pLogger->Log (LOGGER::kLOGLEVEL_Info, "App", "Saved release notes for " + sVersion + " have empty body; skipping");
         }
      }
      else
      {
         m_pLogger->Log (LOGGER::kLOGLEVEL_Info, "App", "No saved release notes available for " + std::string (RUBIDIUM_VERSION));
      }
   }
}

bool APP::IsReleaseNotesOpen () const
{
   return m_pReleaseNotes  &&  m_pReleaseNotes->IsOpen ();
}

bool APP::MovementKeysSuppressed () const
{
   return false;
}

void APP::CheckForUpdate ()
{
   if (m_pUpdater)
   {
      m_pUpdater->SpawnBackgroundCheck (true, true);
   }
}

void APP::SkipUpdate ()
{
   if (m_pUpdater)
   {
      m_pUpdater->SkipVersion ();
   }
}

void APP::ApplyUpdate ()
{
   // Spawn before engine teardown. On Linux, delete m_pSneeze aborts the
   // process before ~APP runs, so a deferred apply in the destructor never fires.
   if (m_pUpdater)
   {
      m_pUpdater->SpawnApply ();
   }
   else
   {
      m_bApplyUpdate = true;
   }
}
