// Copyright 2026 Metaversal Corporation. All rights reserved.

#include "shell/TabHud.h"
#include "version.h"
#include "Brand.h"

#include <Eclips3/Chrono.h>
#include <Image.h>

#include <atomic>
#include <ctime>
#include <map>
#include <set>

using namespace RUBIDIUM;

using json = nlohmann::json;

static constexpr int    IMAGE_SIZE_MAX = 1024;      // pixels a side; the HUD refuses more
static constexpr int    LOGO_SHAPE_MAX = 5;      // times as wide as it is high
static constexpr size_t SITE_MAX       = 400;       // more than the history holds
static constexpr int    VIEW_COUNT     = 5;
static constexpr float  SAME_SHARE     = 1.0e-5f;   // values closer than this, as a share, are the same one

static constexpr int64_t TIME_DRIFT    = 10 * 64;   // ticks the simulated time can be off and still be the current one

static constexpr std::chrono::milliseconds VIEW_SAVE_DELAY { 500 };

static const char* const s_szPath_Global  = "overlays.global";
static const char* const s_szPath_Primary = "overlays.primary.";
static const char* const s_szPath_List    = "overlays.directory";
static const char* const s_szPath_Site    = "site";
static const char* const s_szPath_View    = "view.";
static const char* const s_szPath_Home    = "homepage";
static const char* const s_szKey_Compass  = "compass";       // beside a primary's view settings

namespace
{
   // The values of the default settings menu: the control, the name it is saved
   // under, and where the viewport and the engine keep it.
   struct VIEW_ITEM
   {
      const char*                    szId;
      const char*                    szKey;
      float (SNEEZE::VIEWPORT::*     pGet) () const;
      void  (SNEEZE::VIEWPORT::*     pSet) (float);
      bool  SNEEZE::USER_DEFAULT::*  pFlag;
      float SNEEZE::USER_DEFAULT::*  pValue;
   };

   const VIEW_ITEM s_aView[VIEW_COUNT] =
   {
      { "view.zoom",    "zoom",         &SNEEZE::VIEWPORT::Zoom,        &SNEEZE::VIEWPORT::Zoom,        &SNEEZE::USER_DEFAULT::bZoom,        &SNEEZE::USER_DEFAULT::fZoom,        },
      { "view.ambient", "ambient",      &SNEEZE::VIEWPORT::Ambient,     &SNEEZE::VIEWPORT::Ambient,     &SNEEZE::USER_DEFAULT::bAmbient,     &SNEEZE::USER_DEFAULT::fAmbient,     },
      { "view.spread",  "spread",       &SNEEZE::VIEWPORT::Spread,      &SNEEZE::VIEWPORT::Spread,      &SNEEZE::USER_DEFAULT::bSpread,      &SNEEZE::USER_DEFAULT::fSpread,      },
      { "view.time",    "timescale",    &SNEEZE::VIEWPORT::TimeScale,   &SNEEZE::VIEWPORT::TimeScale,   &SNEEZE::USER_DEFAULT::bTimeScale,   &SNEEZE::USER_DEFAULT::fTimeScale,   },
      { "view.trail",   "trail_length", &SNEEZE::VIEWPORT::TrailLength, &SNEEZE::VIEWPORT::TrailLength, &SNEEZE::USER_DEFAULT::bTrailLength, &SNEEZE::USER_DEFAULT::fTrailLength, },
   };

   // What a fabric says about itself, and what its signature says.
   struct INFO
   {
      std::string sUrl;
      std::string sName;
      std::string sCompany;
      std::string sFingerprint;
      std::string sContainer;
      std::string sSuccessor;
      std::string sIcon;            // its URL
      std::string sImage;           // the pathname it was saved under, or empty
      std::string sLogo;            // the same two, for its logo
      std::string sImage_Logo;
      bool        bSigned  = false; // the signature checks out
      bool        bTrusted = false; // and so does who it is from
      bool        bExpired = false;
   };

   // A fabric the user has added, as it was when the user approved it.
   struct OVERLAY
   {
      INFO        Info;
      bool        bGlobal = false;
   };

   // What was found at an overlay's URL this time.
   struct CHECK
   {
      INFO        Info;
      bool        bChanged = false;
      std::string sNote;
   };

   // The file comes in on a network thread, which only keeps what it holds.
   struct FETCH : public SNEEZE::IFILE
   {
      enum eKIND
      {
         kKIND_ICON_PRIMARY,
         kKIND_LOGO_PRIMARY,
         kKIND_ICON_OVERLAY,
         kKIND_ICON_FOUND,
         kKIND_OVERLAY,
         kKIND_FOUND,
         kKIND_DIRECTORY,
      };

      FETCH (ITABHUD* pTab, eKIND eKind, const std::string& sFor) :
         m_pTab  (pTab),
         m_eKind (eKind),
         m_sFor  (sFor),
         m_pFile (nullptr),
         m_bOk   (false),
         m_bDone (false)
      {
      }

      void OnFileReady (SNEEZE::FILE* pFile) override
      {
         pFile->ReadData (m_aData);
         m_bOk   = true;
         m_bDone = true;
         m_pTab->TabHud_Wake ();
      }

      void OnFileFailed (SNEEZE::FILE*) override
      {
         m_bDone = true;
         m_pTab->TabHud_Wake ();
      }

      // Waits for a callback that is running.
      void Close ()
      {
         if (m_pFile)
            m_pFile->Close ();

         m_pFile = nullptr;
      }

      ITABHUD*             m_pTab;
      eKIND                m_eKind;
      std::string          m_sFor;     // the URL of the fabric it is for
      SNEEZE::FILE*        m_pFile;
      std::vector<uint8_t> m_aData;
      bool                 m_bOk;
      std::atomic<bool>    m_bDone;
   };

   // ------------------------------------------------------------------------
   // Text
   // ------------------------------------------------------------------------

   std::string Text (const json& jBlock, const char* szKey)
   {
      return (jBlock.is_object ()  &&  jBlock.contains (szKey)  &&  jBlock[szKey].is_string ()) ? jBlock[szKey].get<std::string> () : std::string ();
   }

   bool Flag (const json& jBlock, const char* szKey)
   {
      return jBlock.is_object ()  &&  jBlock.contains (szKey)  &&  jBlock[szKey].is_boolean ()  &&  jBlock[szKey].get<bool> ();
   }

   std::string Trim (const std::string& sText)
   {
      size_t nFirst = sText.find_first_not_of (" \t\r\n");
      size_t nLast  = sText.find_last_not_of  (" \t\r\n");

      return (nFirst == std::string::npos) ? std::string () : sText.substr (nFirst, nLast - nFirst + 1);
   }

   bool Ends_Cut (std::string& sText, const std::string& sEnd)
   {
      bool bResult = sText.size () > sEnd.size ()  &&  UTILS::ToLowerEx (sText.substr (sText.size () - sEnd.size ())) == sEnd;

      if (bResult)
         sText.resize (sText.size () - sEnd.size ());

      return bResult;
   }

   // A URL without its query and fragment: where the camera starts is in the
   // query, and does not make it another fabric.
   std::string Url_Bare (const std::string& sUrl)
   {
      return sUrl.substr (0, sUrl.find_first_of ("?#"));
   }

   std::string Hash (const std::string& sText)
   {
      return SNEEZE::MSF::CHAIN::String_Hash (sText).substr (0, 32);
   }

   // For a fabric that gives no name: its file, else its host.
   std::string Name_From_Url (const std::string& sUrl)
   {
      std::string sBare   = Url_Bare (sUrl);
      size_t      nScheme = sBare.find ("://");
      std::string sRest   = (nScheme == std::string::npos) ? sBare : sBare.substr (nScheme + 3);
      size_t      nSlash  = sRest.find_last_of ('/');
      std::string sResult = (nSlash == std::string::npos) ? std::string () : sRest.substr (nSlash + 1);

      Ends_Cut (sResult, ".json");
      Ends_Cut (sResult, ".msf");

      if (sResult.empty ())
         sResult = sRest.substr (0, sRest.find ('/'));

      return sResult.empty () ? sUrl : sResult;
   }

   std::string Color_Text (uint32_t rgbColor)
   {
      char szText[8];
      std::snprintf (szText, sizeof (szText), "%06X", rgbColor & 0xFFFFFF);

      return szText;
   }

   // The same name always gets the same one.
   uint32_t Color_From_Name (const std::string& sName)
   {
      static const uint32_t s_argbColor[] = { 0x2F6FDE, 0x1E8E5A, 0xB4532A, 0x7A4FC9, 0xB03A6B, 0x0F7C8C, 0x8A6A12, 0x5A6472, };

      uint32_t nHash = 2166136261u;

      for (char c : sName)
         nHash = (nHash ^ static_cast<unsigned char> (c)) * 16777619u;

      return s_argbColor[nHash % (sizeof (s_argbColor) / sizeof (s_argbColor[0]))];
   }

   std::string Size_Text (size_t nSize)
   {
      char szText[32];

      if (nSize < 1024)
         std::snprintf (szText, sizeof (szText), "%u bytes", static_cast<unsigned int> (nSize));
      else if (nSize < 1024 * 1024)
         std::snprintf (szText, sizeof (szText), "%.1f KB", static_cast<double> (nSize) / 1024.0);
      else
         std::snprintf (szText, sizeof (szText), "%.1f MB", static_cast<double> (nSize) / (1024.0 * 1024.0));

      return szText;
   }

   // ------------------------------------------------------------------------
   // Fabrics
   // ------------------------------------------------------------------------

   INFO Info_Read (const SNEEZE::MSF& Msf, const std::string& sUrl)
   {
      INFO Info;

      Info.sUrl       = sUrl;
      Info.sName      = Trim (Msf.Application_Name ());
      Info.sContainer = Msf.Container ();
      Info.sIcon      = Msf.Application_Icon ();
      Info.sLogo      = Msf.Application_Logo ();
      Info.bSigned    = Msf.IsSignatureValid ();

      if (Info.bSigned)
      {
         Info.bTrusted     = Msf.IsChainTrusted ();
         Info.bExpired     = Msf.IsChainExpired ();
         Info.sCompany     = Msf.Organization ();
         Info.sFingerprint = Msf.Fingerprint ();
         Info.sSuccessor   = Msf.Successor ();
      }

      if (Info.sName.empty ())
         Info.sName = Name_From_Url (sUrl);

      return Info;
   }

   json Info_Write (const INFO& Info)
   {
      return
      {
         { "sUrl",         Info.sUrl         },
         { "sName",        Info.sName        },
         { "sCompany",     Info.sCompany     },
         { "sFingerprint", Info.sFingerprint },
         { "sContainer",   Info.sContainer   },
         { "sSuccessor",   Info.sSuccessor   },
         { "sImage",       Info.sImage       },
         { "bSigned",      Info.bSigned      },
         { "bTrusted",     Info.bTrusted     },
         { "bExpired",     Info.bExpired     },
      };
   }

   INFO Info_Read (const json& jInfo)
   {
      INFO Info;

      Info.sUrl         = Text (jInfo, "sUrl");
      Info.sName        = Text (jInfo, "sName");
      Info.sCompany     = Text (jInfo, "sCompany");
      Info.sFingerprint = Text (jInfo, "sFingerprint");
      Info.sContainer   = Text (jInfo, "sContainer");
      Info.sSuccessor   = Text (jInfo, "sSuccessor");
      Info.sImage       = Text (jInfo, "sImage");
      Info.bSigned      = Flag (jInfo, "bSigned");
      Info.bTrusted     = Flag (jInfo, "bTrusted");
      Info.bExpired     = Flag (jInfo, "bExpired");

      return Info;
   }

   // Who it is from. A name nobody vouches for is never given bare.
   std::string Company (const INFO& Info)
   {
      std::string sResult = "Not signed";

      if (Info.bSigned  &&  Info.sCompany.empty ())
         sResult = "Signed, with no company named";
      else if (Info.bSigned)
         sResult = Info.bTrusted ? Info.sCompany : Info.sCompany + " (not verified)";

      return sResult;
   }

   // What the user has set for a fabric is found again by its owner and its
   // container, or by its URL when it is not signed. The persona is left out:
   // it is how the user looks to others, and these are the user's own.
   std::string Key (const INFO& Info)
   {
      return Hash (Info.bSigned ? Info.sFingerprint + "\n" + Info.sContainer : Url_Bare (Info.sUrl));
   }

   json Look (const INFO& Info)
   {
      return
      {
         { "sUrl",        Info.sUrl                                   },
         { "sName",       Info.sName                                  },
         { "sCompany",    Company (Info)                              },
         { "sImage",      Info.sImage                                 },
         { "sImage_Logo", Info.sImage_Logo                            },
         { "rgbColor",    Color_Text (Color_From_Name (Info.sName))   },
      };
   }

   // ------------------------------------------------------------------------
   // Controls
   // ------------------------------------------------------------------------

   json Note (const std::string& sLabel)
   {
      return { { "sKind", "note" }, { "sLabel", sLabel } };
   }

   json Field (const std::string& sLabel, const std::string& sText)
   {
      return { { "sKind", "field" }, { "sLabel", sLabel }, { "sText", sText } };
   }

   json Button (const std::string& sLabel, const std::string& sAct, const std::string& sIcon = "")
   {
      return { { "sKind", "button" }, { "sLabel", sLabel }, { "sAct", sAct }, { "sIcon", sIcon } };
   }

   json Switch (const std::string& sId, const std::string& sLabel)
   {
      return { { "sKind", "switch" }, { "sId", sId }, { "sLabel", sLabel } };
   }

   json Slider (const std::string& sId, const std::string& sLabel, double dMin, double dMax, double dStep, int nDecimal)
   {
      return { { "sKind", "slider" }, { "sId", sId }, { "sLabel", sLabel }, { "fMin", dMin }, { "fMax", dMax }, { "fStep", dStep }, { "nDecimal", nDecimal } };
   }

   // From a tenth to ten times, evenly by how many times.
   json Slider_Times (const std::string& sId, const std::string& sLabel)
   {
      json jResult = Slider (sId, sLabel, -1.0, 1.0, 0.01, 2);

      jResult["bLog"]  = true;
      jResult["sUnit"] = "x";

      return jResult;
   }

   json Choice (const std::string& sId, const std::string& sLabel, const std::vector<std::pair<std::string, std::string>>& aOption)
   {
      json jOption = json::array ();

      for (const auto& Option : aOption)
         jOption.push_back (json::object ({ { "sId", Option.first }, { "sLabel", Option.second } }));

      return { { "sKind", "choice" }, { "sId", sId }, { "sLabel", sLabel }, { "Option", jOption } };
   }

   json Typed (const std::string& sId, const std::string& sLabel, const std::string& sPlaceholder)
   {
      return { { "sKind", "text" }, { "sId", sId }, { "sLabel", sLabel }, { "sPlaceholder", sPlaceholder } };
   }

   json Keys (const std::string& sLabel, const std::vector<std::string>& asKey)
   {
      return { { "sKind", "keys" }, { "sLabel", sLabel }, { "Key", asKey } };
   }

   json Page (const std::string& sIcon, const std::string& sTitle, const std::string& sNote, const std::vector<json>& aControl)
   {
      json jControl = json::array ();

      for (const json& jOne : aControl)
         jControl.push_back (jOne);

      return { { "sIcon", sIcon }, { "sTitle", sTitle }, { "sNote", sNote }, { "Control", jControl } };
   }

   json Window (const std::string& sTitle, const std::vector<json>& aPage)
   {
      json jPage = json::array ();

      for (const json& jOne : aPage)
         jPage.push_back (jOne);

      return { { "sTitle", sTitle }, { "Page", jPage } };
   }

   // ------------------------------------------------------------------------
   // Time
   // ------------------------------------------------------------------------

   // Minutes east of UTC here, on that date. What the system cannot say for a
   // date far from now is what it is today.
   int16_t Zone (int64_t ut)
   {
      std::time_t tNow    = static_cast<std::time_t> (ut / 1000);
      std::tm     tmLocal = {};
      bool        bOk     = false;

#if defined(_WIN32)
      bOk = (ut >= 0  &&  localtime_s (&tmLocal, &tNow) == 0);

      if (!bOk)
      {
         tNow = std::time (nullptr);
         bOk  = (localtime_s (&tmLocal, &tNow) == 0);
      }

      std::time_t tLocal = _mkgmtime (&tmLocal);
#else
      bOk = (localtime_r (&tNow, &tmLocal) != nullptr);

      std::time_t tLocal = timegm (&tmLocal);
#endif

      return bOk ? static_cast<int16_t> ((tLocal - tNow) / 60) : int16_t (0);
   }

   std::string Time_Local (int64_t tt)
   {
      int64_t           ut  = ECLIPS3::Ut_From_Tt (tt);
      ECLIPS3::CIVILTIME cvt = ECLIPS3::Cvt_From_Ut (ut, Zone (ut));

      char szText[64];
      std::snprintf (szText, sizeof (szText), "%04d-%02d-%02d %02d:%02d:%02d", static_cast<int> (cvt.nYear), cvt.bMonth, cvt.bDay, cvt.bHour, cvt.bMinute, cvt.bSecond);

      return szText;
   }

   std::string Time_Utc (int64_t tt)
   {
      std::string sResult = SNEEZE::VIEWPORT::Time_Format (tt);
      size_t      nPos    = sResult.find ('T');

      if (nPos != std::string::npos)
         sResult[nPos] = ' ';

      Ends_Cut (sResult, "z");

      return sResult;
   }

   std::string Time_Mtc (int64_t tt)
   {
      std::string sResult = ECLIPS3::Text_From_Mt (ECLIPS3::Mt_From_Tt (tt));

      return sResult.substr (0, sResult.rfind ('.'));
   }
}

/*******************************************************************************************************************************
**                                                      Class: TABHUD::Impl                                                   **
*******************************************************************************************************************************/

class TABHUD::Impl : public SNEEZE::IHUD
{
public:
   Impl (ITABHUD* pTab, SNEEZE::ENGINE* pEngine) :
      m_pTab         (pTab),
      m_pEngine      (pEngine),
      m_pHud         (new SNEEZE::HUD (pEngine, this)),
      m_pContext     (nullptr),
      m_eSession     (SNEEZE::CONTEXT::kSESSION_PERSISTENT),
      m_bChanged     (true),
      m_pContainer   (nullptr),
      m_bLocal       (false),
      m_bLoaded      (false),
      m_bFailed      (false),
      m_bArrival     (false),
      m_afView       {},
      m_bView        (false),
      m_bView_Dirty  (false),
      m_bQuick       (false),
      m_bReload      (false)
   {
      m_pHud->Content ("window.browser", Window_Browser ());
      m_pHud->Content ("window.help",    Window_Help    ());
   }

   ~Impl ()
   {
      Fetch_Close_All ();

      delete m_pHud;
   }

   // Compositor thread.
   void OnHudEvent () override
   {
      m_pTab->TabHud_Wake ();
   }

   // ---------------------------------------------------------------------------
   // Storage
   // ---------------------------------------------------------------------------

   bool IsPrivate () const
   {
      return m_eSession == SNEEZE::CONTEXT::kSESSION_TRANSITORY;
   }

   // An incognito tab sees what was saved before it, and what it saves itself
   // is gone when the browser exits.
   json Saved (const std::string& sPath) const
   {
      APP* pApp     = APPNATIVE::GetInstance ();
      bool bSession = IsPrivate ()  &&  pApp->Storage_Has (SNEEZE::kSILO_SCOPE_TEMPORARY_USER, sPath);

      return pApp->Storage_Get (bSession ? SNEEZE::kSILO_SCOPE_TEMPORARY_USER : SNEEZE::kSILO_SCOPE_PERMANENT_USER, sPath, json::object ());
   }

   void Save (const std::string& sPath, const json& jValue) const
   {
      APPNATIVE::GetInstance ()->Storage_Set (IsPrivate () ? SNEEZE::kSILO_SCOPE_TEMPORARY_USER : SNEEZE::kSILO_SCOPE_PERMANENT_USER, sPath, jValue);
   }

   // What the user chose for the browser itself is saved the same from any tab.
   static std::string Setting (const char* szPath, const std::string& sDefault)
   {
      return APPNATIVE::GetInstance ()->Storage_Get (SNEEZE::kSILO_SCOPE_PERMANENT_USER, szPath, sDefault).get<std::string> ();
   }

   static void Setting (const char* szPath, const std::string& sValue, bool bKeep)
   {
      if (bKeep)
         APPNATIVE::GetInstance ()->Storage_Set (SNEEZE::kSILO_SCOPE_PERMANENT_USER, szPath, sValue);
      else
         APPNATIVE::GetInstance ()->Storage_Remove (SNEEZE::kSILO_SCOPE_PERMANENT_USER, szPath);
   }

   // ---------------------------------------------------------------------------
   // Values shown by controls
   // ---------------------------------------------------------------------------

   // Gives the HUD a value unless it is the one it has, so nothing the user is
   // dragging is pulled back.
   void Value (const std::string& sId, const json& jValue)
   {
      bool bSame = m_jValue.contains (sId);

      if (bSame  &&  jValue.is_number ()  &&  m_jValue[sId].is_number ())
      {
         float fOld = m_jValue[sId].get<float> ();
         float fNew = jValue.get<float> ();

         bSame = std::abs (fOld - fNew) <= SAME_SHARE * (std::max) (std::abs (fOld), std::abs (fNew));
      }
      else if (bSame)
         bSame = (m_jValue[sId] == jValue);

      if (!bSame)
      {
         m_jValue[sId]      = jValue;
         m_jValue_New[sId]  = jValue;
      }
   }

   void Value_Send ()
   {
      if (!m_jValue_New.empty ())
         m_pHud->Content ("value", m_jValue_New);

      m_jValue_New = json::object ();
   }

   void Setting_Show ()
   {
      Value ("browser.home",      Setting (s_szPath_Home, PRODUCT_HOME_URL));
      Value ("browser.directory", Setting (s_szPath_List, ""));
   }

   // ---------------------------------------------------------------------------
   // Windows
   // ---------------------------------------------------------------------------

   static json Window_Browser ()
   {
      json jSample = Button ("Send a sample notification", "banner", "info");
      jSample["bSample"] = true;

      std::vector<std::pair<std::string, std::string>> aShow = { { "always", "Always" }, { "menu", "With the main menu" } };

      return Window (PRODUCT_NAME " settings",
      {
         Page ("view", "HUD", "Size, arrangement, and whether it is shown",
         {
            Switch ("browser.hud", "Show the HUD"),
            Button ("Adjust its size and edges", "adjust", "full"),
            Choice ("hud.taskbar", "Taskbar", { { "nub", "Opens from a tab" }, { "column", "Always out" } }),
            Choice ("hud.dialog", "Windows with several pages", { { "auto", "Automatic" }, { "tabs", "Tabs" }, { "tiles", "Tiles" }, { "list", "List" } }),
            Button ("Reset the HUD", "reset", "reload"),
            Switch ("hud.sample", "Show made-up content"),
            jSample,
         }),
         Page ("layers", "What shows", "What is always there, and what waits for the main menu",
         {
            Choice ("hud.show.search",  "Search",     aShow),
            Choice ("hud.show.quick",   "Quick menu", aShow),
            Choice ("hud.show.knob",    "Drawer",     aShow),
            Choice ("hud.show.taskbar", "Taskbar",    aShow),
            Switch ("hud.show.notices", "Notifications while the main menu is closed"),
         }),
         Page ("palette", "Skins", "How the HUD looks",
         {
            json::object ({ { "sKind", "skins" } }),
         }),
         Page ("speed", "Movement", "How fast you travel",
         {
            Slider_Times ("move.speed", "Speed"),
            Button ("How to move", "open:help", "help"),
         }),
         Page ("globe", "Home page", "Where a new tab starts",
         {
            Typed  ("browser.home", "Home page", "The URL a new tab opens"),
            Button ("Use where this tab is", "host:browser.home.here", "check"),
         }),
         Page ("browser", "Overlays", "Where overlays are found",
         {
            Typed ("browser.directory", "Directory", "The URL of a list of overlays"),
            Note  ("The list is what you choose from when you add an overlay in the drawer. An overlay can always be added by its own URL."),
         }),
         Page ("info", "About", "Which version this is",
         {
            Field (PRODUCT_NAME, std::string ("Version ") + RUBIDIUM_VERSION),
         }),
      });
   }

   static json Window_Help ()
   {
      return Window ("Getting around",
      {
         Page ("keyboard", "Keyboard and mouse", "",
         {
            Keys ("Travel",                               { "W", "A", "S", "D" }),
            Keys ("Down and up",                          { "Q", "E" }),
            Keys ("Travel fast",                          { "Shift" }),
            Keys ("Look around",                          { "Drag" }),
            Keys ("Turn your head",                       { "Arrow keys" }),
            Keys ("Travel toward the pointer, and back",  { "Wheel" }),
            Keys ("Zoom",                                 { "Ctrl", "Wheel" }),
            Keys ("Zoom in and out",                      { "Ctrl", "+", "-" }),
            Keys ("Zoom to life size",                    { "Ctrl", "*" }),
            Keys ("Speed up and slow down",               { "+", "-" }),
            Keys ("Normal speed",                         { "/" }),
            Keys ("Open and close the menu",              { "Ctrl", "M" }),
            Keys ("Go to a URL",                          { "Ctrl", "L" }),
            Keys ("Reload",                               { "F5" }),
            Keys ("Inspector",                            { "F12" }),
            Button ("Movement settings", "open:browser/3", "settings"),
         }),
      });
   }

   json Window_Profile () const
   {
      SNEEZE::persona::PERSONA* pPersona = m_pEngine->Persona ();
      bool                      bIn      = pPersona->IsLoggedIn ();

      json jPerson =
      {
         { "sKind",    "person"                                                                           },
         { "sIcon",    "person"                                                                           },
         { "sLabel",   bIn ? pPersona->Name () : std::string ("Local user")                               },
         { "sNote",    bIn ? std::string ("Signed in") : std::string ("Not signed in. Known only here.")  },
         { "rgbColor", "5A6472"                                                                           },
         { "Button",   json::array ()                                                                     },
      };

      return Window ("Profile", { Page ("person", "Profile", "", { jPerson }) });
   }

   // The settings of the fabric the tab is on, for one that has none of its own.
   json Window_Settings () const
   {
      static const std::pair<double, const char*> s_aStop[] =
      {
         { 1.0, "1 second" }, { 60.0, "1 minute" }, { 3600.0, "1 hour" }, { 86400.0, "1 day" }, { 604800.0, "1 week" }, { 2592000.0, "1 month" }, { 31536000.0, "1 year" },
      };

      json jTime  = { { "sKind", "slider" }, { "sId", "view.time" }, { "sLabel", "Time" }, { "sUnit", "x" }, { "sLess", "Backward" }, { "sMore", "Forward" } };
      json jStop  = json::array ();
      int  nCount = static_cast<int> (sizeof (s_aStop) / sizeof (s_aStop[0]));

      for (int n = nCount - 1; n >= 0; n--)
         jStop.push_back (json::object ({ { "fValue", -s_aStop[n].first }, { "sLabel", std::string ("Back ") + s_aStop[n].second + " a second" } }));

      jStop.push_back (json::object ({ { "fValue", 0.0 }, { "sLabel", "Frozen" } }));

      for (int n = 0; n < nCount; n++)
         jStop.push_back (json::object ({ { "fValue", s_aStop[n].first }, { "sLabel", n == 0 ? std::string ("Real time") : std::string (s_aStop[n].second) + " a second" } }));

      jTime["Stop"] = jStop;

      json jAmbient = Slider ("view.ambient", "Ambient light", SNEEZE::VIEWPORT::AMBIENT_MIN, SNEEZE::VIEWPORT::AMBIENT_MAX, 0.01, 0);
      json jTrail   = Slider ("view.trail", "Orbit trails", SNEEZE::VIEWPORT::TRAIL_LENGTH_MIN, SNEEZE::VIEWPORT::TRAIL_LENGTH_MAX, 0.01, 0);

      for (json* pControl : { &jAmbient, &jTrail })
      {
         (*pControl)["fShow"] = 100.0;
         (*pControl)["sUnit"] = "%";
      }

      std::string sKept = "What you change here is kept for " + m_Primary.sName + ".";

      if (m_bFailed)
         sKept = "Nothing is kept here, since the fabric could not be loaded.";
      else if (IsPrivate ())
         sKept = "What you change here is kept for " + m_Primary.sName + " until the browser closes.";

      return Window ("Settings for " + m_Primary.sName,
      {
         Page ("view", "View", "",
         {
            Slider_Times ("view.zoom", "Zoom"),
            jAmbient,
            Slider ("view.spread", "Spread between planets", 0.1, 1.0, 0.05, 2),
            jTime,
            jTrail,
            Note (sKept),
            Button ("Reset these settings", "host:view.reset", "reload"),
            Button (PRODUCT_NAME " settings", "open:browser", "browser"),
         }),
      });
   }

   // The same for every fabric.
   json Window_Details (const INFO& Info, bool bPrimary) const
   {
      std::string sSignature = "There is none, so nothing says who it is from";
      std::string sSecure    = "Not secure. What is sent can be read and changed on the way";
      std::string sStored    = "Nothing";
      std::string sLower     = UTILS::ToLowerEx (Info.sUrl.substr (0, 8));

      if (Info.bSigned  &&  Info.bTrusted)
         sSignature = Info.bExpired ? "It checks out, but the certificate has expired" : "It checks out";
      else if (Info.bSigned)
         sSignature = Info.bExpired ? "It matches, but the certificate has expired" : "It matches, but nobody this browser trusts vouches for the company";

      if (sLower == "https://")
         sSecure = "Secure";
      else if (sLower.compare (0, 5, "file:") == 0)
         sSecure = "None. It is on this computer";

      std::vector<json> aControl =
      {
         Field ("Name",       Info.sName),
         Field ("Company",    Company (Info)),
         Field ("Signature",  sSignature),
         Field ("URL",        Info.sUrl),
         Field ("Connection", sSecure),
      };

      if (bPrimary  &&  m_pContainer)
      {
         size_t nSize = Store_Size ();

         if (nSize > 0)
            sStored = Size_Text (nSize);

         aControl.push_back (Field ("Stored on this computer", sStored));

         if (nSize > 0)
            aControl.push_back (Button ("Clear what it has stored", "host:details.clear", "delete"));
      }

      aControl.push_back (Field ("What you have allowed", "Nothing"));

      if (bPrimary  &&  !m_bFailed)
         aControl.push_back (Button ("Reset its settings", "host:view.reset", "reload"));

      return Window ("About " + Info.sName, { Page ("info", "Details", "", aControl) });
   }

   // What the primary's container has stored. Its organization's is shared with
   // the company's other fabrics, and is not counted or cleared here.
   size_t Store_Size () const
   {
      SNEEZE::SILO* pSilo   = m_pContainer->Silo ();
      size_t        nResult = 0;

      if (pSilo)
      {
         pSilo->Attach ();

         for (SNEEZE::eSILO_SCOPE eScope : { SNEEZE::kSILO_SCOPE_PERMANENT_CONTAINER, SNEEZE::kSILO_SCOPE_TEMPORARY_CONTAINER })
         {
            if (!pSilo->Get (eScope, "").empty ())
               nResult += pSilo->Json (eScope).size ();
         }

         pSilo->Detach ();
      }

      return nResult;
   }

   void Store_Clear ()
   {
      SNEEZE::SILO* pSilo = m_pContainer ? m_pContainer->Silo () : nullptr;

      if (pSilo)
      {
         pSilo->Attach ();

         for (SNEEZE::eSILO_SCOPE eScope : { SNEEZE::kSILO_SCOPE_PERMANENT_CONTAINER, SNEEZE::kSILO_SCOPE_TEMPORARY_CONTAINER })
            pSilo->Set (eScope, "", json::object ());

         pSilo->Detach ();
      }
   }

   // ---------------------------------------------------------------------------
   // Fetching
   // ---------------------------------------------------------------------------

   // Through the primary's own cache. Until there is a primary there is none.
   bool Fetch (FETCH::eKIND eKind, const std::string& sUrl, const std::string& sFor)
   {
      SNEEZE::CACHE* pCache  = m_pContainer ? m_pContainer->Cache () : nullptr;
      bool           bResult = (pCache != nullptr);

      if (bResult)
      {
         FETCH* pFetch = new FETCH (m_pTab, eKind, sFor);

         m_apFetch.push_back (pFetch);

         if (!(pFetch->m_pFile = pCache->File_Open (sUrl, "", SNEEZE::REQUEST (), pFetch, m_bLocal)))
            pFetch->m_bDone = true;
      }

      return bResult;
   }

   void Fetch_Close_All ()
   {
      for (FETCH* pFetch : m_apFetch)
      {
         pFetch->Close ();
         delete pFetch;
      }

      m_apFetch.clear ();
   }

   void Fetch_Take ()
   {
      std::vector<FETCH*> apDone;

      for (FETCH* pFetch : m_apFetch)
      {
         if (pFetch->m_bDone)
            apDone.push_back (pFetch);
      }

      for (FETCH* pFetch : apDone)
      {
         m_apFetch.erase (std::find (m_apFetch.begin (), m_apFetch.end (), pFetch));

         pFetch->Close ();
         Fetch_Done (*pFetch);

         delete pFetch;
      }
   }

   void Fetch_Done (const FETCH& Fetch)
   {
      INFO        Info;
      std::string sImage;

      switch (Fetch.m_eKind)
      {
         case FETCH::kKIND_LOGO_PRIMARY:
            sImage = Icon_Save (Fetch.m_aData, LOGO_SHAPE_MAX);

            if (!sImage.empty ()  &&  sImage != m_Primary.sImage_Logo)
            {
               m_Primary.sImage_Logo = sImage;
               Site_Save ();
               Primary_Show ();
            }
            break;

         case FETCH::kKIND_ICON_PRIMARY:
         case FETCH::kKIND_ICON_OVERLAY:
         case FETCH::kKIND_ICON_FOUND:
            sImage = Icon_Save (Fetch.m_aData, 0);

            if (sImage.empty ())
            {
               // The first letter of the name stands for it.
            }
            else if (Fetch.m_eKind == FETCH::kKIND_ICON_PRIMARY)
            {
               if (sImage != m_Primary.sImage)
               {
                  m_Primary.sImage = sImage;
                  Site_Save ();
                  Primary_Show ();
                  History_Show ();
               }
            }
            else if (Fetch.m_eKind == FETCH::kKIND_ICON_FOUND)
            {
               if (Fetch.m_sFor == m_sFind)
               {
                  m_Found.sImage = sImage;
                  Found_Show ("");
               }
            }
            else
               Overlay_Icon (Fetch.m_sFor, sImage);
            break;

         case FETCH::kKIND_OVERLAY:
            if (Fetch.m_bOk  &&  Msf_Read (Fetch, Info))
               Overlay_Check (Info);
            else
               m_mapCheck[Fetch.m_sFor].sNote = "could not be reached.";

            Overlay_Show ();
            break;

         case FETCH::kKIND_FOUND:
            if (Fetch.m_sFor == m_sFind)
            {
               bool bFound = Fetch.m_bOk  &&  Msf_Read (Fetch, Info);

               if (bFound)
                  m_Found = Info;

               Found_Show (bFound ? "" : Fetch.m_bOk ? "What is there is not a fabric." : "Nothing answers at that URL.");

               if (bFound  &&  !Info.sIcon.empty ())
                  this->Fetch (FETCH::kKIND_ICON_FOUND, Info.sIcon, m_sFind);
            }
            break;

         case FETCH::kKIND_DIRECTORY:
            Directory_Show (Fetch);
            break;
      }
   }

   bool Msf_Read (const FETCH& Fetch, INFO& Info) const
   {
      SNEEZE::MSF Msf (m_pEngine);
      bool        bResult = Msf.Parse (std::string (Fetch.m_aData.begin (), Fetch.m_aData.end ()), Fetch.m_sFor)  &&  Msf.Payload ().is_object ();

      if (bResult)
      {
         Msf.Signature_Verify ();
         Msf.Chain_Verify ();

         Info = Info_Read (Msf, Fetch.m_sFor);
      }

      return bResult;
   }

   // Named by what it holds, so a changed icon is a new file and is never hidden
   // by one already drawn. Empty when it is not an image the HUD can show, or is
   // more than so many times as wide as it is high (0 for any shape).
   std::string Icon_Save (const std::vector<uint8_t>& aData, int nShapeMax) const
   {
      std::string          sResult;
      std::vector<uint8_t> aPixel;
      int                  nWidth  = 0;
      int                  nHeight = 0;

      if (!aData.empty ()  &&  SNEEZE::IMAGE::Decode (aData, nWidth, nHeight, aPixel)  &&  nWidth > 0  &&  nHeight > 0  &&  nWidth <= IMAGE_SIZE_MAX  &&  nHeight <= IMAGE_SIZE_MAX  &&  (nShapeMax == 0  ||  nWidth <= nHeight * nShapeMax))
      {
         std::error_code       ec;
         std::filesystem::path pathFolder = std::filesystem::path (IsPrivate () ? m_pEngine->Path_Session () : APPNATIVE::GetInstance ()->sHomePath ()) / "Browser" / "Icons";
         std::filesystem::path pathFile   = pathFolder / Hash (std::string (aData.begin (), aData.end ()));

         std::filesystem::create_directories (pathFolder, ec);

         if (!std::filesystem::exists (pathFile, ec))
         {
            std::ofstream file (pathFile, std::ios::binary);

            file.write (reinterpret_cast<const char*> (aData.data ()), static_cast<std::streamsize> (aData.size ()));
         }

         if (std::filesystem::file_size (pathFile, ec) == aData.size ()  &&  !ec)
            sResult = pathFile.generic_u8string ();
      }

      return sResult;
   }

   // ---------------------------------------------------------------------------
   // Where the user has been
   // ---------------------------------------------------------------------------

   // What each URL turned out to be, kept for the history.
   json Site () const
   {
      APP* pApp  = APPNATIVE::GetInstance ();
      json jSite = pApp->Storage_Get (SNEEZE::kSILO_SCOPE_PERMANENT_USER, s_szPath_Site, json::object ());

      if (IsPrivate ())
         jSite.update (pApp->Storage_Get (SNEEZE::kSILO_SCOPE_TEMPORARY_USER, s_szPath_Site, json::object ()));

      return jSite;
   }

   // What was there the last time. An image that is gone is not named, since a
   // logo stands for the name as well.
   void Site_Read (const json& jSite, INFO& Info) const
   {
      std::string sHash = Hash (Info.sUrl);

      if (jSite.contains (sHash))
      {
         std::error_code ec;

         Info.sName       = Text (jSite[sHash], "sName");
         Info.sImage      = Text (jSite[sHash], "sImage");
         Info.sImage_Logo = Text (jSite[sHash], "sImage_Logo");

         if (!std::filesystem::exists (std::filesystem::u8path (Info.sImage), ec))
            Info.sImage.clear ();

         if (!std::filesystem::exists (std::filesystem::u8path (Info.sImage_Logo), ec))
            Info.sImage_Logo.clear ();
      }

      if (Info.sName.empty ())
         Info.sName = Name_From_Url (Info.sUrl);
   }

   void Site_Save ()
   {
      APP*                pApp   = APPNATIVE::GetInstance ();
      SNEEZE::eSILO_SCOPE eScope = IsPrivate () ? SNEEZE::kSILO_SCOPE_TEMPORARY_USER : SNEEZE::kSILO_SCOPE_PERMANENT_USER;
      std::string         sHash  = Hash (m_sUrl);
      json                jSite  = pApp->Storage_Get (eScope, s_szPath_Site, json::object ());

      if (jSite.size () >= SITE_MAX)
      {
         json jKept = json::object ();

         for (const std::string& sUrl : pApp->UrlHistory (m_eSession))
         {
            if (jSite.contains (Hash (sUrl)))
               jKept[Hash (sUrl)] = jSite[Hash (sUrl)];
         }

         pApp->Storage_Set (eScope, s_szPath_Site, jKept);
      }

      pApp->Storage_Set (eScope, std::string (s_szPath_Site) + "." + sHash, json::object ({ { "sName", m_Primary.sName }, { "sImage", m_Primary.sImage }, { "sImage_Logo", m_Primary.sImage_Logo } }));
   }

   void History_Show ()
   {
      json jSite    = Site ();
      json jHistory = json::array ();

      for (const std::string& sUrl : APPNATIVE::GetInstance ()->UrlHistory (m_eSession))
      {
         INFO Info;

         Info.sUrl = sUrl;
         Site_Read (jSite, Info);

         jHistory.push_back (Look (Info));
      }

      m_pHud->Content ("drawer", json::object ({ { "History", jHistory } }));
   }

   void Forget (const std::string& sUrl)
   {
      APP* pApp = APPNATIVE::GetInstance ();

      pApp->UrlHistory_Remove (sUrl);

      for (SNEEZE::eSILO_SCOPE eScope : { SNEEZE::kSILO_SCOPE_PERMANENT_USER, SNEEZE::kSILO_SCOPE_TEMPORARY_USER })
         pApp->Storage_Remove (eScope, std::string (s_szPath_Site) + "." + Hash (sUrl));

      History_Show ();
   }

   // ---------------------------------------------------------------------------
   // The fabric the tab is on
   // ---------------------------------------------------------------------------

   void Primary_Show ()
   {
      json jPrimary = Look (m_Primary);

      jPrimary["bVerified"] = m_Primary.bSigned  &&  m_Primary.bTrusted;
      jPrimary["bSet"]      = !m_sKey.empty ();

      if (m_bFailed)
         jPrimary["sCompany"] = "Could not be loaded";
      else if (!m_bLoaded)
         jPrimary["sCompany"] = "Loading";

      m_pHud->Content ("drawer", json::object ({ { "Primary", jPrimary } }));

      m_bChanged = true;
   }

   // Network thread. Nothing of the fabric is shown until this returns.
   void Primary_Opened (SNEEZE::FABRIC* pFabric, const std::string& sUrl, SNEEZE::USER_DEFAULT& User)
   {
      ARRIVAL Arrival;

      Arrival.Info.sUrl = sUrl;
      Arrival.jView     = json::object ();

      if (pFabric)
      {
         Arrival.Info       = Info_Read (*pFabric->Msf (), sUrl);
         Arrival.pContainer = pFabric->Container ();
         Arrival.bLocal     = pFabric->IsLocal ();
         Arrival.sKey       = Key (Arrival.Info);
         Arrival.jView      = Saved (s_szPath_View + Arrival.sKey);
      }

      for (const VIEW_ITEM& Item : s_aView)
      {
         if (Arrival.jView.contains (Item.szKey)  &&  Arrival.jView[Item.szKey].is_number ())
         {
            User.*Item.pFlag  = true;
            User.*Item.pValue = Arrival.jView[Item.szKey].get<float> ();
         }
      }

      {
         std::lock_guard<std::mutex> guard (m_mxArrival);

         m_Arrival  = Arrival;
         m_bArrival = true;
      }

      m_pTab->TabHud_Wake ();
   }

   void Arrival_Take ()
   {
      ARRIVAL Arrival;
      bool    bArrival = false;

      {
         std::lock_guard<std::mutex> guard (m_mxArrival);

         std::swap (bArrival, m_bArrival);

         if (bArrival)
            Arrival = m_Arrival;
      }

      if (bArrival)
      {
         m_bLoaded    = (Arrival.pContainer != nullptr);
         m_bFailed    = !m_bLoaded;
         m_pContainer = Arrival.pContainer;
         m_bLocal     = Arrival.bLocal;
         m_sKey       = Arrival.sKey;
         m_jView      = Arrival.jView;

         Compass_Apply ();

         if (m_bLoaded)
         {
            std::string sImage      = m_Primary.sImage;
            std::string sImage_Logo = m_Primary.sImage_Logo;

            m_Primary = Arrival.Info;

            // The icon and the logo it had last time, until these come.
            if (!m_Primary.sIcon.empty ())
            {
               m_Primary.sImage = sImage;
               Fetch (FETCH::kKIND_ICON_PRIMARY, m_Primary.sIcon, m_sUrl);
            }

            if (!m_Primary.sLogo.empty ())
            {
               m_Primary.sImage_Logo = sImage_Logo;
               Fetch (FETCH::kKIND_LOGO_PRIMARY, m_Primary.sLogo, m_sUrl);
            }

            Site_Save ();
            History_Show ();
            Overlay_Load ();

            for (const OVERLAY& Overlay : m_aOverlay)
               Fetch (FETCH::kKIND_OVERLAY, Overlay.Info.sUrl, Overlay.Info.sUrl);
         }

         Primary_Show ();
         Overlay_Show ();

         m_pHud->Content ("window.settings", Window_Settings ());
      }
   }

   // ---------------------------------------------------------------------------
   // View settings
   // ---------------------------------------------------------------------------

   // Whatever changes them once the fabric is up is the user: a slider, a key,
   // or the wheel.
   void View_Update ()
   {
      SNEEZE::VIEWPORT* pViewport = m_pContext->Viewport ();

      if (pViewport->IsPrimaryResolved ())
      {
         auto tpNow = std::chrono::steady_clock::now ();

         for (int n = 0; n < VIEW_COUNT; n++)
         {
            float fValue = (pViewport->*s_aView[n].pGet) ();

            if (m_bView  &&  fValue != m_afView[n])
            {
               m_jView[s_aView[n].szKey] = fValue;
               m_bView_Dirty             = true;
               m_tpView                  = tpNow;
            }

            m_afView[n] = fValue;

            Value (s_aView[n].szId, fValue);
         }

         m_bView = true;

         if (m_bView_Dirty  &&  tpNow - m_tpView >= VIEW_SAVE_DELAY)
            View_Save ();
      }
   }

   void View_Save ()
   {
      if (m_bView_Dirty  &&  m_bLoaded)
         Save (s_szPath_View + m_sKey, m_jView);

      m_bView_Dirty = false;
   }

   void View_Reset ()
   {
      m_jView       = json::object ();
      m_bView_Dirty = true;
      View_Save ();
      Compass_Apply ();

      if (m_pContext->Viewport ()->IsPrimaryResolved ())
         m_pContext->Scene ()->Presentation_Reset ();

      // What the reset gives is not the user's.
      m_bView = false;
   }

   // This tab's, and kept for the fabric it is on. Off until the user wants it there.
   void Compass_Apply ()
   {
      m_pContext->Viewport ()->Compass (m_jView.contains (s_szKey_Compass)  &&  m_jView[s_szKey_Compass] == true);
   }

   // ---------------------------------------------------------------------------
   // Overlays. Nothing loads them yet: this is which there are and which are on.
   // ---------------------------------------------------------------------------

   // Read again before each change, since other tabs change them too.
   void Overlay_Load ()
   {
      json                          jGlobal = Saved (s_szPath_Global);
      json                          jSet    = m_sKey.empty () ? json::object () : Saved (s_szPath_Primary + m_sKey);
      std::map<std::string, size_t> mapOrder;

      m_aOverlay.clear ();

      for (const json* pList : { &jGlobal, &jSet })
      {
         if (pList->contains ("Entry"))
         {
            for (const json& jEntry : (*pList)["Entry"])
            {
               OVERLAY Overlay;

               Overlay.Info    = Info_Read (jEntry);
               Overlay.bGlobal = (pList == &jGlobal);

               if (!Overlay.Info.sUrl.empty ()  &&  !Overlay_Find (Overlay.Info.sUrl))
                  m_aOverlay.push_back (Overlay);
            }
         }
      }

      if (jSet.contains ("Order"))
      {
         for (const json& jUrl : jSet["Order"])
         {
            if (jUrl.is_string ())
               mapOrder.emplace (jUrl.get<std::string> (), mapOrder.size ());
         }
      }

      // One that is in no order yet goes after those that are.
      auto Place = [&] (const OVERLAY& Overlay)
      {
         auto it = mapOrder.find (Overlay.Info.sUrl);

         return (it == mapOrder.end ()) ? mapOrder.size () : it->second;
      };

      std::stable_sort (m_aOverlay.begin (), m_aOverlay.end (), [&] (const OVERLAY& A, const OVERLAY& B) { return Place (A) < Place (B); });
   }

   void Overlay_Save ()
   {
      json jGlobal = json::array ();
      json jEntry  = json::array ();
      json jOrder  = json::array ();

      for (const OVERLAY& Overlay : m_aOverlay)
      {
         (Overlay.bGlobal ? jGlobal : jEntry).push_back (Info_Write (Overlay.Info));
         jOrder.push_back (Overlay.Info.sUrl);
      }

      Save (s_szPath_Global, json::object ({ { "Entry", jGlobal } }));

      if (!m_sKey.empty ())
         Save (s_szPath_Primary + m_sKey, json::object ({ { "Entry", jEntry }, { "Order", jOrder } }));
   }

   OVERLAY* Overlay_Find (const std::string& sUrl)
   {
      OVERLAY* pResult = nullptr;

      for (OVERLAY& Overlay : m_aOverlay)
      {
         if (Overlay.Info.sUrl == sUrl)
            pResult = &Overlay;
      }

      return pResult;
   }

   // Which are on belongs to the tab, and to the fabric it is on.
   std::set<std::string>& Overlay_On ()
   {
      return m_mapOn[m_sKey.empty () ? Url_Bare (m_sUrl) : m_sKey];
   }

   void Overlay_Show ()
   {
      json jOverlay = json::array ();

      for (const OVERLAY& Overlay : m_aOverlay)
      {
         json jOne  = Look (Overlay.Info);
         auto it    = m_mapCheck.find (Overlay.Info.sUrl);

         jOne["bGlobal"] = Overlay.bGlobal;
         jOne["bOn"]     = Overlay_On ().count (Overlay.Info.sUrl) > 0;

         if (it != m_mapCheck.end ())
         {
            jOne["bChanged"] = it->second.bChanged;

            if (it->second.bChanged)
               jOne["sCompany_New"] = Company (it->second.Info);

            if (!it->second.sNote.empty ())
               jOne["sNote"] = Overlay.Info.sName + " " + it->second.sNote;
         }

         jOverlay.push_back (jOne);
      }

      m_pHud->Content ("drawer", json::object ({ { "Overlay", jOverlay } }));
   }

   // Whether what is at an overlay's URL is still what the user approved. One
   // that is not is turned off, and only the user can say to trust it.
   void Overlay_Check (const INFO& Info)
   {
      Overlay_Load ();

      OVERLAY* pOverlay = Overlay_Find (Info.sUrl);

      if (pOverlay)
      {
         const INFO& Was     = pOverlay->Info;
         CHECK&      Check   = m_mapCheck[Info.sUrl];
         bool        bSame   = (Was.sContainer == Info.sContainer);
         bool        bOwner  = (Was.bSigned == Info.bSigned  &&  Was.sFingerprint == Info.sFingerprint);
         bool        bNamed  = (Info.bSigned  &&  !Was.sSuccessor.empty ()  &&  Was.sSuccessor == Info.sFingerprint);
         bool        bAgain  = (Was.bSigned  &&  Was.bTrusted  &&  Info.bSigned  &&  Info.bTrusted  &&  !Info.sCompany.empty ()  &&  Was.sCompany == Info.sCompany);

         Check.Info     = Info;
         Check.bChanged = !bSame  ||  !(bOwner  ||  bNamed  ||  bAgain);
         Check.sNote    = (!Check.bChanged  &&  !bOwner  &&  !bNamed) ? "has a new signature, from the same company." : "";

         if (Check.bChanged)
            Overlay_On ().erase (Info.sUrl);
         else
            Overlay_Accept (*pOverlay, Info);
      }
   }

   void Overlay_Accept (OVERLAY& Overlay, const INFO& Info)
   {
      std::string sImage = Info.sIcon.empty () ? std::string () : Overlay.Info.sImage;

      Overlay.Info        = Info;
      Overlay.Info.sImage = sImage;

      Overlay_Save ();

      if (!Info.sIcon.empty ())
         Fetch (FETCH::kKIND_ICON_OVERLAY, Info.sIcon, Info.sUrl);
   }

   void Overlay_Icon (const std::string& sUrl, const std::string& sImage)
   {
      Overlay_Load ();

      OVERLAY* pOverlay = Overlay_Find (sUrl);

      if (pOverlay  &&  pOverlay->Info.sImage != sImage)
      {
         pOverlay->Info.sImage = sImage;
         Overlay_Save ();
      }

      Overlay_Show ();
   }

   void Overlay_Add (bool bGlobal)
   {
      Overlay_Load ();

      OVERLAY Overlay;

      Overlay.Info    = m_Found;
      Overlay.bGlobal = bGlobal  ||  m_sKey.empty ();

      Overlay_Remove (m_Found.sUrl);
      m_aOverlay.push_back (Overlay);
      m_mapCheck[m_Found.sUrl].Info = m_Found;
      Overlay_On ().insert (m_Found.sUrl);

      Overlay_Save ();
   }

   void Overlay_Remove (const std::string& sUrl)
   {
      m_aOverlay.erase (std::remove_if (m_aOverlay.begin (), m_aOverlay.end (), [&] (const OVERLAY& Overlay) { return Overlay.Info.sUrl == sUrl; }), m_aOverlay.end ());
      m_mapCheck.erase (sUrl);
      Overlay_On ().erase (sUrl);
   }

   void Overlay_Event (const std::string& sId, const json& jValue)
   {
      std::string sUrl = jValue.is_string () ? jValue.get<std::string> () : Text (jValue, "sUrl");

      Overlay_Load ();

      OVERLAY* pOverlay = Overlay_Find (sUrl);

      if (sId == "overlay.list")
         Directory_Get ();
      else if (sId == "overlay.find")
         Found_Get (sUrl);
      else if (sId == "overlay.add")
      {
         if (sUrl == m_sFind  &&  !m_Found.sUrl.empty ())
            Overlay_Add (Flag (jValue, "bGlobal"));
      }
      else if (sId == "overlay.order"  &&  jValue.is_array ())
      {
         std::vector<OVERLAY> aOrdered;

         for (const json& jUrl : jValue)
         {
            OVERLAY* pOne = jUrl.is_string () ? Overlay_Find (jUrl.get<std::string> ()) : nullptr;

            if (pOne)
               aOrdered.push_back (*pOne);
         }

         // Another tab can have added one since.
         for (const OVERLAY& Overlay : m_aOverlay)
         {
            if (std::none_of (aOrdered.begin (), aOrdered.end (), [&] (const OVERLAY& One) { return One.Info.sUrl == Overlay.Info.sUrl; }))
               aOrdered.push_back (Overlay);
         }

         m_aOverlay = aOrdered;
         Overlay_Save ();
      }
      else if (!pOverlay)
      {
         // Gone already, from another tab.
      }
      else if (sId == "overlay.toggle")
      {
         if (Overlay_On ().erase (sUrl) == 0)
            Overlay_On ().insert (sUrl);
      }
      else if (sId == "overlay.remove")
      {
         Overlay_Remove (sUrl);
         Overlay_Save ();
      }
      else if (sId == "overlay.global")
      {
         pOverlay->bGlobal = Flag (jValue, "bGlobal")  ||  m_sKey.empty ();
         Overlay_Save ();
      }
      else if (sId == "overlay.trust"  &&  m_mapCheck.count (sUrl) > 0  &&  m_mapCheck[sUrl].bChanged)
      {
         m_mapCheck[sUrl].bChanged = false;
         Overlay_Accept (*pOverlay, m_mapCheck[sUrl].Info);
      }

      Overlay_Show ();
   }

   // ---------------------------------------------------------------------------
   // Finding one to add
   // ---------------------------------------------------------------------------

   // The answer names the URL just as it was asked.
   void Found_Get (const std::string& sUrl)
   {
      m_sFind = sUrl;
      m_Found = INFO ();

      if (!Fetch (FETCH::kKIND_FOUND, sUrl, sUrl))
         Found_Show ("Nothing can be looked up until a fabric has loaded in this tab.");
   }

   void Found_Show (const std::string& sError)
   {
      json jFound = Look (m_Found);

      jFound["sUrl"]    = m_sFind;
      jFound["bGlobal"] = false;

      if (!sError.empty ())
         jFound["sError"] = sError;
      else if (Overlay_Find (m_sFind))
         jFound["sNote"] = "You already have this one. Adding it again trusts it as it is now.";
      else
         jFound["sNote"] = "It will see where you are and what you do in the fabrics it is loaded over.";

      m_pHud->Content ("drawer", json::object ({ { "Found", jFound } }));
   }

   void Directory_Get ()
   {
      std::string sUrl  = Setting (s_szPath_List, "");
      std::string sNote = "Looking...";

      if (sUrl.empty ())
         sNote = "No directory has been chosen, so paste the URL of an overlay. A directory can be set in the browser's settings.";
      else if (!Fetch (FETCH::kKIND_DIRECTORY, sUrl, sUrl))
         sNote = "The directory can't be read until a fabric has loaded in this tab.";

      m_pHud->Content ("drawer", json::object ({ { "Directory", json::array () }, { "sDirectory", sNote } }));
   }

   // { "Overlay": [ { "sUrl", "sName", "sCompany" } ] }. What it says is only for
   // finding one: what is shown before it is added comes from the fabric.
   void Directory_Show (const FETCH& Fetch)
   {
      json        jList = json::parse (Fetch.m_aData.begin (), Fetch.m_aData.end (), nullptr, false);
      json        jDirectory = json::array ();
      std::string sNote      = "The directory can't be reached.";

      if (Fetch.m_bOk)
         sNote = "The directory holds nothing that can be read.";

      if (Fetch.m_bOk  &&  jList.is_object ()  &&  jList.contains ("Overlay")  &&  jList["Overlay"].is_array ())
      {
         sNote.clear ();

         for (const json& jOne : jList["Overlay"])
         {
            std::string sUrl  = Text (jOne, "sUrl");
            std::string sName = Text (jOne, "sName");

            if (sUrl.find ("://") != std::string::npos)
            {
               if (sName.empty ())
                  sName = Name_From_Url (sUrl);

               jDirectory.push_back (json::object ({ { "sUrl", sUrl }, { "sName", sName }, { "sCompany", Text (jOne, "sCompany") }, { "rgbColor", Color_Text (Color_From_Name (sName)) } }));
            }
         }
      }

      m_pHud->Content ("drawer", json::object ({ { "Directory", jDirectory }, { "sDirectory", sNote } }));
   }

   // ---------------------------------------------------------------------------
   // Time
   // ---------------------------------------------------------------------------

   static json Clock (const std::string& sLabel, int64_t tt)
   {
      json jItem = json::array ();

      jItem.push_back (json::object ({ { "sText", Time_Local (tt) }, { "sZone", "Local" } }));
      jItem.push_back (json::object ({ { "sText", Time_Utc   (tt) }, { "sZone", "UTC"   } }));
      jItem.push_back (json::object ({ { "sText", Time_Mtc   (tt) }, { "sZone", "MTC"   } }));

      return json::object ({ { "sLabel", sLabel }, { "Item", jItem } });
   }

   // Only while it can be seen. The simulated time is given only when it is not
   // the current one. The two run on different timers, so they drift a little.
   void Time_Update ()
   {
      if (m_bQuick)
      {
         int64_t     ttCurrent   = ECLIPS3::Tt_From_Ut (ECLIPS3::Ut_Now ());
         int64_t     ttSimulated = m_pContext->Viewport ()->Time ();
         bool        bSimulated  = m_pContext->Viewport ()->TimeScale () != 1.0f  ||  std::abs (ttSimulated - ttCurrent) > TIME_DRIFT;
         std::string sAll        = (bSimulated ? "2" : "1") + Time_Utc (ttCurrent) + Time_Mtc (ttCurrent) + Time_Utc (ttSimulated) + Time_Mtc (ttSimulated);

         if (sAll != m_sTime)
         {
            m_sTime = sAll;

            json jTime = json::array ();

            jTime.push_back (Clock ("Current",   ttCurrent));

            if (bSimulated)
               jTime.push_back (Clock ("Simulated", ttSimulated));

            m_pHud->Content ("time", jTime);
         }
      }
   }

   // ---------------------------------------------------------------------------
   // Events
   // ---------------------------------------------------------------------------

   void Config_Update ()
   {
      SNEEZE::ENGINE::CONFIG Config;

      m_pEngine->GetConfig (Config);

      Value ("browser.hud", Config.bHud);
      Value ("compass",     m_pContext->Viewport ()->Compass ());
      Value ("move.speed",  Config.fMoveScale);
   }

   void Event (const std::string& sId, const json& jValue)
   {
      APP*        pApp   = APPNATIVE::GetInstance ();
      std::string sValue = jValue.is_string () ? jValue.get<std::string> () : std::string ();
      bool        bValue = jValue.is_boolean ()  &&  jValue.get<bool> ();

      // What a control was set to is what it shows.
      if (Is_Control (sId))
         m_jValue[sId] = jValue;

      if (sId == "go")
         m_sGo = Url_Typed (sValue);
      else if (sId == "reload")
         m_bReload = true;
      else if (sId == "forget")
         Forget (sValue);
      else if (sId == "quick")
      {
         m_bQuick = bValue;
         m_sTime.clear ();
      }
      else if (sId == "window")
      {
         if (sValue == "browser"  ||  sValue == "settings")
            Setting_Show ();
         else if (sValue == "profile")
            m_pHud->Content ("window.profile", Window_Profile ());
      }
      else if (sId == "details")
         Details_Open (sValue);
      else if (sId == "details.clear")
      {
         Store_Clear ();
         Details_Open ("");
      }
      else if (sId.compare (0, 8, "overlay.") == 0)
         Overlay_Event (sId, jValue);
      else if (sId == "view.reset")
         View_Reset ();
      else if (sId == "move.speed"  &&  jValue.is_number ())
         pApp->MovementScale (jValue.get<float> ());
      else if (sId == "compass")
      {
         m_jView[s_szKey_Compass] = bValue;
         m_bView_Dirty = true;
         m_tpView      = std::chrono::steady_clock::now ();
         Compass_Apply ();
      }
      else if (sId == "browser.hud")
      {
         SNEEZE::ENGINE::CONFIG Config;

         m_pEngine->GetConfig (Config);
         Config.bHud = bValue;
         m_pEngine->SetConfig (Config);
      }
      else if (sId == "browser.home"  ||  sId == "browser.home.here")
      {
         std::string sHome = (sId == "browser.home") ? Url_Typed (sValue) : m_sUrl;

         // Left empty, it is the one the browser came with.
         Setting (s_szPath_Home, sHome, !sHome.empty ());
         Setting_Show ();
      }
      else if (sId == "browser.directory")
      {
         std::string sList = Url_Typed (sValue);

         Setting (s_szPath_List, sList, !sList.empty ());
         Setting_Show ();
      }
      else if (jValue.is_number ())
      {
         for (const VIEW_ITEM& Item : s_aView)
         {
            if (sId == Item.szId)
               (m_pContext->Viewport ()->*Item.pSet) (jValue.get<float> ());
         }
      }
   }

   static bool Is_Control (const std::string& sId)
   {
      bool bResult = (sId == "move.speed"  ||  sId == "browser.hud"  ||  sId == "compass"  ||  sId == "browser.home"  ||  sId == "browser.directory");

      for (const VIEW_ITEM& Item : s_aView)
         bResult = bResult  ||  sId == Item.szId;

      return bResult;
   }

   // An overlay's is what is there now, if it has been looked at, else what it
   // was when the user approved it.
   void Details_Open (const std::string& sUrl)
   {
      OVERLAY* pOverlay = sUrl.empty () ? nullptr : Overlay_Find (sUrl);

      if (sUrl.empty ()  ||  pOverlay)
      {
         auto it = m_mapCheck.find (sUrl);

         const INFO& Info = !pOverlay ? m_Primary : (it != m_mapCheck.end ()  &&  !it->second.Info.sUrl.empty ()) ? it->second.Info : pOverlay->Info;

         m_pHud->Content     ("window.details", Window_Details (Info, !pOverlay));
         m_pHud->Window_Open ("details");
      }
   }

   // ---------------------------------------------------------------------------
   // The tab's context
   // ---------------------------------------------------------------------------

   void Context_Opening (const std::string& sUrl, SNEEZE::CONTEXT::eSESSION eSession)
   {
      m_sUrl     = sUrl;
      m_eSession = eSession;

      m_sKey.clear ();
      m_sFind.clear ();
      m_aOverlay.clear ();
      m_mapCheck.clear ();

      m_Found       = INFO ();
      m_Primary     = INFO ();
      m_jView       = json::object ();
      m_bLoaded     = false;
      m_bFailed     = false;
      m_bView       = false;
      m_bView_Dirty = false;

      // What it was the last time the user was here, until it loads.
      m_Primary.sUrl = sUrl;
      Site_Read (Site (), m_Primary);

      Primary_Show ();
      Overlay_Show ();
      History_Show ();
      Setting_Show ();

      m_pHud->Content ("window.settings", Window_Settings ());
      m_pHud->Content ("window.profile",  Window_Profile  ());
   }

   void Context_Opened (SNEEZE::CONTEXT* pContext)
   {
      m_pContext = pContext;
   }

   void Context_Closing ()
   {
      View_Save ();
      Fetch_Close_All ();

      m_pContainer = nullptr;
   }

   void Context_Closed ()
   {
      std::lock_guard<std::mutex> guard (m_mxArrival);

      m_pContext = nullptr;
      m_Arrival  = ARRIVAL ();
      m_bArrival = false;
   }

   void Tick ()
   {
      SNEEZE::HUD::EVENT Happened;

      if (m_pContext)
      {
         Arrival_Take ();
         Fetch_Take ();

         while (m_pHud->Event_Take (Happened))
            Event (Happened.sId, Happened.jValue);

         View_Update ();
         Config_Update ();
         Time_Update ();
         Value_Send ();
      }

      std::string sGo;
      bool        bReload = false;

      std::swap (sGo,     m_sGo);
      std::swap (bReload, m_bReload);

      // Each replaces the context, so nothing comes after them.
      if (!sGo.empty ())
      {
         APPNATIVE::GetInstance ()->UrlHistory_Add (sGo, m_eSession);
         m_pTab->TabHud_Go (sGo);
      }
      else if (bReload)
         m_pTab->TabHud_Reload ();
   }

public:
   struct ARRIVAL
   {
      INFO               Info;
      SNEEZE::CONTAINER* pContainer = nullptr;
      bool               bLocal     = false;
      std::string        sKey;
      json               jView;
   };

   ITABHUD*                               m_pTab;
   SNEEZE::ENGINE*                        m_pEngine;
   SNEEZE::HUD*                           m_pHud;
   SNEEZE::CONTEXT*                       m_pContext;
   SNEEZE::CONTEXT::eSESSION              m_eSession;

   std::string                            m_sUrl;
   INFO                                   m_Primary;
   std::string                            m_sKey;          // what the user's settings for it are saved under, empty until it has loaded
   bool                                   m_bChanged;

   SNEEZE::CONTAINER*                     m_pContainer;    // the primary's, until the context closes, or null
   bool                                   m_bLocal;        // the primary can read local files
   bool                                   m_bLoaded;
   bool                                   m_bFailed;

   std::mutex                             m_mxArrival;
   ARRIVAL                                m_Arrival;
   bool                                   m_bArrival;

   json                                   m_jValue     = json::object ();   // what each control shows
   json                                   m_jValue_New = json::object ();

   json                                   m_jView      = json::object ();   // what the user has set for the primary
   float                                  m_afView[VIEW_COUNT];
   bool                                   m_bView;
   bool                                   m_bView_Dirty;
   std::chrono::steady_clock::time_point  m_tpView;

   std::vector<FETCH*>                    m_apFetch;
   std::vector<OVERLAY>                   m_aOverlay;
   std::map<std::string, CHECK>           m_mapCheck;
   std::map<std::string, std::set<std::string>> m_mapOn;
   std::string                            m_sFind;         // the URL being looked at, to add
   INFO                                   m_Found;

   bool                                   m_bQuick;
   std::string                            m_sTime;
   std::string                            m_sGo;
   bool                                   m_bReload;
};

/*******************************************************************************************************************************
**                                                      Class: TABHUD                                                         **
*******************************************************************************************************************************/

TABHUD::TABHUD (ITABHUD* pTab, SNEEZE::ENGINE* pEngine) :
   m_pImpl (new Impl (pTab, pEngine))
{
}

TABHUD::~TABHUD ()
{
   delete m_pImpl;
}

SNEEZE::HUD*       TABHUD::Hud    () const { return m_pImpl->m_pHud; }
const std::string& TABHUD::Name   () const { return m_pImpl->m_Primary.sName; }
const std::string& TABHUD::Image  () const { return m_pImpl->m_Primary.sImage; }
const std::string& TABHUD::Logo   () const { return m_pImpl->m_Primary.sImage_Logo; }

void TABHUD::Context_Opening (const std::string& sUrl, SNEEZE::CONTEXT::eSESSION eSession) { m_pImpl->Context_Opening (sUrl, eSession); }
void TABHUD::Context_Opened  (SNEEZE::CONTEXT* pContext)                                   { m_pImpl->Context_Opened (pContext); }
void TABHUD::Context_Closing ()                                                            { m_pImpl->Context_Closing (); }
void TABHUD::Context_Closed  ()                                                            { m_pImpl->Context_Closed (); }

void TABHUD::Primary_Opened (SNEEZE::FABRIC* pFabric, const std::string& sUrl, SNEEZE::USER_DEFAULT& User)
{
   m_pImpl->Primary_Opened (pFabric, sUrl, User);
}

void TABHUD::Tick ()
{
   m_pImpl->Tick ();
}

bool TABHUD::Changed_Take ()
{
   bool bResult = false;

   std::swap (bResult, m_pImpl->m_bChanged);

   return bResult;
}

void TABHUD::Settings_Open () { m_pImpl->m_pHud->Window_Open ("browser"); }
void TABHUD::Address_Open  () { m_pImpl->m_pHud->Address_Open (); }
void TABHUD::Menu_Toggle   () { m_pImpl->m_pHud->Menu_Toggle (); }

// A host alone is taken to be secure, and a drive letter to be a file here.
std::string TABHUD::Url_Typed (const std::string& sText)
{
   std::string sResult = Trim (sText);

   if (!sResult.empty ()  &&  sResult.find ("://") == std::string::npos)
   {
      if (sResult.size () > 2  &&  sResult[1] == ':'  &&  (sResult[2] == '\\'  ||  sResult[2] == '/'))
      {
         std::replace (sResult.begin (), sResult.end (), '\\', '/');
         sResult = "file:///" + sResult;
      }
      else
         sResult = "https://" + sResult;
   }

   return sResult;
}
