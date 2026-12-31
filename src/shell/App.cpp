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
   m_pLogger (new LOGGER (pILogger))
   , m_bApplyUpdate (false),
   m_pUpdater (nullptr),
   m_pReleaseNotes (nullptr)
{
   GetRubidiumPath (m_sHomePath);

   nlohmann::json jParsed;
   nlohmann::json jDefaults = {
      {
         "homepage", PRODUCT_HOME_URL
      },
      {
         "window", {
            {"x",         100},
            {"y",         100},
            {"width",     1280},
            {"height",    720},
            {"maximized", false}
         }
      },
      {  
         "updater", {
            {"skipped_version", ""}
         }
      },
      {
         "release_notes", {
            {"last_seen_version", ""},
            {"version",           ""},
            {"notes",             ""}
         }
      },
      {  
         "logger", {
            {"level", "info"}
         }
      },
      {
         "movement", {
            {"scale",   kMovementScaleDefault}
         }
      },
      {
         "inspector_rml", {
            {"width",     1280},
            {"height",    720},
            {"maximized", false}
         }
      },
      {
         "settings_window", {
            {"width",     1280},
            {"height",    720},
            {"maximized", false}
         }
      },
      {
         "developer", {
            { "console",      false },
            { "guides",       { { "orbit", false }, { "body", false } } },
            { "labels",       { { "body", true } } },
            { "hud",          false },
         }
      },
      {
         "url_history", nlohmann::json::array ()
      }
   };

   std::string sSettingsPath = m_sHomePath + "/settings.json";
   std::ifstream fIn (sSettingsPath);

   if (fIn.is_open ())
   {
      try
      {
         jParsed = nlohmann::json::parse (fIn);
      }
      catch (const nlohmann::json::exception&)
      {
      }
      fIn.close ();
   }

   // Start from defaults so every key the runtime reads exists, then overlay
   // whatever the user / older versions of Rubidium wrote. merge_patch is a
   // recursive (RFC 7396) merge: parsed values win where present, defaults
   // fill in any gaps. Avoids the historical crash mode where a settings file
   // from an older schema (missing e.g. "logger") caused an unchecked
   // jSettings["logger"]["level"] cast to throw and abort the process.
   m_jSettings = jDefaults;
   if (jParsed.is_object ())
      m_jSettings.merge_patch (jParsed);

   // Older versions kept the home page under "home", which nothing reads now.
   m_jSettings.erase ("home");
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

nlohmann::json APP::Settings () const
{
   std::lock_guard<std::mutex> guard (m_mxSettings);

   return m_jSettings;
}

void APP::Settings (const std::string& sPath, const nlohmann::json& jValue)
{
   std::lock_guard<std::mutex> guard (m_mxSettings);

   nlohmann::json& jSetting = m_jSettings[nlohmann::json::json_pointer (sPath)];

   if (jSetting != jValue)
   {
      jSetting = jValue;

      Settings_Save ();
   }
}

void APP::Settings_Save () const
{
   std::string     sPathname      = m_sHomePath + "/settings.json";
   std::string     sPathname_Temp = sPathname + ".temp";
   std::ofstream   file (sPathname_Temp, std::ios::trunc);
   std::error_code ec;
   bool            bSaved = false;

   if (file.is_open ())
   {
      file << m_jSettings.dump (3, ' ', false, nlohmann::json::error_handler_t::replace) << "\n";
      file.close ();

      if (!file.fail ())
      {
         std::filesystem::rename (sPathname_Temp, sPathname, ec);
         bSaved = !ec;
      }
   }

   if (!bSaved  &&  m_pLogger)
      m_pLogger->Log (LOGGER::kLOGLEVEL_Warning, "App", "Could not write " + sPathname);
}

// Maximum number of address-bar history entries retained in settings.json.
static const size_t kURL_HISTORY_MAX = 250;

std::vector<std::string> APP::UrlHistory () const
{
   std::lock_guard<std::mutex> guard (m_mxSettings);
   std::vector<std::string>    asUrl;

   auto it = m_jSettings.find ("url_history");

   if (it != m_jSettings.end ()  &&  it->is_array ())
   {
      for (const nlohmann::json& jEntry : *it)
      {
         if (jEntry.is_string ())
            asUrl.push_back (jEntry.get<std::string> ());
      }
   }

   return asUrl;
}

std::vector<std::string> APP::UrlHistory_Match (const std::string& sQuery) const
{
   std::vector<std::string> asUrl;
   std::vector<std::string> asHistory = UrlHistory ();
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

void APP::UrlHistory_Add (const std::string& sUrl)
{
   // Trim surrounding whitespace; an empty / blank URL is never recorded.
   size_t nFirst = sUrl.find_first_not_of (" \t\r\n");
   size_t nLast  = sUrl.find_last_not_of  (" \t\r\n");

   if (nFirst != std::string::npos)
   {
      std::lock_guard<std::mutex> guard (m_mxSettings);
      std::string                 sTrimmed = sUrl.substr (nFirst, nLast - nFirst + 1);

      nlohmann::json& jHistory = m_jSettings["url_history"];

      if (!jHistory.is_array ())
         jHistory = nlohmann::json::array ();

      // Drop any existing exact duplicate so the URL re-surfaces at the top.
      for (auto it = jHistory.begin (); it != jHistory.end (); )
      {
         if (it->is_string ()  &&  it->get<std::string> () == sTrimmed)
            it = jHistory.erase (it);
         else
            ++it;
      }

      jHistory.insert (jHistory.begin (), sTrimmed);

      while (jHistory.size () > kURL_HISTORY_MAX)
         jHistory.erase (jHistory.end () - 1);

      Settings_Save ();
   }
}

void APP::UrlHistory_Remove (const std::string& sUrl)
{
   std::lock_guard<std::mutex> guard (m_mxSettings);

   auto it = m_jSettings.find ("url_history");

   if (it != m_jSettings.end ()  &&  it->is_array ())
   {
      size_t nSize = it->size ();

      for (auto itEntry = it->begin (); itEntry != it->end (); )
      {
         if (itEntry->is_string ()  &&  itEntry->get<std::string> () == sUrl)
            itEntry = it->erase (itEntry);
         else
            ++itEntry;
      }

      if (it->size () != nSize)
         Settings_Save ();
   }
}

float APP::MovementScale () const
{
   std::lock_guard<std::mutex> guard (m_mxSettings);
   float                       fScale = kMovementScaleDefault;

   auto it = m_jSettings.find ("movement");

   if (it != m_jSettings.end ()  &&  it->is_object ())
   {
      auto itScale = it->find ("scale");

      if (itScale != it->end ()  &&  itScale->is_number ())
         fScale = itScale->get<float> ();
   }

   return std::clamp (fScale, kMovementScaleMin, kMovementScaleMax);
}

void APP::MovementScale (float fScale)
{
   Settings ("/movement/scale", std::clamp (fScale, kMovementScaleMin, kMovementScaleMax));
}

static void User_Default_Read (const nlohmann::json& jDefault, const char* pszKey, bool& bValue, float& fValue)
{
   auto it = jDefault.find (pszKey);

   bValue = (it != jDefault.end ()  &&  it->is_number ());

   if (bValue)
      fValue = it->get<float> ();
}

SNEEZE::ENGINE::USER_DEFAULT APP::User_Default () const
{
   std::lock_guard<std::mutex>  guard (m_mxSettings);
   SNEEZE::ENGINE::USER_DEFAULT Default;

   auto it = m_jSettings.find ("defaults");

   if (it != m_jSettings.end ()  &&  it->is_object ())
   {
      User_Default_Read (*it, "ambient",      Default.bAmbient,     Default.fAmbient);
      User_Default_Read (*it, "zoom",         Default.bZoom,        Default.fZoom);
      User_Default_Read (*it, "spread",       Default.bSpread,      Default.fSpread);
      User_Default_Read (*it, "timescale",    Default.bTimeScale,   Default.fTimeScale);
      User_Default_Read (*it, "trail_length", Default.bTrailLength, Default.fTrailLength);
   }

   return Default;
}

void APP::User_Default (const SNEEZE::ENGINE::USER_DEFAULT& Default)
{
   nlohmann::json jDefault = nlohmann::json::object ();

   if (Default.bAmbient)      jDefault["ambient"]      = Default.fAmbient;
   if (Default.bZoom)         jDefault["zoom"]         = Default.fZoom;
   if (Default.bSpread)       jDefault["spread"]       = Default.fSpread;
   if (Default.bTimeScale)    jDefault["timescale"]    = Default.fTimeScale;
   if (Default.bTrailLength)  jDefault["trail_length"] = Default.fTrailLength;

   Settings ("/defaults", jDefault);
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
         // cache notes in settings so the ellipsis menu can show them later.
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
