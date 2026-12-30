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

#include "rmlui_sdl/RmlUi_SDL.h"

#include "settings_ui/SettingsRml.h"
#include "version.h"
#include "Brand.h"

using namespace RUBIDIUM;

/*******************************************************************************************************************************
**                                                        Impl                                                               **
*******************************************************************************************************************************/

class SETTINGS_RML::Impl : public Rml::EventListener
{
public:
   static inline const char* s_sRmlDocument =
R"rml(
<rml>
<head>
<style>
body
{
   font-family: [{FONT-FAMILY}];
   font-size: 13dp;
   background: #ffffff;
   color: #202124;
   margin: 0;
   padding: 0;
   width: 100%;
   height: 100%;
   display: flex;
   flex-direction: column;
}

div#header
{
   display: flex;
   flex-direction: row;
   align-items: center;
   flex-shrink: 0;
   height: 60dp;
   padding-left: 24dp;
   box-sizing: border-box;
}

img#logo
{
   width: 26dp;
   height: 26dp;
   margin-right: 16dp;
}

div#title
{
   font-size: 20dp;
   font-weight: 500;
   color: #202124;
}

div#content
{
   display: flex;
   flex-direction: row;
   flex-grow: 1;
}

div#sidebar
{
   width: 240dp;
   flex-shrink: 0;
   padding-top: 8dp;
   box-sizing: border-box;
}

div.nav-item
{
   display: flex;
   flex-direction: row;
   align-items: center;
   height: 36dp;
   padding-left: 24dp;
   margin-bottom: 4dp;
   color: #444746;
   cursor: pointer;
   border-top-right-radius: 100dp;
   border-bottom-right-radius: 100dp;
}

div.nav-item:hover
{
   background: #F1F3F4;
}

div.nav-item.active
{
   background: #E8F0FE;
   color: #0B57D0;
   font-weight: 500;
}

span.nav-icon
{
   font-family: "Material Symbols Outlined";
   font-size: 18dp;
   margin-right: 16dp;
}

div#main
{
   flex-grow: 1;
   padding: 8dp 24dp 24dp 24dp;
   box-sizing: border-box;
}

div.panel
{
   display: none;
}

div.panel.active
{
   display: block;
}

div.section-title
{
   font-size: 13dp;
   color: #202124;
   padding-top: 16dp;
   padding-bottom: 8dp;
}

div.block-gap
{
   display: block;
   height: 24dp;
}

div.card
{
   display: flex;
   flex-direction: row;
   align-items: center;
   max-width: 1040dp;
   border: 1px #DADCE0;
   border-radius: 8dp;
   padding: 14dp 24dp;
   box-sizing: border-box;
}

div.card-info
{
   display: flex;
   flex-direction: row;
   align-items: center;
   flex-grow: 1;
}

div.card-label
{
   font-size: 13dp;
   color: #5f6368;
   margin-right: 40dp;
   flex-shrink: 0;
   white-space: nowrap;
}

div.card-value
{
   font-size: 13dp;
   color: #202124;
   flex-grow: 1;
   white-space: nowrap;
   overflow: hidden;
   text-overflow: ellipsis;
}

input.home-input
{
   flex-grow: 1;
   font-size: 13dp;
   color: #202124;
   border: 1px #0B57D0;
   border-radius: 4dp;
   padding: 4dp 6dp;
   box-sizing: border-box;
}

.hidden
{
   display: none;
}

/* Keeps its place, so the UTC time beside it stays centred. */
.no-room
{
   visibility: hidden;
}

div.card-divider
{
   width: 1px;
   height: 36dp;
   background: #DADCE0;
   margin-left: 16dp;
   margin-right: 16dp;
   flex-shrink: 0;
}

div.card-action
{
   color: #0B57D0;
   font-weight: 500;
   border: 1px #DADCE0;
   border-radius: 100dp;
   padding: 6dp 18dp;
   cursor: pointer;
   flex-shrink: 0;
}

div.card-action:hover
{
   background: #F6FAFE;
   border-color: #C6D7F5;
}

div.card-cancel
{
   margin-right: 8dp;
}

div.about-card
{
   display: block;
   max-width: 1040dp;
   border: 1px #DADCE0;
   border-radius: 8dp;
   box-sizing: border-box;
}

div.about-head
{
   display: flex;
   flex-direction: row;
   align-items: center;
   padding: 18dp 24dp;
}

img.about-logo
{
   width: 36dp;
   height: 36dp;
   margin-right: 18dp;
   flex-shrink: 0;
}

div.about-name
{
   font-size: 17dp;
   color: #202124;
}

div.about-sep
{
   height: 1px;
   background: #E8EAED;
}

div.about-status
{
   display: flex;
   flex-direction: row;
   align-items: center;
   padding: 16dp 24dp;
}

span.about-check
{
   font-family: "Material Symbols Outlined";
   font-size: 20dp;
   color: #0B57D0;
   margin-right: 16dp;
   flex-shrink: 0;
}

div.about-status-title
{
   font-size: 12dp;
   color: #202124;
}

div.about-version
{
   font-size: 11dp;
   color: #5f6368;
   margin-top: 2dp;
}

div.speed-control
{
   display: flex;
   flex-direction: row;
   align-items: center;
   flex-grow: 1;
}

span.speed-end
{
   font-size: 12dp;
   color: #5f6368;
   flex-shrink: 0;
}

/* Fixed-width readout column (div.slider-value) + left end-label so every    */
/* slider track starts at the same x regardless of the text in front of it.   */
span.slider-end-left
{
   font-size: 12dp;
   color: #5f6368;
   width: 44dp;
   text-align: right;
   flex-shrink: 0;
}

/* A track is 320dp wide while the card has room and narrows with the window  */
/* when it does not; its ticks follow it.                                     */
div.speed-slider-wrap
{
   display: flex;
   flex-direction: column;
   flex: 0 1 320dp;
   margin: 0 16dp;
}

input.speed-slider
{
   display: block;
   width: 100%;
   height: 20dp;
}

input.speed-slider slidertrack
{
   display: block;
   height: 4dp;
   margin-top: 8dp;
   border-radius: 2dp;
   background: #C6D7F5;
}

input.speed-slider sliderbar
{
   display: block;
   width: 16dp;
   height: 16dp;
   margin-top: 2dp;
   border-radius: 8dp;
   background: #0B57D0;
}

input.speed-slider sliderbar:hover
{
   background: #0842A0;
}

input.speed-slider sliderarrowdec, input.speed-slider sliderarrowinc
{
   display: block;
   width: 0;
   height: 0;
}

div.speed-ticks
{
   display: flex;
   flex-direction: row;
   justify-content: space-between;
   box-sizing: border-box;
   width: 100%;
   padding: 0 8dp;   /* half the 16dp thumb -- aligns end ticks with the thumb center travel */
   margin-top: 4dp;
}

span.tick
{
   display: block;
   width: 1px;
   height: 6dp;
   background: #DADCE0;
}

div.slider-value
{
   font-size: 13dp;
   color: #D93025;
   width: 80dp;
   text-align: left;
   flex-shrink: 0;
   white-space: nowrap;
}

/* A section title is inline, so its vertical padding takes no space; in this */
/* row it is a flex item, whose padding would, so the row has none.           */
div.section-row
{
   display: flex;
   flex-direction: row;
   justify-content: space-between;
   align-items: flex-end;
   max-width: 1040dp;
}

div.section-row div.section-title
{
   padding-top: 0;
   padding-bottom: 0;
}

div.section-note
{
   font-size: 13dp;
   color: #5f6368;
   white-space: nowrap;
}

div.section-side
{
   flex: 1 1 0dp;
}

div.section-end
{
   text-align: right;
}

div.defaults-row
{
   display: flex;
   flex-direction: row;
   align-items: center;
   max-width: 1040dp;
}

div.defaults-note
{
   font-size: 13dp;
   color: #5f6368;
   padding-left: 16dp;
   flex-grow: 1;
   white-space: nowrap;
}
</style>
</head>
<body>
<div id="header">
   <img id="logo" src="[{LOGO-PATH}]"/>
   <div id="title">Settings</div>
</div>
<div id="content">
   <div id="sidebar">
      <div class="nav-item active" id="nav-startup"><span class="nav-icon">&#xE8AC;</span><span class="nav-label">On startup</span></div>
      <div class="nav-item"        id="nav-movement"><span class="nav-icon">&#xE9E4;</span><span class="nav-label">UI</span></div>
      <div class="nav-item"        id="nav-about"><span class="nav-icon">&#xE80B;</span><span class="nav-label">About [{PRODUCT-NAME}]</span></div>
   </div>
   <div id="main">
      <div class="panel active" id="panel-startup">
         <div class="section-title">On Startup</div>
         <div class="card">
            <div class="card-info">
               <div class="card-label">Home Page:</div>
               <div class="card-value" id="home-value"></div>
               <input type="text" id="home-input" class="home-input hidden" value=""/>
            </div>
            <div class="card-divider"></div>
            <div class="card-action card-cancel hidden" id="btn-cancel">Cancel</div>
            <div class="card-action" id="btn-change">Change</div>
         </div>
      </div>
      <div class="panel" id="panel-movement">
         <div class="section-title">Zoom</div>
         <div class="card">
            <div class="card-info">
               <div class="slider-value" id="zoom-value"></div>
               <div class="speed-control">
                  <span class="slider-end-left">[{ZOOM-MIN}]</span>
                  <div class="speed-slider-wrap">
                     <input type="range" id="zoom-input" class="speed-slider" min="[{ZOOM-POS-MIN}]" max="[{ZOOM-POS-MAX}]" step="[{SCALE-POS-STEP}]" value="0"/>
                     <div class="speed-ticks"><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span></div>
                  </div>
                  <span class="speed-end">[{ZOOM-MAX}]</span>
               </div>
            </div>
         </div>
         <div class="block-gap"></div>
         <div class="section-title">Speed</div>
         <div class="card">
            <div class="card-info">
               <div class="slider-value" id="speed-value"></div>
               <div class="speed-control">
                  <span class="slider-end-left">[{SPEED-MIN}]</span>
                  <div class="speed-slider-wrap">
                     <input type="range" id="speed-input" class="speed-slider" min="[{SPEED-POS-MIN}]" max="[{SPEED-POS-MAX}]" step="[{SCALE-POS-STEP}]" value="0"/>
                     <div class="speed-ticks"><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span></div>
                  </div>
                  <span class="speed-end">[{SPEED-MAX}]</span>
               </div>
            </div>
         </div>
         <div class="block-gap"></div>
         <div class="section-title">Ambient Light</div>
         <div class="card">
            <div class="card-info">
               <div class="slider-value" id="ambient-value"></div>
               <div class="speed-control">
                  <span class="slider-end-left">[{AMBIENT-MIN}]</span>
                  <div class="speed-slider-wrap">
                     <input type="range" id="ambient-input" class="speed-slider" min="[{AMBIENT-MIN}]" max="[{AMBIENT-MAX}]" step="0.01" value="[{AMBIENT-MIN}]"/>
                     <div class="speed-ticks"><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span></div>
                  </div>
                  <span class="speed-end">[{AMBIENT-MAX}]</span>
               </div>
            </div>
         </div>
         <div class="block-gap"></div>
         <div class="section-title">Celestial Spread</div>
         <div class="card">
            <div class="card-info">
               <div class="slider-value" id="spread-value"></div>
               <div class="speed-control">
                  <span class="slider-end-left">[{SPREAD-MIN}]</span>
                  <div class="speed-slider-wrap">
                     <input type="range" id="spread-input" class="speed-slider" min="[{SPREAD-MIN}]" max="[{SPREAD-MAX}]" step="0.01" value="[{SPREAD-MAX}]"/>
                     <div class="speed-ticks"><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span></div>
                  </div>
                  <span class="speed-end">[{SPREAD-MAX}]</span>
               </div>
            </div>
         </div>
         <div class="block-gap"></div>
         <div class="section-row" id="time-row">
            <div class="section-title section-side" id="time-title">Time Scale</div>
            <div class="section-note" id="time-value"></div>
            <div class="section-note section-side section-end" id="mtc-value"></div>
         </div>
         <div class="card">
            <div class="card-info">
               <div class="slider-value" id="timescale-value"></div>
               <div class="speed-control">
                  <span class="slider-end-left">-yr</span>
                  <div class="speed-slider-wrap">
                     <input type="range" id="timescale-input" class="speed-slider" min="[{TIMESCALE-MIN}]" max="[{TIMESCALE-MAX}]" step="0.01" value="1"/>
                     <div class="speed-ticks"><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span></div>
                  </div>
                  <span class="speed-end">+yr</span>
               </div>
            </div>
         </div>
         <div class="block-gap"></div>
         <div class="section-title">Orbit Trails</div>
         <div class="card">
            <div class="card-info">
               <div class="slider-value" id="trail-value"></div>
               <div class="speed-control">
                  <span class="slider-end-left">[{TRAIL-MIN}]</span>
                  <div class="speed-slider-wrap">
                     <input type="range" id="trail-input" class="speed-slider" min="[{TRAIL-MIN}]" max="[{TRAIL-MAX}]" step="0.01" value="[{TRAIL-MAX}]"/>
                     <div class="speed-ticks"><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span><span class="tick"></span></div>
                  </div>
                  <span class="speed-end">[{TRAIL-MAX}]</span>
               </div>
            </div>
         </div>
         <div class="block-gap"></div>
         <div class="defaults-row">
            <div class="card-action" id="btn-defaults">Save as my defaults</div>
            <div class="defaults-note" id="defaults-note"></div>
            <div class="card-action" id="btn-reset">Reset my defaults</div>
         </div>
      </div>
      <div class="panel" id="panel-about">
         <div class="section-title">About [{PRODUCT-NAME}]</div>
         <div class="about-card">
            <div class="about-head">
               <img class="about-logo" src="[{LOGO-PATH}]"/>
               <div class="about-name">[{PRODUCT-NAME}]</div>
            </div>
            <div class="about-sep"></div>
            <div class="about-status">
               <div class="about-status-text">
                  <div class="about-version" id="about-version"></div>
               </div>
            </div>
         </div>
      </div>
   </div>
</div>
</body>
</rml>
)rml";

   // Time Scale slider notches, in simulated seconds per real second: a second,
   // minute, hour, day, week, month (30 days) and year (365 days). The slider
   // runs from -TIMESCALE_NOTCH_MAX (a year per second backward) through 0
   // (frozen) to +TIMESCALE_NOTCH_MAX, a notch on each whole position, and moves
   // in hundredths of a notch between them (see TimeScale_Value).
   static constexpr int         TIMESCALE_NOTCH_MAX = 7;
   static constexpr float       s_afTimeScale[TIMESCALE_NOTCH_MAX]   = { 1.0f, 60.0f, 3600.0f, 86400.0f, 604800.0f, 2592000.0f, 31536000.0f, };
   static constexpr const char* s_apszTimeScale[TIMESCALE_NOTCH_MAX] = { "sec", "min", "hr", "day", "wk", "mo", "yr", };

   // The zoom and speed sliders step in hundredths of a decade (see
   // Scale_Position).
   static constexpr float       SCALE_POSITION_STEP = 0.01f;

   Impl () :
      m_pNavStartup   (nullptr),
      m_pNavMovement  (nullptr),
      m_pNavAbout     (nullptr),
      m_pPanelStartup (nullptr),
      m_pPanelMovement(nullptr),
      m_pPanelAbout   (nullptr),
      m_pHomeValue    (nullptr),
      m_pHomeInput    (nullptr),
      m_pBtnChange    (nullptr),
      m_pBtnCancel    (nullptr),
      m_pSpeedInput   (nullptr),
      m_pSpeedValue   (nullptr),
      m_pAmbientInput (nullptr),
      m_pAmbientValue (nullptr),
      m_pZoomInput    (nullptr),
      m_pZoomValue    (nullptr),
      m_pSpreadInput  (nullptr),
      m_pSpreadValue  (nullptr),
      m_pTimeScaleInput (nullptr),
      m_pTimeScaleValue (nullptr),
      m_pTimeRow      (nullptr),
      m_pTimeTitle    (nullptr),
      m_pTimeValue    (nullptr),
      m_pMtcValue     (nullptr),
      m_pTrailInput   (nullptr),
      m_pTrailValue   (nullptr),
      m_pBtnDefaults  (nullptr),
      m_pBtnReset     (nullptr),
      m_pDefaultsNote (nullptr),
      m_bEditing      (false),
      m_bRefresh      (false),
      m_pOwner        (nullptr),
      m_pHost         (nullptr),
      m_pViewport_Shown (nullptr),
      m_fSpeed        (0.0f),
      m_fAmbient      (0.0f),
      m_fZoom         (0.0f),
      m_fSpread       (0.0f),
      m_fTimeScale    (0.0f),
      m_fTrailLength  (0.0f)
   {
   }

   // Settings is modeless: the browser window stays usable while it is open.
   // Closing it (the window's close button) brings the browser window back to
   // the front. The owner is a native window handle supplied by the platform
   // shell.
   static void OnVisibilityChanged (bool bVisible, void* pUserData)
   {
      Impl* pThis = static_cast<Impl*> (pUserData);

      // Refresh keeps the sliders current only while the window is shown, so
      // re-sync them each time it is shown.
      if (bVisible)
      {
         pThis->RefreshSpeedSlider ();
         pThis->RefreshViewportSliders ();
         pThis->DefaultsNote ("");
      }

#ifdef RUBIDIUM_PLATFORM_WINDOWS
      HWND hOwner = static_cast<HWND> (pThis->m_pOwner);

      if (hOwner  &&  !bVisible)
         SetForegroundWindow (hOwner);
#else
      if (!bVisible)
      {
         SDL_Window* pOwner = static_cast<SDL_Window*> (pThis->m_pOwner);

         if (pOwner)
            SDL_RaiseWindow (pOwner);
      }
#endif
   }

   // The viewport the sliders show and adjust: the host's tab in front.
   SNEEZE::VIEWPORT* Viewport () const
   {
      return m_pHost ? m_pHost->Settings_Viewport () : nullptr;
   }

   ~Impl ()
   {
      if (m_Window.Document ())
      {
         if (m_pNavStartup)  m_pNavStartup ->RemoveEventListener (Rml::EventId::Click,   this);
         if (m_pNavMovement) m_pNavMovement->RemoveEventListener (Rml::EventId::Click,   this);
         if (m_pNavAbout)    m_pNavAbout   ->RemoveEventListener (Rml::EventId::Click,   this);
         if (m_pBtnChange)   m_pBtnChange  ->RemoveEventListener (Rml::EventId::Click,   this);
         if (m_pBtnCancel)   m_pBtnCancel  ->RemoveEventListener (Rml::EventId::Click,   this);
         if (m_pHomeInput)   m_pHomeInput  ->RemoveEventListener (Rml::EventId::Keydown, this);
         if (m_pSpeedInput)  m_pSpeedInput ->RemoveEventListener (Rml::EventId::Change,  this);
         if (m_pAmbientInput)m_pAmbientInput->RemoveEventListener (Rml::EventId::Change,  this);
         if (m_pZoomInput)   m_pZoomInput  ->RemoveEventListener (Rml::EventId::Change,  this);
         if (m_pSpreadInput) m_pSpreadInput ->RemoveEventListener (Rml::EventId::Change,  this);
         if (m_pTimeScaleInput) m_pTimeScaleInput->RemoveEventListener (Rml::EventId::Change, this);
         if (m_pTrailInput)  m_pTrailInput ->RemoveEventListener (Rml::EventId::Change,  this);
         if (m_pBtnDefaults) m_pBtnDefaults->RemoveEventListener (Rml::EventId::Click,   this);
         if (m_pBtnReset)    m_pBtnReset   ->RemoveEventListener (Rml::EventId::Click,   this);
      }
   }

   static void OnGeometryChanged (int nX, int nY, int nWidth, int nHeight, bool bMaximized, void* pUserData)
   {
      auto& jSettings = APPNATIVE::GetInstance ()->SettingToJSON ();
      jSettings["settings_window"]["x"]         = nX;
      jSettings["settings_window"]["y"]         = nY;
      jSettings["settings_window"]["width"]     = nWidth;
      jSettings["settings_window"]["height"]    = nHeight;
      jSettings["settings_window"]["maximized"] = bMaximized;
   }

   std::string HomeUrl () const
   {
      return APPNATIVE::GetInstance ()->SettingToJSON ().value ("homepage", std::string (PRODUCT_HOME_URL));
   }

   static std::string LogoPath ()
   {
      std::string sPath;

      if (const char* pBasePath = SDL_GetBasePath ())
         sPath = std::string (pBasePath) + "images/logo.png";

      std::replace (sPath.begin (), sPath.end (), '\\', '/');

      // RmlUi's SystemInterface::JoinPath strips one leading '/' from absolute
      // POSIX paths (it assumes root-relative web URLs), turning "/mnt/.../logo.png"
      // into "mnt/.../logo.png" and breaking the fopen. Prepend an extra '/' so the
      // strip leaves a valid absolute path. Windows drive paths (C:/...) are passed
      // through JoinPath untouched, so leave those alone.
      if (!sPath.empty ()  &&  sPath[0] == '/')
         sPath = "/" + sPath;

      return sPath;
   }

   bool Initialize ()
   {
      SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

      bool   bResult = false;
      size_t nPos;

      auto& jWnd   = APPNATIVE::GetInstance ()->SettingToJSON ()["settings_window"];
      int   nWidth  = jWnd.value ("width",  1280);
      int   nHeight = jWnd.value ("height",  720);

      if (m_Window.Initialize (PRODUCT_NAME " Settings", nWidth, nHeight))
      {
         int nX = jWnd.value ("x", -1);
         int nY = jWnd.value ("y", -1);
         if (nX >= 0 && nY >= 0)
            m_Window.SetPosition (nX, nY);

         m_Window.SetGeometryCallback (OnGeometryChanged, this);
         m_Window.SetVisibilityCallback (OnVisibilityChanged, this);

         std::string sRmlDocument (s_sRmlDocument);
         nPos = sRmlDocument.find ("[{FONT-FAMILY}]");
         if (nPos != std::string::npos)
            sRmlDocument.replace (nPos, 15, APPNATIVE::GetInstance ()->sFontFamily ());

         // The product logo ships next to the executable (deployed by the build
         // into <basepath>/images/). RmlUi loads <img> through the default file
         // interface, so the src must be an absolute path with forward slashes.
         std::string sLogoPath = LogoPath ();
         while ((nPos = sRmlDocument.find ("[{LOGO-PATH}]")) != std::string::npos)
            sRmlDocument.replace (nPos, 13, sLogoPath);

         while ((nPos = sRmlDocument.find ("[{PRODUCT-NAME}]")) != std::string::npos)
            sRmlDocument.replace (nPos, 16, PRODUCT_NAME);

         Replace_All (sRmlDocument, "[{AMBIENT-MIN}]",   FormatValue (SNEEZE::VIEWPORT::AMBIENT_MIN));
         Replace_All (sRmlDocument, "[{AMBIENT-MAX}]",   FormatValue (SNEEZE::VIEWPORT::AMBIENT_MAX));
         Replace_All (sRmlDocument, "[{ZOOM-MIN}]",       FormatScale (SNEEZE::VIEWPORT::ZOOM_MIN));
         Replace_All (sRmlDocument, "[{ZOOM-MAX}]",       FormatScale (SNEEZE::VIEWPORT::ZOOM_MAX));
         Replace_All (sRmlDocument, "[{ZOOM-POS-MIN}]",   FormatValue (Scale_Position (SNEEZE::VIEWPORT::ZOOM_MIN)));
         Replace_All (sRmlDocument, "[{ZOOM-POS-MAX}]",   FormatValue (Scale_Position (SNEEZE::VIEWPORT::ZOOM_MAX)));
         Replace_All (sRmlDocument, "[{SPEED-MIN}]",      FormatScale (APP::kMovementScaleMin));
         Replace_All (sRmlDocument, "[{SPEED-MAX}]",      FormatScale (APP::kMovementScaleMax));
         Replace_All (sRmlDocument, "[{SPEED-POS-MIN}]",  FormatValue (Scale_Position (APP::kMovementScaleMin)));
         Replace_All (sRmlDocument, "[{SPEED-POS-MAX}]",  FormatValue (Scale_Position (APP::kMovementScaleMax)));
         Replace_All (sRmlDocument, "[{SCALE-POS-STEP}]", FormatValue (SCALE_POSITION_STEP));
         Replace_All (sRmlDocument, "[{SPREAD-MIN}]",    FormatValue (SNEEZE::VIEWPORT::SPREAD_MIN));
         Replace_All (sRmlDocument, "[{SPREAD-MAX}]",    FormatValue (SNEEZE::VIEWPORT::SPREAD_MAX));
         Replace_All (sRmlDocument, "[{TIMESCALE-MIN}]", std::to_string (-TIMESCALE_NOTCH_MAX));
         Replace_All (sRmlDocument, "[{TIMESCALE-MAX}]", std::to_string (TIMESCALE_NOTCH_MAX));
         Replace_All (sRmlDocument, "[{TRAIL-MIN}]",     FormatValue (SNEEZE::VIEWPORT::TRAIL_LENGTH_MIN));
         Replace_All (sRmlDocument, "[{TRAIL-MAX}]",     FormatValue (SNEEZE::VIEWPORT::TRAIL_LENGTH_MAX));

         if (m_Window.LoadDocument (sRmlDocument))
         {
            Rml::ElementDocument* pDoc = m_Window.Document ();

            m_pNavStartup    = pDoc->GetElementById ("nav-startup");
            m_pNavMovement   = pDoc->GetElementById ("nav-movement");
            m_pNavAbout      = pDoc->GetElementById ("nav-about");
            m_pPanelStartup  = pDoc->GetElementById ("panel-startup");
            m_pPanelMovement = pDoc->GetElementById ("panel-movement");
            m_pPanelAbout    = pDoc->GetElementById ("panel-about");
            m_pHomeValue     = pDoc->GetElementById ("home-value");
            m_pHomeInput     = pDoc->GetElementById ("home-input");
            m_pBtnChange     = pDoc->GetElementById ("btn-change");
            m_pBtnCancel     = pDoc->GetElementById ("btn-cancel");
            m_pSpeedInput    = pDoc->GetElementById ("speed-input");
            m_pSpeedValue    = pDoc->GetElementById ("speed-value");
            m_pAmbientInput  = pDoc->GetElementById ("ambient-input");
            m_pAmbientValue  = pDoc->GetElementById ("ambient-value");
            m_pZoomInput     = pDoc->GetElementById ("zoom-input");
            m_pZoomValue     = pDoc->GetElementById ("zoom-value");
            m_pSpreadInput   = pDoc->GetElementById ("spread-input");
            m_pSpreadValue   = pDoc->GetElementById ("spread-value");
            m_pTimeScaleInput = pDoc->GetElementById ("timescale-input");
            m_pTimeScaleValue = pDoc->GetElementById ("timescale-value");
            m_pTimeRow       = pDoc->GetElementById ("time-row");
            m_pTimeTitle     = pDoc->GetElementById ("time-title");
            m_pTimeValue     = pDoc->GetElementById ("time-value");
            m_pMtcValue      = pDoc->GetElementById ("mtc-value");
            m_pTrailInput    = pDoc->GetElementById ("trail-input");
            m_pTrailValue    = pDoc->GetElementById ("trail-value");
            m_pBtnDefaults   = pDoc->GetElementById ("btn-defaults");
            m_pBtnReset      = pDoc->GetElementById ("btn-reset");
            m_pDefaultsNote  = pDoc->GetElementById ("defaults-note");

            if (m_pNavStartup && m_pNavMovement && m_pNavAbout && m_pHomeValue && m_pHomeInput && m_pBtnChange && m_pBtnCancel && m_pSpeedInput && m_pSpeedValue && m_pAmbientInput && m_pAmbientValue && m_pZoomInput && m_pZoomValue && m_pSpreadInput && m_pSpreadValue && m_pTimeScaleInput && m_pTimeScaleValue && m_pTimeRow && m_pTimeTitle && m_pTimeValue && m_pMtcValue && m_pTrailInput && m_pTrailValue && m_pBtnDefaults && m_pBtnReset && m_pDefaultsNote)
            {
               m_pHomeValue->SetInnerRML (UTILS::Escape (HomeUrl ()));

               RefreshSpeedSlider ();
               RefreshViewportSliders ();

               std::string sVersion ("Version ");

               sVersion += RUBIDIUM_VERSION;

               if (Rml::Element* pVer = pDoc->GetElementById ("about-version"))
                  pVer->SetInnerRML (UTILS::Escape (sVersion));

               m_pNavStartup ->AddEventListener (Rml::EventId::Click,   this);
               m_pNavMovement->AddEventListener (Rml::EventId::Click,   this);
               m_pNavAbout   ->AddEventListener (Rml::EventId::Click,   this);
               m_pBtnChange  ->AddEventListener (Rml::EventId::Click,   this);
               m_pBtnCancel  ->AddEventListener (Rml::EventId::Click,   this);
               m_pHomeInput  ->AddEventListener (Rml::EventId::Keydown, this);
               m_pSpeedInput ->AddEventListener (Rml::EventId::Change,  this);
               m_pAmbientInput->AddEventListener (Rml::EventId::Change,  this);
               m_pZoomInput   ->AddEventListener (Rml::EventId::Change,  this);
               m_pSpreadInput ->AddEventListener (Rml::EventId::Change,  this);
               m_pTimeScaleInput->AddEventListener (Rml::EventId::Change, this);
               m_pTrailInput ->AddEventListener (Rml::EventId::Change,  this);
               m_pBtnDefaults->AddEventListener (Rml::EventId::Click,   this);
               m_pBtnReset   ->AddEventListener (Rml::EventId::Click,   this);

               m_Window.SetLayoutCallback (OnLayout, this);

               bResult = true;
            }
         }
      }

      return bResult;
   }

   void ActivateNav (Rml::Element* pNav)
   {
      m_pNavStartup   ->SetClass ("active", pNav == m_pNavStartup);
      m_pNavMovement  ->SetClass ("active", pNav == m_pNavMovement);
      m_pNavAbout     ->SetClass ("active", pNav == m_pNavAbout);
      m_pPanelStartup ->SetClass ("active", pNav == m_pNavStartup);
      m_pPanelMovement->SetClass ("active", pNav == m_pNavMovement);
      m_pPanelAbout   ->SetClass ("active", pNav == m_pNavAbout);
   }

   // Point the speed slider and its readout at the stored movement speed, with
   // m_bRefresh holding off the echo as in RefreshViewportSliders.
   void RefreshSpeedSlider ()
   {
      SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

      if (m_pSpeedInput  &&  m_pSpeedValue)
      {
         float fScale = APPNATIVE::GetInstance ()->MovementScale ();

         m_fSpeed   = fScale;
         m_bRefresh = true;
         m_pSpeedInput->SetAttribute ("value", Scale_Position (fScale));
         m_bRefresh = false;

         m_pSpeedValue->SetInnerRML (FormatScale (fScale));
      }
   }

   static void Replace_All (std::string& sText, const std::string& sKey, const std::string& sValue)
   {
      size_t nPos;

      while ((nPos = sText.find (sKey)) != std::string::npos)
         sText.replace (nPos, sKey.size (), sValue);
   }

   // A slider attribute or end label, trailing zeros trimmed (e.g. 0.2).
   static std::string FormatValue (float fValue)
   {
      char acBuffer[32];

      std::snprintf (acBuffer, sizeof (acBuffer), "%g", static_cast<double> (fValue));

      return std::string (acBuffer);
   }

   // The zoom and speed sliders run on log10 of their multiplier, so a step is
   // the same ratio anywhere along them.
   static float Scale_Position (float fScale)
   {
      return static_cast<float> (std::log10 (static_cast<double> (fScale)));
   }

   static float Scale_Value (float fPosition)
   {
      return static_cast<float> (std::pow (10.0, static_cast<double> (fPosition)));
   }

   // A slider readout to two decimal places, trailing zeros dropped, e.g. 0.2,
   // 0.33, 1.
   static std::string FormatReadout (float fValue)
   {
      char acBuffer[32];

      std::snprintf (acBuffer, sizeof (acBuffer), "%.2f", static_cast<double> (fValue));

      std::string sResult (acBuffer);

      sResult.erase (sResult.find_last_not_of ('0') + 1);
      if (sResult.back () == '.')
         sResult.pop_back ();

      return sResult;
   }

   // A multiplier (zoom, movement speed) as its readout, e.g. 0.35x, 1.26x, 10x.
   static std::string FormatScale (float fScale)
   {
      return FormatReadout (fScale) + "x";
   }

   // A count of time-scale units rounded to what the readout shows: hundredths
   // under 1, tenths under 10, whole numbers above.
   static double TimeScale_Round (double dCount)
   {
      double dRounded = std::round (dCount);

      if (dCount < 1.0)
         dRounded = std::round (dCount * 100.0) / 100.0;
      else if (dCount < 10.0)
         dRounded = std::round (dCount * 10.0) / 10.0;

      return dRounded;
   }

   // The notch a time scale reads in -- the largest at or below its magnitude
   // (the second, below a second) -- and its rounded count of that unit. A
   // count that rounds up to the next notch reads in that notch (24 hr is 1 day).
   static int TimeScale_Unit (double dMagnitude, double& dCount)
   {
      int nUnit = 0;

      for (int i = 1; i < TIMESCALE_NOTCH_MAX; i++)
      {
         if (dMagnitude >= s_afTimeScale[i])
            nUnit = i;
      }

      dCount = TimeScale_Round (dMagnitude / s_afTimeScale[nUnit]);

      if (nUnit + 1 < TIMESCALE_NOTCH_MAX  &&  dCount * s_afTimeScale[nUnit] >= s_afTimeScale[nUnit + 1])
      {
         nUnit++;
         dCount = TimeScale_Round (dMagnitude / s_afTimeScale[nUnit]);
      }

      return nUnit;
   }

   // Simulated seconds per real second at a slider position (0 = frozen). Each
   // whole position is a notch. Between two notches the scale grows by the same
   // ratio at every step. Between frozen and the 1 sec/s notch the slider snaps:
   // the nearer half is frozen and the farther half is 1 sec/s, so the slider
   // never sets slow motion (the viewport itself accepts any rate). The result
   // is rounded to what the readout shows, so the readout is exactly the value
   // set.
   static float TimeScale_Value (float fPosition)
   {
      double dPosition = std::fabs (static_cast<double> (fPosition));

      if (dPosition > TIMESCALE_NOTCH_MAX)
         dPosition = TIMESCALE_NOTCH_MAX;

      int    nNotch     = static_cast<int> (std::floor (dPosition));
      double dFraction  = dPosition - nNotch;
      double dMagnitude = s_afTimeScale[TIMESCALE_NOTCH_MAX - 1];

      if (nNotch == 0)
         dMagnitude = (dFraction < 0.5) ? 0.0 : s_afTimeScale[0];
      else if (nNotch < TIMESCALE_NOTCH_MAX)
         dMagnitude = s_afTimeScale[nNotch - 1] * std::pow (static_cast<double> (s_afTimeScale[nNotch]) / s_afTimeScale[nNotch - 1], dFraction);

      double dCount;
      int    nUnit  = TimeScale_Unit (dMagnitude, dCount);
      double dValue = dCount * s_afTimeScale[nUnit];

      return static_cast<float> (fPosition < 0.0f ? -dValue : dValue);
   }

   // The slider position for a time scale: TimeScale_Value's inverse (before
   // its rounding), held to the slider's ends.
   static float TimeScale_Position (float fTimeScale)
   {
      double dMagnitude = std::fabs (static_cast<double> (fTimeScale));
      double dPosition  = TIMESCALE_NOTCH_MAX;

      if (dMagnitude < s_afTimeScale[0])
      {
         dPosition = dMagnitude / s_afTimeScale[0];
      }
      else
      {
         int i = 1;

         while (i < TIMESCALE_NOTCH_MAX  &&  dMagnitude >= s_afTimeScale[i])
            i++;

         if (i < TIMESCALE_NOTCH_MAX)
            dPosition = i + std::log (dMagnitude / s_afTimeScale[i - 1]) / std::log (static_cast<double> (s_afTimeScale[i]) / s_afTimeScale[i - 1]);
      }

      return static_cast<float> (fTimeScale < 0.0f ? -dPosition : dPosition);
   }

   // "Frozen" at 0, else a rounded count of its unit, e.g. "4.9 hr/s" or
   // "-1 day/s".
   static std::string FormatTimeScale (float fTimeScale)
   {
      std::string sResult = "Frozen";

      if (fTimeScale != 0.0f)
      {
         double dCount;
         int    nUnit = TimeScale_Unit (std::fabs (static_cast<double> (fTimeScale)), dCount);
         char   acBuffer[32];

         std::snprintf (acBuffer, sizeof (acBuffer), "%s%g %s/s", fTimeScale < 0.0f ? "-" : "", dCount, s_apszTimeScale[nUnit]);
         sResult = acBuffer;
      }

      return sResult;
   }

   // Point the ambient, zoom, spread, time-scale and orbit-trail sliders and
   // their readouts at the tab's viewport. Setting a slider's value raises its
   // Change event; m_bRefresh keeps that echo from writing the slider's stepped
   // value back into the viewport (a fabric-authored value between steps stays
   // exact).
   void RefreshViewportSliders ()
   {
      SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

      SNEEZE::VIEWPORT* pViewport = Viewport ();

      m_pViewport_Shown = pViewport;

      if (pViewport  &&  m_pAmbientInput  &&  m_pZoomInput  &&  m_pSpreadInput  &&  m_pTimeScaleInput  &&  m_pTrailInput)
      {
         float fAmbient     = pViewport->Ambient ();
         float fZoom        = pViewport->Zoom ();
         float fSpread      = pViewport->Spread ();
         float fTimeScale   = pViewport->TimeScale ();
         float fTrailLength = pViewport->TrailLength ();

         m_fAmbient     = fAmbient;
         m_fZoom        = fZoom;
         m_fSpread      = fSpread;
         m_fTimeScale   = fTimeScale;
         m_fTrailLength = fTrailLength;

         m_bRefresh = true;
         m_pAmbientInput  ->SetAttribute ("value", fAmbient);
         m_pZoomInput     ->SetAttribute ("value", Scale_Position (fZoom));
         m_pSpreadInput   ->SetAttribute ("value", fSpread);
         m_pTimeScaleInput->SetAttribute ("value", TimeScale_Position (fTimeScale));
         m_pTrailInput    ->SetAttribute ("value", fTrailLength);
         m_bRefresh = false;

         m_pAmbientValue  ->SetInnerRML (FormatReadout (fAmbient));
         m_pZoomValue     ->SetInnerRML (FormatScale (fZoom));
         m_pSpreadValue   ->SetInnerRML (FormatReadout (fSpread));
         m_pTimeScaleValue->SetInnerRML (FormatTimeScale (fTimeScale));
         m_pTrailValue    ->SetInnerRML (FormatReadout (fTrailLength));
      }
   }

   // True while the sliders show pViewport and its current values.
   bool IsShown (SNEEZE::VIEWPORT* pViewport) const
   {
      bool bResult = (pViewport == m_pViewport_Shown);

      if (bResult  &&  pViewport)
         bResult = (pViewport->Ambient () == m_fAmbient  &&  pViewport->Zoom () == m_fZoom  &&  pViewport->Spread () == m_fSpread  &&  pViewport->TimeScale () == m_fTimeScale  &&  pViewport->TrailLength () == m_fTrailLength);

      return bResult;
   }

   // The tab's simulated time on the Time Scale title line: UTC in the middle,
   // e.g. "2027-01-01 00:00:00 UTC", and MTC on the right, e.g. "25.5.1
   // 00:78:80 MTC". The elements are only rewritten when a shown second
   // changes; true if they were.
   bool RefreshTime ()
   {
      bool              bResult   = false;
      SNEEZE::VIEWPORT* pViewport = Viewport ();

      if (m_pTimeValue  &&  m_pMtcValue  &&  pViewport)
      {
         int64_t                ttNow = pViewport->Time ();
         std::string            sTime = SNEEZE::VIEWPORT::Time_Format (ttNow);
         std::string            sMtc  = ECLIPS3::Text_From_Mt (ECLIPS3::Mt_From_Tt (ttNow));
         std::string::size_type nDot  = sMtc.rfind ('.');

         if (nDot != std::string::npos)
            sMtc.erase (nDot);

         if (sTime != m_sTime  ||  sMtc != m_sMtc)
         {
            SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

            std::string sShown = sTime;
            size_t      nPos   = sShown.find ('T');

            if (nPos != std::string::npos)
               sShown[nPos] = ' ';
            if (!sShown.empty ()  &&  sShown.back () == 'Z')
               sShown.replace (sShown.size () - 1, 1, " UTC");

            m_pTimeValue->SetInnerRML (sShown);
            m_pMtcValue ->SetInnerRML (sMtc + " MTC");
            m_sTime = sTime;
            m_sMtc  = sMtc;
            bResult = true;
         }
      }

      return bResult;
   }

   // Called every frame. While the window is shown, re-sync the sliders when
   // the tab in front, or a value they show, has changed since they were set
   // (a tab switch, a fabric load, the zoom and speed keys), keep the
   // simulated time current, and draw the window only when something shown
   // changed.
   void Refresh ()
   {
      if (m_Window.IsVisible ())
      {
         bool bChanged = false;

         if (APPNATIVE::GetInstance ()->MovementScale () != m_fSpeed)
         {
            RefreshSpeedSlider ();
            bChanged = true;
         }

         if (!IsShown (Viewport ()))
         {
            RefreshViewportSliders ();
            bChanged = true;
         }

         if (RefreshTime ())
            bChanged = true;

         if (bChanged)
            m_Window.Render ();
      }
   }

   void DefaultsNote (const std::string& sNote)
   {
      SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

      if (m_pDefaultsNote)
         m_pDefaultsNote->SetInnerRML (sNote);
   }

   // Save the tab's ambient, zoom, spread, time scale and trail length as the
   // user's defaults: written to settings.json and handed to the engine, which
   // uses them for any fabric that does not author its own.
   void SaveDefaults ()
   {
      SNEEZE::VIEWPORT* pViewport = Viewport ();

      if (pViewport)
      {
         SNEEZE::ENGINE*              pEngine = pViewport->Engine ();
         SNEEZE::ENGINE::USER_DEFAULT Default;
         SNEEZE::ENGINE::CONFIG       Config;

         Default.bAmbient     = true;
         Default.fAmbient     = pViewport->Ambient ();
         Default.bZoom        = true;
         Default.fZoom        = pViewport->Zoom ();
         Default.bSpread      = true;
         Default.fSpread      = pViewport->Spread ();
         Default.bTimeScale   = true;
         Default.fTimeScale   = pViewport->TimeScale ();
         Default.bTrailLength = true;
         Default.fTrailLength = pViewport->TrailLength ();

         APPNATIVE::GetInstance ()->User_Default (Default);

         pEngine->GetConfig (Config);
         Config.Default = Default;
         pEngine->SetConfig (Config);

         DefaultsNote ("Saved.");
      }
   }

   // Forget the user's saved defaults, put the tab's ambient, zoom, spread,
   // time scale, trail length, scene lights and clock back to what its fabric
   // gives, else the built-in defaults (the clock to now), and put the
   // movement speed back to its default.
   void ResetDefaults ()
   {
      SNEEZE::VIEWPORT* pViewport = Viewport ();

      if (pViewport)
      {
         SNEEZE::ENGINE*        pEngine = pViewport->Engine ();
         SNEEZE::ENGINE::CONFIG Config;

         APPNATIVE::GetInstance ()->User_Default (SNEEZE::ENGINE::USER_DEFAULT ());

         pEngine->GetConfig (Config);
         Config.Default = SNEEZE::ENGINE::USER_DEFAULT ();
         pEngine->SetConfig (Config);

         pViewport->Context ()->Scene ()->Presentation_Reset ();
      }

      APPNATIVE::GetInstance ()->MovementScale (APP::kMovementScaleDefault);

      RefreshSpeedSlider ();
      RefreshViewportSliders ();
      DefaultsNote ("Reset.");
   }

   void SaveHome ()
   {
      std::string sNew (m_pHomeInput->GetAttribute<Rml::String> ("value", "").c_str ());

      size_t nFirst = sNew.find_first_not_of (" \t\r\n");
      size_t nLast  = sNew.find_last_not_of  (" \t\r\n");

      if (nFirst != std::string::npos)
      {
         std::string sTrimmed = sNew.substr (nFirst, nLast - nFirst + 1);

         APPNATIVE::GetInstance ()->SettingToJSON ()["homepage"] = sTrimmed;
         m_pHomeValue->SetInnerRML (UTILS::Escape (sTrimmed));
      }

      EndHomeEdit ();
   }

   // Close the Home Page editor and show the stored address again: Cancel
   // and Escape call it alone, SaveHome after storing the edit.
   void EndHomeEdit ()
   {
      m_pHomeValue->SetClass ("hidden", false);
      m_pHomeInput->SetClass ("hidden", true);
      m_pBtnCancel->SetClass ("hidden", true);
      m_pBtnChange->SetInnerRML ("Change");
      m_bEditing = false;
   }

   static bool OnLayout (void* pUserData)
   {
      return static_cast<Impl*> (pUserData)->TimeFit ();
   }

   // The width of an element's text on one line.
   static float TextWidth (Rml::Element* pElement)
   {
      return static_cast<float> (Rml::ElementUtilities::GetStringWidth (pElement, pElement->GetInnerRML ()));
   }

   // Run after each layout, before the window is drawn. The Time Scale title
   // line keeps the UTC time centred: it drops the MTC time when the title
   // and the MTC time do not both fit beside it, then the UTC time when the
   // title alone does not. True if what it shows changed.
   bool TimeFit ()
   {
      float fSide      = (m_pTimeRow->GetBox ().GetSize ().x - TextWidth (m_pTimeValue)) / 2.0f;
      bool  bUtc       = (TextWidth (m_pTimeTitle) <= fSide);
      bool  bMtc       = (bUtc  &&  TextWidth (m_pMtcValue) <= fSide);
      bool  bUtc_Shown = !m_pTimeValue->IsClassSet ("hidden");
      bool  bMtc_Shown = !m_pMtcValue->IsClassSet ("no-room");
      bool  bResult    = (bUtc != bUtc_Shown  ||  bMtc != bMtc_Shown);

      if (bResult)
      {
         m_pTimeValue->SetClass ("hidden",  !bUtc);
         m_pMtcValue ->SetClass ("hidden",  !bUtc);
         m_pMtcValue ->SetClass ("no-room", !bMtc);
      }

      return bResult;
   }

   // A slider the user moves writes to the tab in front and records what that
   // tab now holds, so Refresh does not mistake the write for an outside
   // change and move the slider under the pointer.
   void ProcessEvent (Rml::Event& Event) override
   {
      Rml::Element*     pElement  = Event.GetCurrentElement ();
      SNEEZE::VIEWPORT* pViewport = (m_bRefresh ? nullptr : Viewport ());

      if (Event.GetId () == Rml::EventId::Change  &&  pElement == m_pSpeedInput)
      {
         float fScale = Scale_Value (Event.GetParameter<float> ("value", 0.0f));

         if (!m_bRefresh)
         {
            APPNATIVE::GetInstance ()->MovementScale (fScale);
            m_fSpeed = APPNATIVE::GetInstance ()->MovementScale ();
         }

         m_pSpeedValue->SetInnerRML (FormatScale (fScale));
      }
      else if (Event.GetId () == Rml::EventId::Change  &&  pElement == m_pAmbientInput)
      {
         float fAmbient = Event.GetParameter<float> ("value", 0.0f);

         if (pViewport)
         {
            pViewport->Ambient (fAmbient);
            m_fAmbient = pViewport->Ambient ();
            DefaultsNote ("");
         }

         m_pAmbientValue->SetInnerRML (FormatReadout (fAmbient));
      }
      else if (Event.GetId () == Rml::EventId::Change  &&  pElement == m_pZoomInput)
      {
         float fZoom = Scale_Value (Event.GetParameter<float> ("value", 0.0f));

         if (pViewport)
         {
            pViewport->Zoom (fZoom);
            m_fZoom = pViewport->Zoom ();
            DefaultsNote ("");
         }

         m_pZoomValue->SetInnerRML (FormatScale (fZoom));
      }
      else if (Event.GetId () == Rml::EventId::Change  &&  pElement == m_pSpreadInput)
      {
         float fSpread = Event.GetParameter<float> ("value", SNEEZE::VIEWPORT::SPREAD_MAX);

         if (pViewport)
         {
            pViewport->Spread (fSpread);
            m_fSpread = pViewport->Spread ();
            DefaultsNote ("");
         }

         m_pSpreadValue->SetInnerRML (FormatReadout (fSpread));
      }
      else if (Event.GetId () == Rml::EventId::Change  &&  pElement == m_pTimeScaleInput)
      {
         float fTimeScale = TimeScale_Value (Event.GetParameter<float> ("value", 1.0f));

         if (pViewport)
         {
            pViewport->TimeScale (fTimeScale);
            m_fTimeScale = pViewport->TimeScale ();
            DefaultsNote ("");
         }

         m_pTimeScaleValue->SetInnerRML (FormatTimeScale (fTimeScale));
      }
      else if (Event.GetId () == Rml::EventId::Change  &&  pElement == m_pTrailInput)
      {
         float fTrailLength = Event.GetParameter<float> ("value", SNEEZE::VIEWPORT::TRAIL_LENGTH_MAX);

         if (pViewport)
         {
            pViewport->TrailLength (fTrailLength);
            m_fTrailLength = pViewport->TrailLength ();
            DefaultsNote ("");
         }

         m_pTrailValue->SetInnerRML (FormatReadout (fTrailLength));
      }
      else if (Event.GetId () == Rml::EventId::Click)
      {
         if (pElement == m_pNavStartup)
         {
            ActivateNav (m_pNavStartup);
         }
         else if (pElement == m_pNavMovement)
         {
            ActivateNav (m_pNavMovement);
         }
         else if (pElement == m_pNavAbout)
         {
            ActivateNav (m_pNavAbout);
         }
         else if (pElement == m_pBtnDefaults)
         {
            SaveDefaults ();
         }
         else if (pElement == m_pBtnReset)
         {
            ResetDefaults ();
         }
         else if (pElement == m_pBtnChange)
         {
            if (m_bEditing)
            {
               SaveHome ();
            }
            else
            {
               m_pHomeInput->SetAttribute ("value", HomeUrl ());
               m_pHomeValue->SetClass ("hidden", true);
               m_pHomeInput->SetClass ("hidden", false);
               m_pBtnCancel->SetClass ("hidden", false);
               m_pBtnChange->SetInnerRML ("Save");
               m_bEditing = true;
               m_pHomeInput->Focus ();
            }
         }
         else if (pElement == m_pBtnCancel)
         {
            EndHomeEdit ();
         }
      }
      else if (Event.GetId () == Rml::EventId::Keydown  &&  m_bEditing)
      {
         int nKey = Event.GetParameter<int> ("key_identifier", 0);

         if (nKey == Rml::Input::KI_RETURN)
            SaveHome ();
         else if (nKey == Rml::Input::KI_ESCAPE)
            EndHomeEdit ();
      }
   }

   RMLUI_SDL     m_Window;

   Rml::Element* m_pNavStartup;
   Rml::Element* m_pNavMovement;
   Rml::Element* m_pNavAbout;
   Rml::Element* m_pPanelStartup;
   Rml::Element* m_pPanelMovement;
   Rml::Element* m_pPanelAbout;
   Rml::Element* m_pHomeValue;
   Rml::Element* m_pHomeInput;
   Rml::Element* m_pBtnChange;
   Rml::Element* m_pBtnCancel;
   Rml::Element* m_pSpeedInput;
   Rml::Element* m_pSpeedValue;
   Rml::Element* m_pAmbientInput;
   Rml::Element* m_pAmbientValue;
   Rml::Element* m_pZoomInput;
   Rml::Element* m_pZoomValue;
   Rml::Element* m_pSpreadInput;
   Rml::Element* m_pSpreadValue;
   Rml::Element* m_pTimeScaleInput;
   Rml::Element* m_pTimeScaleValue;
   Rml::Element* m_pTimeRow;
   Rml::Element* m_pTimeTitle;
   Rml::Element* m_pTimeValue;
   Rml::Element* m_pMtcValue;
   Rml::Element* m_pTrailInput;
   Rml::Element* m_pTrailValue;
   Rml::Element* m_pBtnDefaults;
   Rml::Element* m_pBtnReset;
   Rml::Element* m_pDefaultsNote;
   std::string   m_sTime;
   std::string   m_sMtc;
   bool          m_bEditing;
   bool          m_bRefresh;
   void*         m_pOwner;

   ISETTINGS_HOST*   m_pHost;

   // What the sliders show: the viewport and its values when they were last
   // set (Refresh compares against them) and the movement speed.
   SNEEZE::VIEWPORT* m_pViewport_Shown;
   float             m_fSpeed;
   float             m_fAmbient;
   float             m_fZoom;
   float             m_fSpread;
   float             m_fTimeScale;
   float             m_fTrailLength;
};

/*******************************************************************************************************************************
**                                                     SETTINGS_RML                                                          **
*******************************************************************************************************************************/

SETTINGS_RML::SETTINGS_RML () :
   m_pImpl (new Impl ())
{
}

SETTINGS_RML::~SETTINGS_RML ()
{
   delete m_pImpl;
   m_pImpl = nullptr;
}

bool SETTINGS_RML::Initialize ()  { return m_pImpl->Initialize (); }

void SETTINGS_RML::Show ()        {        m_pImpl->m_Window.Show (); }

void SETTINGS_RML::SetOwner (void* hOwner)      { m_pImpl->m_pOwner = hOwner; }
void SETTINGS_RML::Host (ISETTINGS_HOST* pHost) { m_pImpl->m_pHost = pHost; }

void SETTINGS_RML::Tick ()  { m_pImpl->Refresh (); }
