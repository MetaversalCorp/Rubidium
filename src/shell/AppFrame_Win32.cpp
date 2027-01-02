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

#include "resource.h"
#include "Brand.h"
#include "logger/ILogger.h"
#include "inspector/InspectorRml.h"
#include "shell/WinUtils.h"
#include "AppFrameTab.h"

using namespace RUBIDIUM;

static constexpr char* g_szLogLevels[LOGGER::kLOGLEVEL_COUNT] = { "trace", "info", "warning", "error", "off" };

static constexpr int IDM_LOG_TRACE        = 0x0210;
static constexpr int IDM_LOG_INFO         = 0x0211;
static constexpr int IDM_LOG_WARNING      = 0x0212;
static constexpr int IDM_LOG_ERROR        = 0x0213;
static constexpr int IDM_LOG_OFF          = 0x0214;

// Set this to 0 to remove the fake shadow painting
#define WIN32_FAKE_SHADOW_HEIGHT 1
// The offset of the 2 rectangles of the maximized window button
#define WIN32_MAXIMIZED_RECTANGLE_OFFSET 2

#define TAB_MAX_COUNT                                      24
typedef struct
{
   RECT                                rcClose;
   RECT                                rcMaximize;
   RECT                                rcMinimize;
   RECT                                rcMenu;
}
TITLEBAR_RECTS;

static constexpr COLORREF crShadow                          = RGB (100, 100, 100);

static constexpr COLORREF crToolbarBknd                     = RGB (255, 255, 255);
static constexpr COLORREF crTitlebarBknd                    = RGB (211, 227, 253);
static constexpr COLORREF crTitlebarTabHover                = RGB (170, 199, 255);
static constexpr COLORREF crCanvasBknd                      = RGB (252, 252, 252);
static constexpr COLORREF crTitlebarBtnHover                = RGB (210, 212, 215);
static constexpr COLORREF crTitlebarBtnCloseHover           = RGB (204,   0,   0);
static constexpr COLORREF rcTitlebarItem_On                 = RGB ( 33,  33,  33);
static constexpr COLORREF rcTitlebarItem_Off                = RGB (127, 127, 127);
static constexpr COLORREF rcTitlebarBtnClose_On             = RGB (255, 255, 255);

/*******************************************************************************************************************************
**                                                      Class: APPFRAME_NATIVE::Impl                                          **
***************************************************************************************************************************** */

class APPFRAME_NATIVE::Impl
{
public:
   enum eHOVERBTN
   {
      kHOVERBTN_None,
      kHOVERBTN_Minimize,
      kHOVERBTN_Maximize,
      kHOVERBTN_Close,
      kHOVERBTN_Menu
   };

   enum eHOVERTAB
   {
      kHOVERTAB_None,
      kHOVERTAB_BtnAdd,
      kHOVERTAB_BtnClose,
      kHOVERTAB_BtnReload,
      kHOVERTAB_Body
   };

   enum eGDIPEN
   {
      kGDIPEN_TitlebarBorder_Off,
      kGDIPEN_TitlebarBorder_On,
      kGDIPEN_TitlebarItem_On,
      kGDIPEN_TitlebarItem_Off,
      kGDIPEN_TitlebarClose_On,

      kGDIPEN_COUNT
   };

   enum eGDIBRUSH
   {
      kGDIBRUSH_ToolbarBknd,
      kGDIBRUSH_TitlebarBknd,
      kGDIBRUSH_CanvasBknd,
      kGDIBRUSH_TitlebarBtnHover,
      kGDIBRUSH_TitlebarBtnCloseHover,
      kGDIBRUSH_TitlebarTabHover,
      kGDIBRUSH_TitlebarItem_On,
      kGDIBRUSH_TitlebarItem_Off,

      kGDIBRUSH_COUNT
   };

   HPEN        m_ahPens[kGDIPEN_COUNT];
   HBRUSH      m_ahBrush[kGDIBRUSH_COUNT];

public:
   Impl (APPFRAME_NATIVE* pAppFrame, HINSTANCE hInst, LOGGER* pLogger, SNEEZE::ENGINE* pSneeze) :
      m_pAppFrame (pAppFrame),
      m_hInst (hInst),
      m_pLogger (pLogger),
      m_pSneeze (pSneeze),
      m_hWnd (HWND_DESKTOP),
      m_eHoverBtn (kHOVERBTN_None),
      m_eHoverTab (kHOVERTAB_None),
      m_nTabIx_Hover (-1),
      m_nTabIx_Active (-1),
      m_nTabCount (0),
      m_hPopupMenu (NULL),
      m_hLogLevelMenu (NULL),
      m_bClickActivates (false),
      m_nTabIx_Press (-1),
      m_eSession (SNEEZE::CONTEXT::kSESSION_PERSISTENT)
   {
      COLORREF acrGDIPen[kGDIPEN_COUNT] =
      {
         crTitlebarBknd,
         crToolbarBknd,
         rcTitlebarItem_On,
         rcTitlebarItem_Off,
         rcTitlebarBtnClose_On
      };

      COLORREF acrGDIBrush[kGDIBRUSH_COUNT] =
      {
         crToolbarBknd,
         crTitlebarBknd,
         crCanvasBknd,
         crTitlebarBtnHover,
         crTitlebarBtnCloseHover,
         crTitlebarTabHover,
         rcTitlebarItem_On,
         rcTitlebarItem_Off,
      };

      for (int n = 0; n < TAB_MAX_COUNT; n++)
         m_pAppFrameTab[n] = nullptr;

      for (int n = 0; n < kGDIPEN_COUNT; n++)
         m_ahPens[n] = (HPEN)CreatePen (PS_SOLID, 1, acrGDIPen[n]);

      for (int n = 0; n < kGDIBRUSH_COUNT; n++)
         m_ahBrush[n] = (HBRUSH)CreateSolidBrush (acrGDIBrush[n]);
   }

   ~Impl ()
   {
      for (int n = 0; n < m_nTabCount; n++)
         delete m_pAppFrameTab[n];

      if (m_hLogLevelMenu != NULL)
         DestroyMenu (m_hLogLevelMenu);

      if (m_hPopupMenu != NULL)
         DestroyMenu (m_hPopupMenu);

      for (int n = 0; n < kGDIPEN_COUNT; n++)
         DeleteObject (m_ahPens[n]);

      for (int n = 0; n < kGDIBRUSH_COUNT; n++)
         DeleteObject (m_ahBrush[n]);
   }

   bool Init (HWND hWnd)
   {
      SNEEZE::ENGINE::CONFIG Config;
      bool                   bConsole = APPNATIVE::GetInstance ()->Storage_Get (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "developer.console", false).get<bool> ();

      m_pSneeze->GetConfig (Config);

      m_hWnd = hWnd;

      FrameTabAdd (m_sUrl_Launch);

      m_hLogLevelMenu = CreatePopupMenu ();
      AppendMenuA (m_hLogLevelMenu, MF_STRING, IDM_LOG_TRACE, "Trace");
      AppendMenuA (m_hLogLevelMenu, MF_STRING, IDM_LOG_INFO, "Info");
      AppendMenuA (m_hLogLevelMenu, MF_STRING, IDM_LOG_WARNING, "Warning");
      AppendMenuA (m_hLogLevelMenu, MF_STRING, IDM_LOG_ERROR, "Error");
      AppendMenuA (m_hLogLevelMenu, MF_SEPARATOR, 0, nullptr);
      AppendMenuA (m_hLogLevelMenu, MF_STRING, IDM_LOG_OFF, "Off");

      m_hPopupMenu = CreatePopupMenu ();
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_WINDOW_PERSISTENT, "New Window");
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_WINDOW_TRANSITORY, "New Incognito Window");
      AppendMenuA (m_hPopupMenu, MF_SEPARATOR, 0, nullptr);
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_SETTINGS, "Settings");
      AppendMenuA (m_hPopupMenu, MF_POPUP, (UINT_PTR)m_hLogLevelMenu, "Log Level");
      AppendMenuA (m_hPopupMenu, MF_SEPARATOR, 0, nullptr);
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_INSPECTOR_RML, "Inspector\tF12");
      AppendMenuA (m_hPopupMenu, MF_SEPARATOR, 0, nullptr);
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_DEVELOPER_WINDOW,       "Show Developer Console");
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_DEVELOPER_GUIDES_ORBIT, "Show Orbit Guides");
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_DEVELOPER_GUIDES_BODY,  "Show Body Guides");
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_DEVELOPER_LABELS_BODY,  "Show Body Labels");
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_DEVELOPER_HUD,          "Show HUD");
      AppendMenuA (m_hPopupMenu, MF_SEPARATOR, 0, nullptr);
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_RELEASE_NOTES, "Release Notes");
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_CHECK_UPDATE, "Check for Updates");
      AppendMenuA (m_hPopupMenu, MF_SEPARATOR, 0, nullptr);
      AppendMenuA (m_hPopupMenu, MF_STRING, IDM_EXIT, "Exit");

      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_WINDOW,       bConsole             ? MF_CHECKED : MF_UNCHECKED);
      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_GUIDES_ORBIT, Config.bGuides_Orbit ? MF_CHECKED : MF_UNCHECKED);
      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_GUIDES_BODY,  Config.bGuides_Body  ? MF_CHECKED : MF_UNCHECKED);
      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_LABELS_BODY,  Config.bLabels_Body  ? MF_CHECKED : MF_UNCHECKED);
      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_HUD,          Config.bHud          ? MF_CHECKED : MF_UNCHECKED);

      UpdateLogLevelMenu ();

      return true;
   }

   /*******************************************************************************************************************************
   **                                                   Impl                                                                     **
   *******************************************************************************************************************************/

   void ProcessInput ()
   {
      if (!m_asUrl_Pending.empty ())
      {
         std::vector<std::string> asUrl;

         asUrl.swap (m_asUrl_Pending);

         for (const std::string& sUrl : asUrl)
         {
            if (m_nTabCount < TAB_MAX_COUNT)
               FrameTabAdd (sUrl);
            else if (m_nTabIx_Active >= 0)
               Navigate (sUrl);
         }

         InvalidateRect (m_hWnd, nullptr, FALSE);
      }

      if (m_nTabIx_Active >= 0 && m_nTabCount > 0)
         m_pAppFrameTab[m_nTabIx_Active]->ProcessInput ();

      for (int n = 0; n < m_nTabCount; n++)
      {
         m_pAppFrameTab[n]->Tick ();

         if (m_pAppFrameTab[n]->TabHud ()->Changed_Take ())
         {
            RECT rcTitlebar = GetTitleBarRect (m_hWnd);

            m_pAppFrameTab[n]->Icon_Clear ();

            if (n == m_nTabIx_Active)
               SetWindowTextW (m_hWnd, m_pAppFrameTab[n]->Title ().c_str ());

            InvalidateRect (m_hWnd, &rcTitlebar, FALSE);
         }
      }
   }

   bool IsWindowMax (HWND hWnd)
   {
      bool bResult = false;
      WINDOWPLACEMENT WindowPlacement = { 0 };

      WindowPlacement.length = sizeof (WINDOWPLACEMENT);
      if (GetWindowPlacement (hWnd, &WindowPlacement))
      {
         bResult = (WindowPlacement.showCmd == SW_SHOWMAXIMIZED);
      }

      return bResult;
   }

   void SetMenuItemState (HMENU menu, MENUITEMINFO* menuItemInfo, UINT uItem, bool bEnabled)
   {
      menuItemInfo->fState = bEnabled ? MF_ENABLED : MF_DISABLED;
      SetMenuItemInfo (menu, uItem, false, menuItemInfo);
   }

   RECT GetTitleBarRect (HWND hWnd)
   {
      RECT rcClient;
      SIZE szTitlebar = { 0 };
      const int nVerticalBorders = 2 + 6;
      HTHEME hTheme = OpenThemeData (hWnd, L"WINDOW");

      GetThemePartSize (hTheme, NULL, WP_CAPTION, CS_ACTIVE, NULL, TS_TRUE, &szTitlebar);
      CloseThemeData (hTheme);

      UINT uDpi = GetDpiForWindow (hWnd);

      int nTBHeight = WINUTILS::ScaleDpiEx (szTitlebar.cy, uDpi) + nVerticalBorders;

      GetClientRect (hWnd, &rcClient);
      rcClient.bottom = rcClient.top + nTBHeight;

      if (IsWindowMax (hWnd))
      {
         int nCYFrame = GetSystemMetricsForDpi (SM_CYFRAME, uDpi);

         rcClient.top    -= nCYFrame;
         rcClient.bottom -= nCYFrame;
      }

      return rcClient;
   }

   RECT GetFakeShadowRect (HWND hWnd)
   {
      RECT rcClient;

      GetClientRect (hWnd, &rcClient);
      rcClient.bottom = rcClient.top + WIN32_FAKE_SHADOW_HEIGHT;

      return rcClient;
   }

   TITLEBAR_RECTS TBGetRects (HWND hWnd, const RECT* prcTB)
   {
      TITLEBAR_RECTS TBRects;

      int nBtnWidth = WINUTILS::ScaleDpi (hWnd, 47);

      TBRects.rcClose = *prcTB;
      TBRects.rcClose.top += WIN32_FAKE_SHADOW_HEIGHT;

      TBRects.rcClose.left        = TBRects.rcClose.right - nBtnWidth;
      TBRects.rcMaximize          = TBRects.rcClose;
      TBRects.rcMaximize.left    -= nBtnWidth;
      TBRects.rcMaximize.right   -= nBtnWidth;
      TBRects.rcMinimize          = TBRects.rcMaximize;
      TBRects.rcMinimize.left    -= nBtnWidth;
      TBRects.rcMinimize.right   -= nBtnWidth;
      TBRects.rcMenu              = TBRects.rcMinimize;
      TBRects.rcMenu.left        -= nBtnWidth;
      TBRects.rcMenu.right       -= nBtnWidth;

      return TBRects;
   }

   // The logo of the fabric the tab is on, which has the name in it, else its icon,
   // if it has one, and its name.
   void DrawTabLabel (HDC hdc, HTHEME hTheme, RECT rcLabel, UINT uDpi, APPFRAMETAB_NATIVE* pTab, const DTTOPTS& Options)
   {
      bool  bLogo   = !pTab->TabHud ()->Logo ().empty ();
      int   nHeight = WINUTILS::ScaleDpiEx (bLogo ? 18 : 16, uDpi);
      int   nWidth  = 0;
      HICON hIcon   = pTab->Icon (nHeight, nWidth);

      if (hIcon)
      {
         int nSaved = SaveDC (hdc);

         IntersectClipRect (hdc, rcLabel.left, rcLabel.top, rcLabel.right, rcLabel.bottom);
         DrawIconEx (hdc, rcLabel.left, rcLabel.top + (rcLabel.bottom - rcLabel.top - nHeight) / 2, hIcon, nWidth, nHeight, 0, NULL, DI_NORMAL);
         RestoreDC (hdc, nSaved);

         rcLabel.left += nWidth + WINUTILS::ScaleDpiEx (6, uDpi);
      }

      if (!bLogo  ||  !hIcon)
         DrawThemeTextEx (hTheme, hdc, 0, 0, pTab->Title ().c_str (), -1, DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, &rcLabel, &Options);
   }

   void DrawTabReloadGlyph (HDC hdc, const RECT& rcBtn)
   {
      static const WCHAR s_wszReload[] = { 0xE72C, 0 };     // Refresh, in the system's symbol font

      UINT  uDpi  = GetDpiForWindow (m_hWnd);
      RECT  rc    = rcBtn;
      HFONT hFont = CreateFontW (-WINUTILS::ScaleDpiEx (10, uDpi), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe MDL2 Assets");

      HGDIOBJ  hfntOld = SelectObject (hdc, hFont);
      int      nBkMode = SetBkMode    (hdc, TRANSPARENT);
      COLORREF crOld   = SetTextColor (hdc, RGB (0, 0, 0));

      DrawTextW (hdc, s_wszReload, 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

      SetTextColor (hdc, crOld);
      SetBkMode    (hdc, nBkMode);
      SelectObject (hdc, hfntOld);
      DeleteObject (hFont);
   }

   void DrawMenuGlyph (HDC hdc, const RECT& rcBtn, HBRUSH hBrush)
   {
      UINT uDpi  = GetDpiForWindow (m_hWnd);
      int  nDot  = WINUTILS::ScaleDpiEx (2, uDpi);
      int  nStep = WINUTILS::ScaleDpiEx (5, uDpi);
      int  nX    = (rcBtn.left + rcBtn.right - nDot) / 2;
      int  nY    = (rcBtn.top + rcBtn.bottom - nDot) / 2;

      for (int n = -1; n <= 1; n++)
      {
         RECT rcDot = { nX, nY + n * nStep, nX + nDot, nY + n * nStep + nDot };

         FillRect (hdc, &rcDot, hBrush);
      }
   }

   void DrawTabCloseGlyph (HDC hdc, const RECT& rcBtn)
   {
      UINT  uDpi       = GetDpiForWindow (m_hWnd);
      int   nGlyphHalf = WINUTILS::ScaleDpiEx (4, uDpi);
      int   nThick     = WINUTILS::ScaleDpiEx (1, uDpi); // + 1;
      POINT ptCenter   = { (rcBtn.left + rcBtn.right) / 2, (rcBtn.top + rcBtn.bottom) / 2 };

      HPEN hPen    = CreatePen (PS_SOLID, nThick, RGB (0, 0, 0));

      HPEN hPenOld = (HPEN)SelectObject (hdc, hPen);
      {
         MoveToEx (hdc, ptCenter.x - nGlyphHalf,     ptCenter.y - nGlyphHalf, NULL);
         LineTo   (hdc, ptCenter.x + nGlyphHalf + 1, ptCenter.y + nGlyphHalf + 1);

         MoveToEx (hdc, ptCenter.x + nGlyphHalf,     ptCenter.y - nGlyphHalf, NULL);
         LineTo   (hdc, ptCenter.x - nGlyphHalf - 1, ptCenter.y + nGlyphHalf + 1);
      }
      SelectObject (hdc, hPenOld);

      DeleteObject (hPen);
   }

   // The reload button is the front tab's, and is empty when there is no room.
   void TabComputeLayout (RECT* aprcTab_Body, RECT* aprcTab_BtnClose, RECT &rcTab_BtnReload, RECT &rcTab_BtnAdd)
   {
      UINT uDpi = GetDpiForWindow (m_hWnd);

      RECT rcTitlebar = GetTitleBarRect (m_hWnd);
      TITLEBAR_RECTS TBRects = TBGetRects (m_hWnd, &rcTitlebar);

      int nLeftPad            = WINUTILS::ScaleDpiEx (  6, uDpi);   // Padding for Left Margin
      int nWidth_BtnAdd       = WINUTILS::ScaleDpiEx ( 36, uDpi);   // Width for Add Button
      int nWidth_TabPad       = WINUTILS::ScaleDpiEx (  4, uDpi);   // Pad After Tab
      int nTopMargin          = WINUTILS::ScaleDpiEx (  4, uDpi) + WIN32_FAKE_SHADOW_HEIGHT;  // Tab Top Margin
      int strip_bottom_inset  = WINUTILS::ScaleDpiEx (  2, uDpi);
      int min_tab_width       = WINUTILS::ScaleDpiEx ( 72, uDpi);
      int max_tab_width       = WINUTILS::ScaleDpiEx (196, uDpi);
      int close_slot          = WINUTILS::ScaleDpiEx ( 22, uDpi);
      int tab_overlap         = WINUTILS::ScaleDpiEx (  1, uDpi);

      int strip_top = rcTitlebar.top + nTopMargin;
      int strip_bottom = rcTitlebar.bottom - strip_bottom_inset;

      int usable_left = rcTitlebar.left + nLeftPad;
      int usable_right = TBRects.rcMenu.left - nWidth_TabPad - nWidth_BtnAdd - nLeftPad;
      int usable_width = usable_right - usable_left;
      if (usable_width < min_tab_width)
      {
         usable_width = min_tab_width;
      }

      int tab_width = min_tab_width;
      if (m_nTabCount > 0)
      {
         tab_width = usable_width / m_nTabCount;
         if (tab_width > max_tab_width)
         {
            tab_width = max_tab_width;
         }
         if (tab_width < min_tab_width)
         {
            tab_width = min_tab_width;
         }
      }

      SetRectEmpty (&rcTab_BtnReload);

      int cursor_x = usable_left;
      int tab_iz;
      for (tab_iz = 0; tab_iz < m_nTabCount; tab_iz++)
      {
         aprcTab_Body[tab_iz].left = cursor_x;
         aprcTab_Body[tab_iz].top = strip_top;
         aprcTab_Body[tab_iz].right = cursor_x + tab_width;
         aprcTab_Body[tab_iz].bottom = strip_bottom;

         aprcTab_BtnClose[tab_iz] = aprcTab_Body[tab_iz];
         aprcTab_BtnClose[tab_iz].left = aprcTab_Body[tab_iz].right - close_slot;

         if (tab_iz == m_nTabIx_Active  &&  tab_width >= WINUTILS::ScaleDpiEx (110, uDpi))
         {
            rcTab_BtnReload       = aprcTab_BtnClose[tab_iz];
            rcTab_BtnReload.left  -= close_slot;
            rcTab_BtnReload.right -= close_slot;
         }

         cursor_x += tab_width - tab_overlap;
      }

      rcTab_BtnAdd.left     = cursor_x + nWidth_TabPad;
      rcTab_BtnAdd.top      = strip_top;
      rcTab_BtnAdd.right    = rcTab_BtnAdd.left + nWidth_BtnAdd;
      rcTab_BtnAdd.bottom   = strip_bottom;

      for (; tab_iz < TAB_MAX_COUNT; tab_iz++)
      {
         SetRectEmpty (&aprcTab_Body[tab_iz]);
         SetRectEmpty (&aprcTab_BtnClose[tab_iz]);
      }
   }

   int GetTBHeight ()
   {
      RECT rcClient;
      HTHEME hTheme;
      SIZE sz = { 0 };
      const int nVerticalBorders = 2 + 6;

      if ((hTheme = OpenThemeData (m_hWnd, L"WINDOW")) != NULL)
      {
         GetThemePartSize (hTheme, NULL, WP_CAPTION, CS_ACTIVE, NULL, TS_TRUE, &sz);

         CloseThemeData (hTheme);
      }

      return WINUTILS::ScaleDpi (m_hWnd, sz.cy) + nVerticalBorders;
   }

   int GetContentTop ()
   {
      return GetTBHeight ();
   }

   void FrameTabActive (int nTabIx_Active, bool bHideOld)
   {
      if (nTabIx_Active != m_nTabIx_Active || !bHideOld)
      {
         if (bHideOld && m_nTabIx_Active >= 0)
         {
            m_pAppFrameTab[m_nTabIx_Active]->ViewportDetach ();
            m_pAppFrameTab[m_nTabIx_Active]->Show (false);
         }

         m_nTabIx_Active = nTabIx_Active;
         m_pAppFrameTab[m_nTabIx_Active]->Show (true);
         m_pAppFrameTab[m_nTabIx_Active]->NotifyChildReady (m_hWnd, true);
         m_pAppFrameTab[m_nTabIx_Active]->ViewportAttach ();
         SetWindowTextW (m_hWnd, m_pAppFrameTab[m_nTabIx_Active]->Title ().c_str ());
         SetFocus (m_hWnd);
      }
   }

   void FrameTabAdd (const std::string& sUrl = "")
   {
      RECT rcClient, rcTitlebar;

      if (m_nTabCount < TAB_MAX_COUNT)
      {
         m_pAppFrameTab[m_nTabCount] = new APPFRAMETAB_NATIVE (m_hInst, m_pLogger, m_pSneeze);

         rcTitlebar = GetTitleBarRect (m_hWnd);
         GetClientRect (m_hWnd, &rcClient);

         m_pAppFrameTab[m_nTabCount]->Init (m_hWnd, 0, GetContentTop (), (rcClient.right - rcClient.left), (rcClient.bottom - rcClient.top) - GetContentTop (), m_eSession, sUrl);

         FrameTabActive (m_nTabCount++, true);
      }
   }

   void FrameTabClose (int nTabIx)
   {
      bool bUpdateTab = (m_nTabIx_Active == nTabIx);

      if (m_nTabCount > 0)
      {
         delete m_pAppFrameTab[nTabIx];
         m_nTabCount--;

         for (int n = nTabIx; n < m_nTabCount; n++)
         {
            m_pAppFrameTab[n] = m_pAppFrameTab[n + 1];
         }

         if (m_nTabIx_Active > nTabIx)
         {
            m_nTabIx_Active--;
         }
         else if (m_nTabIx_Active >= m_nTabCount)
         {
            m_nTabIx_Active = m_nTabCount - 1;
         }

         if (m_nTabCount > 0)
         {
            if (bUpdateTab)
               FrameTabActive (m_nTabIx_Active, false);
         }
         else
            PostMessageW (m_hWnd, WM_CLOSE, 0, 0);
      }
   }

   bool TabPointHitTest (POINT point, eHOVERTAB& eHoverTabNew, int& nTabIx_Hover)
   {
      RECT rcTitlebar = GetTitleBarRect (m_hWnd);
      bool hit_strip = false;
      eHoverTabNew = kHOVERTAB_None;
      nTabIx_Hover = -1;

      if (point.y >= rcTitlebar.top && point.y < rcTitlebar.bottom)
      {
         TITLEBAR_RECTS TBRects = TBGetRects (m_hWnd, &rcTitlebar);
         if (!PtInRect (&TBRects.rcMenu, point) && !PtInRect (&TBRects.rcMinimize, point) && !PtInRect (&TBRects.rcMaximize, point) && !PtInRect (&TBRects.rcClose, point))
         {
            RECT aprcTab_Body[TAB_MAX_COUNT];
            RECT aprcTab_BtnClose[TAB_MAX_COUNT];
            RECT reload_button_rect = { 0 };
            RECT add_button_rect = { 0 };
            TabComputeLayout (aprcTab_Body, aprcTab_BtnClose, reload_button_rect, add_button_rect);

            if (PtInRect (&add_button_rect, point))
            {
               eHoverTabNew = kHOVERTAB_BtnAdd;
               hit_strip = true;
            }
            else
            {
               int tab_iz;
               for (tab_iz = m_nTabCount - 1; tab_iz >= 0; tab_iz--)
               {
                  if (!PtInRect (&aprcTab_Body[tab_iz], point))
                  {
                     continue;
                  }

                  hit_strip      = true;
                  nTabIx_Hover   = tab_iz;
                  if (PtInRect (&aprcTab_BtnClose[tab_iz], point))
                  {
                     eHoverTabNew = kHOVERTAB_BtnClose;
                  }
                  else if (PtInRect (&reload_button_rect, point))
                  {
                     eHoverTabNew = kHOVERTAB_BtnReload;
                  }
                  else
                  {
                     eHoverTabNew = kHOVERTAB_Body;
                  }
                  break;
               }
            }
         }
      }

      return hit_strip;
   }

   void UpdateHoverState (POINT point)
   {
      eHOVERBTN eHoverBtn     = kHOVERBTN_None;
      eHOVERTAB eHoverTabNew  = kHOVERTAB_None;
      int       nTabIx_Hover  = -1;
      RECT rcTitlebar = GetTitleBarRect (m_hWnd);
      TITLEBAR_RECTS TBRects = TBGetRects (m_hWnd, &rcTitlebar);

      if (PtInRect (&TBRects.rcClose, point))
      {
         eHoverBtn = kHOVERBTN_Close;
      }
      else if (PtInRect (&TBRects.rcMinimize, point))
      {
         eHoverBtn = kHOVERBTN_Minimize;
      }
      else if (PtInRect (&TBRects.rcMaximize, point))
      {
         eHoverBtn = kHOVERBTN_Maximize;
      }
      else if (PtInRect (&TBRects.rcMenu, point))
      {
         eHoverBtn = kHOVERBTN_Menu;
      }

      TabPointHitTest (point, eHoverTabNew, nTabIx_Hover);

      if (eHoverBtn != m_eHoverBtn  ||  eHoverTabNew != m_eHoverTab  ||  nTabIx_Hover != m_nTabIx_Hover)
      {
         m_eHoverBtn    = eHoverBtn;
         m_eHoverTab    = eHoverTabNew;
         m_nTabIx_Hover = nTabIx_Hover;

         InvalidateRect (m_hWnd, &rcTitlebar, FALSE);
      }
   }

   void ShowEllipsisMenu ()
   {
      SNEEZE::ENGINE::CONFIG Config;
      RECT                   rcTitlebar = GetTitleBarRect (m_hWnd);
      RECT                   rcMenu     = TBGetRects (m_hWnd, &rcTitlebar).rcMenu;
      POINT                  ptMenu     = { rcMenu.right, rcMenu.bottom };

      m_pSneeze->GetConfig (Config);

      // The HUD can be turned on and off in its own settings as well.
      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_HUD, Config.bHud ? MF_CHECKED : MF_UNCHECKED);
      UpdateLogLevelMenu ();

      ClientToScreen (m_hWnd, &ptMenu);

      TrackPopupMenu (m_hPopupMenu, TPM_RIGHTALIGN | TPM_TOPALIGN, ptMenu.x, ptMenu.y, 0, m_hWnd, nullptr);
   }

   void UpdateLogLevelMenu ()
   {
      LOGGER::eLOGLEVEL Level = m_pAppFrame->m_pLogger->LogLevel ();

      CheckMenuItem (m_hLogLevelMenu, IDM_LOG_TRACE,     (Level == LOGGER::kLOGLEVEL_Trace)   ? MF_CHECKED : MF_UNCHECKED);
      CheckMenuItem (m_hLogLevelMenu, IDM_LOG_INFO,      (Level == LOGGER::kLOGLEVEL_Info)    ? MF_CHECKED : MF_UNCHECKED);
      CheckMenuItem (m_hLogLevelMenu, IDM_LOG_WARNING,   (Level == LOGGER::kLOGLEVEL_Warning) ? MF_CHECKED : MF_UNCHECKED);
      CheckMenuItem (m_hLogLevelMenu, IDM_LOG_ERROR,     (Level == LOGGER::kLOGLEVEL_Error)   ? MF_CHECKED : MF_UNCHECKED);
      CheckMenuItem (m_hLogLevelMenu, IDM_LOG_OFF,       (Level == LOGGER::kLOGLEVEL_Off)     ? MF_CHECKED : MF_UNCHECKED);
   }

   void SetLogLevel (LOGGER::eLOGLEVEL Level)
   {
      m_pAppFrame->m_pLogger->LogLevel (Level);

      APPNATIVE::GetInstance ()->Storage_Set (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "logger.level", g_szLogLevels[Level]);
   }

   void ToggleInspector ()
   {
      if (m_nTabIx_Active >= 0 && m_nTabIx_Active < m_nTabCount)
         m_pAppFrameTab[m_nTabIx_Active]->ToggleInspector ();
   }

   // The browser's settings are in the HUD of the tab in front.
   void ShowSettings ()
   {
      if (m_nTabIx_Active >= 0  &&  m_nTabIx_Active < m_nTabCount)
         m_pAppFrameTab[m_nTabIx_Active]->TabHud ()->Settings_Open ();
   }

   // The drawer, with the cursor in its URL box.
   void ShowAddress ()
   {
      if (m_nTabIx_Active >= 0  &&  m_nTabIx_Active < m_nTabCount)
      {
         SetFocus (m_hWnd);
         m_pAppFrameTab[m_nTabIx_Active]->TabHud ()->Address_Open ();
      }
   }

   void ToggleMenu ()
   {
      if (m_nTabIx_Active >= 0  &&  m_nTabIx_Active < m_nTabCount)
         m_pAppFrameTab[m_nTabIx_Active]->TabHud ()->Menu_Toggle ();
   }

   void ShowReleaseNotes ()
   {
      APPNATIVE::GetInstance ()->ShowReleaseNotes ((void*) m_hWnd);
   }

   void Reload (bool bReset)
   {
      if (m_nTabIx_Active >= 0 && m_nTabIx_Active < m_nTabCount)
         m_pAppFrameTab[m_nTabIx_Active]->Reload (bReset);
   }

   void DeveloperWindow ()
   {
      bool bConsole = APPNATIVE::GetInstance ()->Storage_Get (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "developer.console", false).get<bool> ();

      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_WINDOW, !bConsole ? MF_CHECKED : MF_UNCHECKED);

      APPNATIVE::GetInstance ()->Storage_Set (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "developer.console", !bConsole);
   }

   void DeveloperGuidesOrbit ()
   {
      SNEEZE::ENGINE::CONFIG Config;

      m_pSneeze->GetConfig (Config);

      Config.bGuides_Orbit = !Config.bGuides_Orbit;

      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_GUIDES_ORBIT, Config.bGuides_Orbit ? MF_CHECKED : MF_UNCHECKED);

      m_pSneeze->SetConfig (Config);
   }

   void DeveloperGuidesBody ()
   {
      SNEEZE::ENGINE::CONFIG Config;

      m_pSneeze->GetConfig (Config);

      Config.bGuides_Body = !Config.bGuides_Body;

      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_GUIDES_BODY, Config.bGuides_Body ? MF_CHECKED : MF_UNCHECKED);

      m_pSneeze->SetConfig (Config);
   }

   void DeveloperLabelsBody ()
   {
      SNEEZE::ENGINE::CONFIG Config;

      m_pSneeze->GetConfig (Config);

      Config.bLabels_Body = !Config.bLabels_Body;

      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_LABELS_BODY, Config.bLabels_Body ? MF_CHECKED : MF_UNCHECKED);

      m_pSneeze->SetConfig (Config);
   }

   void DeveloperHud ()
   {
      SNEEZE::ENGINE::CONFIG Config;

      m_pSneeze->GetConfig (Config);

      Config.bHud = !Config.bHud;

      CheckMenuItem (m_hPopupMenu, IDM_DEVELOPER_HUD, Config.bHud ? MF_CHECKED : MF_UNCHECKED);

      m_pSneeze->SetConfig (Config);
   }

   void UpdateCheck ()
   {
      APPNATIVE::GetInstance ()->CheckForUpdate ();
   }

   /*******************************************************************************************************************************
   **                                       WIN32 Messages                                                                       **
   ***************************************************************************************************************************** */

   LRESULT onNCCalcSize (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;

      if (wParam != 0)
      {
         bDefWndProc = false;

         UINT uDpi = GetDpiForWindow (m_hWnd);

         int frame_x = GetSystemMetricsForDpi (SM_CXFRAME, uDpi);
         int frame_y = GetSystemMetricsForDpi (SM_CYFRAME, uDpi);
         int padding = GetSystemMetricsForDpi (SM_CXPADDEDBORDER, uDpi);

         NCCALCSIZE_PARAMS* params = (NCCALCSIZE_PARAMS*)lParam;
         RECT* rcRequested = params->rgrc;

         rcRequested->right -= frame_x + padding;
         rcRequested->left += frame_x + padding;
         rcRequested->bottom -= frame_y + padding;

         if (IsWindowMax (m_hWnd))
         {
            rcRequested->top += frame_y + padding;
         }
      }

      return lResult;
   }

   LRESULT onActivate (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;

      RECT rc = GetTitleBarRect (m_hWnd);
      InvalidateRect (m_hWnd, &rc, FALSE);

      if (LOWORD (wParam) != WA_INACTIVE)
      {
         m_pAppFrame->m_pController->Window_OnFocus (m_pAppFrame);
      }
      else
      {
         m_pAppFrame->m_pController->Window_OnBlur (m_pAppFrame);
      }

      return lResult;
   }

   LRESULT onNCHitTest (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;
      LRESULT lHit = DefWindowProcW (m_hWnd, WM_NCHITTEST, wParam, lParam);
      UINT uDpi;
      int nFrameY, nPadding;
      POINT cursor_point = { 0 };
      eHOVERTAB eHoverTab = kHOVERTAB_None;
      int       nTabIx_Hover = -1;

      bDefWndProc = false;

      switch (lHit)
      {
      case HTNOWHERE:
      case HTRIGHT:
      case HTLEFT:
      case HTTOPLEFT:
      case HTTOP:
      case HTTOPRIGHT:
      case HTBOTTOMRIGHT:
      case HTBOTTOM:
      case HTBOTTOMLEFT:
         lResult = lHit;
         break;

      default:
         uDpi = GetDpiForWindow (m_hWnd);

         int nFrameY = GetSystemMetricsForDpi (SM_CYFRAME, uDpi);
         int nPadding = GetSystemMetricsForDpi (SM_CXPADDEDBORDER, uDpi);

         cursor_point.x = GET_X_LPARAM (lParam);
         cursor_point.y = GET_Y_LPARAM (lParam);
         ScreenToClient (m_hWnd, &cursor_point);

         RECT rcTitleBar = GetTitleBarRect (m_hWnd);
         TITLEBAR_RECTS TBRects = TBGetRects (m_hWnd, &rcTitleBar);

         if (PtInRect (&TBRects.rcMaximize, cursor_point))
         {
            lResult = HTMAXBUTTON;
         }
         else if (PtInRect (&TBRects.rcMenu, cursor_point))
         {
            lResult = HTCLIENT;
         }
         else if (!IsWindowMax (m_hWnd) && cursor_point.y > 0 && cursor_point.y < nFrameY + nPadding)
         {
            lResult = HTTOP;
         }
         else if (cursor_point.y < rcTitleBar.bottom)
         {
            lResult = HTCAPTION;

            if (m_nTabCount > 0)
            {
               if (TabPointHitTest (cursor_point, eHoverTab, nTabIx_Hover))
               {
                  lResult = HTCLIENT;
               }
            }
         }
         else lResult = HTCLIENT;
         break;
      }

      return lResult;
   }

   LRESULT onPaint (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;
      RECT rcIcon;
      PAINTSTRUCT ps;
      HPEN     hpenOld, hpenOld2;
      HBRUSH   hbrOld;
      RECT rcClient, rcTmp;
      bool bIsMaxHover;

      HWND hForeground = GetForegroundWindow ();
      bool bFocus = (hForeground == m_hWnd) || (hForeground != NULL && IsChild (m_hWnd, hForeground));

      UINT uDpi = GetDpiForWindow (m_hWnd);

      HDC hdc = BeginPaint (m_hWnd, &ps);

      GetClientRect (m_hWnd, &rcClient);
      RECT rcTitleBar = GetTitleBarRect (m_hWnd);

      rcTmp = rcClient;
      rcTmp.top = rcTitleBar.bottom;
      FillRect (hdc, &rcTmp, m_ahBrush[kGDIBRUSH_CanvasBknd]);

      FillRect (hdc, &rcTitleBar, m_ahBrush[kGDIBRUSH_TitlebarBknd]);

      HTHEME hTheme = OpenThemeData (m_hWnd, L"WINDOW");

      TITLEBAR_RECTS TBRects = TBGetRects (m_hWnd, &rcTitleBar);

      int icon_dimension = WINUTILS::ScaleDpiEx (10, uDpi);
      int corner_ellipse = WINUTILS::ScaleDpiEx (6, uDpi);

      // Caption buttons
      if (m_eHoverBtn == kHOVERBTN_Menu)
      {
         FillRect (hdc, &TBRects.rcMenu, m_ahBrush[kGDIBRUSH_TitlebarBtnHover]);
      }
      DrawMenuGlyph (hdc, TBRects.rcMenu, m_ahBrush[bFocus ? kGDIBRUSH_TitlebarItem_On : kGDIBRUSH_TitlebarItem_Off]);

      if (m_eHoverBtn == kHOVERBTN_Minimize)
      {
         FillRect (hdc, &TBRects.rcMinimize, m_ahBrush[kGDIBRUSH_TitlebarBtnHover]);
      }
      SetRect (&rcIcon, 0, 0, icon_dimension, 1);
      WINUTILS::RectCenterBox (rcIcon, TBRects.rcMinimize);
      FillRect (hdc, &rcIcon, m_ahBrush[bFocus ? kGDIBRUSH_TitlebarItem_On :kGDIBRUSH_TitlebarItem_Off]);

      bIsMaxHover = (m_eHoverBtn == kHOVERBTN_Maximize);
      if (bIsMaxHover)
      {
         FillRect (hdc, &TBRects.rcMaximize, m_ahBrush[kGDIBRUSH_TitlebarBtnHover]);
      }

      SetRect (&rcIcon, 0, 0, icon_dimension, icon_dimension);
      WINUTILS::RectCenterBox (rcIcon, TBRects.rcMaximize);

      hpenOld = (HPEN)SelectObject (hdc, m_ahPens[bFocus ? kGDIPEN_TitlebarItem_On : kGDIPEN_TitlebarItem_Off]);
      {
         hbrOld = (HBRUSH)SelectObject (hdc, GetStockObject (HOLLOW_BRUSH));
         {
            if (IsWindowMax (m_hWnd))
            {
               Rectangle (hdc, rcIcon.left + WIN32_MAXIMIZED_RECTANGLE_OFFSET, rcIcon.top - WIN32_MAXIMIZED_RECTANGLE_OFFSET, rcIcon.right + WIN32_MAXIMIZED_RECTANGLE_OFFSET, rcIcon.bottom - WIN32_MAXIMIZED_RECTANGLE_OFFSET);
               FillRect (hdc, &rcIcon, bIsMaxHover ? m_ahBrush[kGDIBRUSH_TitlebarBtnHover] : m_ahBrush[kGDIBRUSH_TitlebarBknd]);
            }
            Rectangle (hdc, rcIcon.left, rcIcon.top, rcIcon.right, rcIcon.bottom);

            if (m_eHoverBtn == kHOVERBTN_Close)
            {
               FillRect (hdc, &TBRects.rcClose, m_ahBrush[kGDIBRUSH_TitlebarBtnCloseHover]);
               hpenOld2 = (HPEN)SelectObject (hdc, m_ahPens[kGDIPEN_TitlebarClose_On]);
            }
            else hpenOld2 = NULL;

            SetRect (&rcIcon, 0, 0, icon_dimension, icon_dimension);
            WINUTILS::RectCenterBox (rcIcon, TBRects.rcClose);
            MoveToEx (hdc, rcIcon.left, rcIcon.top, NULL);
            LineTo (hdc, rcIcon.right + 1, rcIcon.bottom + 1);
            MoveToEx (hdc, rcIcon.left, rcIcon.bottom, NULL);
            LineTo (hdc, rcIcon.right + 1, rcIcon.top - 1);

            if (hpenOld2 != NULL)
            {
               SelectObject (hdc, hpenOld2);
            }
         }
         SelectObject (hdc, hbrOld);
      }
      SelectObject (hdc, hpenOld);

      LOGFONTW lf;
      HFONT hfntOld, hfntTheme;
      if (SystemParametersInfoForDpi (SPI_GETICONTITLELOGFONT, sizeof (lf), &lf, false, uDpi) != FALSE)
      {
         if ((hfntTheme = CreateFontIndirectW (&lf)) != NULL)
         {
            hfntOld = (HFONT)SelectObject (hdc, hfntTheme);
            {
               DTTOPTS draw_theme_options = { sizeof (draw_theme_options) };
               draw_theme_options.dwFlags = DTT_TEXTCOLOR;
               draw_theme_options.crText = bFocus ? rcTitlebarItem_On : rcTitlebarItem_Off;

               if (m_nTabCount > 0)
               {
                  RECT aprcTab_Body[TAB_MAX_COUNT];
                  RECT aprcTab_BtnClose[TAB_MAX_COUNT];
                  RECT rcBtnReload = { 0 };
                  RECT rcBtnAdd = { 0 };
                  TabComputeLayout (aprcTab_Body, aprcTab_BtnClose, rcBtnReload, rcBtnAdd);

                  int tab_iz;
                  for (tab_iz = 0; tab_iz < m_nTabCount; tab_iz++)
                  {
                     if (tab_iz == m_nTabIx_Active)
                     {
                        continue;
                     }

                     bool tab_hot = (m_nTabIx_Hover == tab_iz);

                     hpenOld = (HPEN)SelectObject (hdc, m_ahPens[kGDIPEN_TitlebarBorder_Off]);
                     {
                        hbrOld = (HBRUSH)SelectObject (hdc, m_ahBrush[tab_hot ? kGDIBRUSH_TitlebarTabHover : kGDIBRUSH_TitlebarBknd]);
                        {
                           RoundRect (hdc, aprcTab_Body[tab_iz].left, aprcTab_Body[tab_iz].top, aprcTab_Body[tab_iz].right, aprcTab_Body[tab_iz].bottom, corner_ellipse, corner_ellipse);
                        }
                        SelectObject (hdc, hbrOld);
                     }
                     SelectObject (hdc, hpenOld);

                     RECT label_rect = aprcTab_Body[tab_iz];
                     label_rect.right = aprcTab_BtnClose[tab_iz].left;
                     label_rect.left += WINUTILS::ScaleDpiEx (8, uDpi);
                     DrawTabLabel (hdc, hTheme, label_rect, uDpi, m_pAppFrameTab[tab_iz], draw_theme_options);

                     bool close_hot = (m_nTabIx_Hover == tab_iz && m_eHoverTab == kHOVERTAB_BtnClose);
                     if (close_hot)
                     {
                        FillRect (hdc, &aprcTab_BtnClose[tab_iz], m_ahBrush[kGDIBRUSH_TitlebarBtnHover]);
                     }

                     DrawTabCloseGlyph (hdc, aprcTab_BtnClose[tab_iz]);
                  }

                  if (m_nTabIx_Active >= 0 && m_nTabIx_Active < m_nTabCount)
                  {
                     hpenOld = (HPEN)SelectObject (hdc, m_ahPens[kGDIPEN_TitlebarBorder_On]);
                     {
                        hbrOld = (HBRUSH)SelectObject (hdc, m_ahBrush[kGDIBRUSH_ToolbarBknd]);
                        {
                           RoundRect (hdc, aprcTab_Body[m_nTabIx_Active].left, aprcTab_Body[m_nTabIx_Active].top, aprcTab_Body[m_nTabIx_Active].right, rcTitleBar.bottom/* + WINUTILS::ScaleDpiEx (2, uDpi)*/, corner_ellipse, corner_ellipse);
                        }
                        SelectObject (hdc, hbrOld);
                     }
                     SelectObject (hdc, hpenOld);

                     rcTmp = aprcTab_Body[m_nTabIx_Active];
                     rcTmp.right = IsRectEmpty (&rcBtnReload) ? aprcTab_BtnClose[m_nTabIx_Active].left : rcBtnReload.left;
                     rcTmp.left += WINUTILS::ScaleDpiEx (8, uDpi);
                     rcTmp.bottom = aprcTab_Body[m_nTabIx_Active].bottom;
                     DrawTabLabel (hdc, hTheme, rcTmp, uDpi, m_pAppFrameTab[m_nTabIx_Active], draw_theme_options);

                     if (m_nTabIx_Hover == m_nTabIx_Active && m_eHoverTab == kHOVERTAB_BtnClose)
                     {
                        FillRect (hdc, &aprcTab_BtnClose[m_nTabIx_Active], m_ahBrush[kGDIBRUSH_TitlebarBtnHover]);
                     }

                     if (!IsRectEmpty (&rcBtnReload))
                     {
                        if (m_eHoverTab == kHOVERTAB_BtnReload)
                           FillRect (hdc, &rcBtnReload, m_ahBrush[kGDIBRUSH_TitlebarBtnHover]);

                        DrawTabReloadGlyph (hdc, rcBtnReload);
                     }

                     DrawTabCloseGlyph (hdc, aprcTab_BtnClose[m_nTabIx_Active]);
                  }

                  if (m_eHoverTab == kHOVERTAB_BtnAdd)
                  {
                     FillRect (hdc, &rcBtnAdd, m_ahBrush[kGDIBRUSH_TitlebarBtnHover]);
                  }

                  int half = icon_dimension / 2;
                  int cx   = (rcBtnAdd.left + rcBtnAdd.right) / 2;
                  int cy   = (rcBtnAdd.top  + rcBtnAdd.bottom) / 2;

                  rcIcon.left   = cx - half;
                  rcIcon.top    = cy;
                  rcIcon.right  = cx + half + 1;
                  rcIcon.bottom = cy + 1;
                  FillRect (hdc, &rcIcon, m_ahBrush[bFocus ? kGDIBRUSH_TitlebarItem_On : kGDIBRUSH_TitlebarItem_Off]);

                  rcIcon.left   = cx;
                  rcIcon.top    = cy - half;
                  rcIcon.right  = cx + 1;
                  rcIcon.bottom = cy + half + 1;
                  FillRect (hdc, &rcIcon, m_ahBrush[bFocus ? kGDIBRUSH_TitlebarItem_On : kGDIBRUSH_TitlebarItem_Off]);
               }
            }
            SelectObject (hdc, hfntOld);

            DeleteObject (hfntTheme);
         }
      }

      CloseThemeData (hTheme);

      COLORREF crFakeTopShadow = bFocus ? crShadow : RGB ((GetRValue (crTitlebarBknd) + GetRValue (crShadow)) / 2, (GetGValue (crTitlebarBknd) + GetGValue (crShadow)) / 2, (GetBValue (crTitlebarBknd) + GetBValue (crShadow)) / 2);
      HBRUSH hbrFakeTopShadow = CreateSolidBrush (crFakeTopShadow);
      rcTmp = GetFakeShadowRect (m_hWnd);
      FillRect (hdc, &rcTmp, hbrFakeTopShadow);
      DeleteObject (hbrFakeTopShadow);

      EndPaint (m_hWnd, &ps);

      return lResult;
   }

   LRESULT onMouseMove (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;
      POINT   pt;

      if (m_nTabCount > 0)
      {
         pt.x = GET_X_LPARAM (lParam);
         pt.y = GET_Y_LPARAM (lParam);
         UpdateHoverState (pt);
         TrackLeave (TME_LEAVE);
      }

      return lResult;
   }

   // The canvas starts right under the tabs, and the mouse going there is not
   // reported here any other way.
   void TrackLeave (DWORD dwFlags)
   {
      TRACKMOUSEEVENT Track = { sizeof (TRACKMOUSEEVENT), dwFlags, m_hWnd, 0 };

      TrackMouseEvent (&Track);
   }

   LRESULT onMouseLeave (bool& bDefWndProc)
   {
      UpdateHoverState ({ -1, -1 });
      m_nTabIx_Press = -1;

      return 0;
   }

   // Only an inactive window gets this. A click that brings the window forward
   // by the tab already in front does no more than that.
   void onMouseActivate ()
   {
      POINT pt;
      RECT  rcTitlebar = GetTitleBarRect (m_hWnd);

      GetCursorPos   (&pt);
      ScreenToClient (m_hWnd, &pt);

      m_bClickActivates = (PtInRect (&rcTitlebar, pt) != FALSE);
   }

   LRESULT onLButtonDown (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;
      POINT point;
      eHOVERTAB eHoverTab = kHOVERTAB_None;
      int nTabIx_Hover = -1;
      bool bActivates = m_bClickActivates;

      m_bClickActivates = false;
      m_nTabIx_Press    = -1;

      if (m_nTabCount > 0)
      {
         point.x = GET_X_LPARAM (lParam);
         point.y = GET_Y_LPARAM (lParam);

         RECT           rcTitlebar = GetTitleBarRect (m_hWnd);
         TITLEBAR_RECTS TBRects    = TBGetRects (m_hWnd, &rcTitlebar);

         if (PtInRect (&TBRects.rcMenu, point))
         {
            ShowEllipsisMenu ();
            bDefWndProc = false;
         }
         else if (TabPointHitTest (point, eHoverTab, nTabIx_Hover))
         {
            if (eHoverTab == kHOVERTAB_BtnAdd)
            {
               FrameTabAdd ();
               InvalidateRect (m_hWnd, NULL, FALSE);
            }
            else if (eHoverTab == kHOVERTAB_BtnClose && nTabIx_Hover >= 0)
            {
               FrameTabClose (nTabIx_Hover);
               InvalidateRect (m_hWnd, NULL, FALSE);
            }
            else if (eHoverTab == kHOVERTAB_Body && nTabIx_Hover >= 0)
            {
               if (nTabIx_Hover != m_nTabIx_Active)
               {
                  FrameTabActive (nTabIx_Hover, true);
                  InvalidateRect (m_hWnd, NULL, FALSE);
               }
               else if (!bActivates)
                  m_nTabIx_Press = nTabIx_Hover;
            }
            else if (eHoverTab == kHOVERTAB_BtnReload)
               Reload (false);

            bDefWndProc = false;
         }
      }

      return lResult;
   }

   // The drawer opens when a click on the tab in front is finished, so that a press
   // can be the start of something else.
   LRESULT onLButtonUp (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      POINT     point        = { GET_X_LPARAM (lParam), GET_Y_LPARAM (lParam) };
      eHOVERTAB eHoverTab    = kHOVERTAB_None;
      int       nTabIx_Hover = -1;

      if (m_nTabIx_Press >= 0  &&  m_nTabIx_Press == m_nTabIx_Active  &&  TabPointHitTest (point, eHoverTab, nTabIx_Hover)  &&  eHoverTab == kHOVERTAB_Body  &&  nTabIx_Hover == m_nTabIx_Press)
      {
         ShowAddress ();
         bDefWndProc = false;
      }

      m_nTabIx_Press = -1;

      return 0;
   }

   // The canvas SDL child is WS_EX_NOACTIVATE, so clicks there never take
   // keyboard focus off whatever had it. PARENTNOTIFY fires for child button
   // downs -- pull focus back to the frame so that keys reach the viewport.
   LRESULT onParentNotify (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;
      UINT uEvent = LOWORD (wParam);

      if ((uEvent == WM_LBUTTONDOWN  ||  uEvent == WM_RBUTTONDOWN  ||  uEvent == WM_MBUTTONDOWN)  &&  GetFocus () != m_hWnd)
         SetFocus (m_hWnd);

      return lResult;
   }

   // The frame has the keyboard whenever the canvas does (above), so what is
   // typed into the HUD or a panel comes here.
   LRESULT onTyping (bool& bDefWndProc, UINT uMessage, WPARAM wParam)
   {
      if (m_nTabIx_Active >= 0  &&  m_nTabIx_Active < m_nTabCount)
      {
         if (m_pAppFrameTab[m_nTabIx_Active]->Typing (m_hWnd, uMessage, wParam))
            bDefWndProc = false;
      }

      return 0;
   }

   LRESULT onNCMouseMove (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;
      POINT point;

      if (m_nTabCount > 0)
      {
         GetCursorPos (&point);
         ScreenToClient (m_hWnd, &point);
         UpdateHoverState (point);
         TrackLeave (TME_LEAVE | TME_NONCLIENT);
      }

      return lResult;
   }

   LRESULT onNCLButtonDown (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;

      if (m_eHoverBtn != kHOVERBTN_None)
      {
         bDefWndProc = false;
      }

      return lResult;
   }

   LRESULT onNCLButtonUp (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;

      bDefWndProc = false;
      switch (m_eHoverBtn)
      {
      case kHOVERBTN_Close:           PostMessageW (m_hWnd, WM_CLOSE, 0, 0);                                break;
      case kHOVERBTN_Minimize:        ShowWindow (m_hWnd, SW_MINIMIZE);                                     break;
      case kHOVERBTN_Maximize:        ShowWindow (m_hWnd, IsWindowMax (m_hWnd) ? SW_NORMAL : SW_MAXIMIZE);  break;
      case kHOVERBTN_Menu:
      case kHOVERBTN_None:            bDefWndProc = true;                                                   break;
      }

      return lResult;
   }

   LRESULT onNCRButtonUp (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;

      if (wParam == HTCAPTION)
      {
         BOOL const isMaximized = IsZoomed (m_hWnd);
         MENUITEMINFO menu_item_info = { 0 };

         menu_item_info.cbSize = sizeof (menu_item_info);
         menu_item_info.fMask = MIIM_STATE;

         HMENU hMenu = GetSystemMenu (m_hWnd, false);
         SetMenuItemState (hMenu, &menu_item_info, SC_RESTORE, isMaximized);
         SetMenuItemState (hMenu, &menu_item_info, SC_MOVE, !isMaximized);
         SetMenuItemState (hMenu, &menu_item_info, SC_SIZE, !isMaximized);
         SetMenuItemState (hMenu, &menu_item_info, SC_MINIMIZE, true);
         SetMenuItemState (hMenu, &menu_item_info, SC_MAXIMIZE, !isMaximized);
         SetMenuItemState (hMenu, &menu_item_info, SC_CLOSE, true);

         WPARAM nMenuItemId = TrackPopupMenu (hMenu, TPM_RETURNCMD, GET_X_LPARAM (lParam), GET_Y_LPARAM (lParam), 0, m_hWnd, NULL);
         if (nMenuItemId != 0)
         {
            PostMessage (m_hWnd, WM_SYSCOMMAND, nMenuItemId, 0);
         }
      }

      return lResult;
   }

   LRESULT onSize (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;

      // Only the active tab is drawn, so only it follows the window while it sizes;
      // onExitSizeMove resizes every tab, and NotifyChildReady sizes a tab again
      // when it becomes active.
      if (m_nTabIx_Active >= 0)
         m_pAppFrameTab[m_nTabIx_Active]->Resize (m_hWnd);

      return lResult;
   }

   LRESULT onExitSizeMove (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;

      for (int n = 0; n < m_nTabCount; n++)
         m_pAppFrameTab[n]->Resize (m_hWnd);

      return lResult;
   }

   LRESULT onGetMinMaxInfo (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;
      MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);

      mmi->ptMinTrackSize.x = 600;
      mmi->ptMinTrackSize.y = 250;

      return lResult;
   }

   LRESULT onEraseBkgnd (bool& bDefWndProc, WPARAM wParam, LPARAM lParam)
   {
      LRESULT lResult = 0;

      return lResult;
   }

   void Navigate (const std::string& sUrl)
   {
      if (m_nTabIx_Active >= 0)
      {
         APPNATIVE::GetInstance ()->UrlHistory_Add (sUrl, m_eSession);
         m_pAppFrameTab[m_nTabIx_Active]->Url (sUrl);
      }
   }

   LRESULT onLaunch (bool& bDefWndProc)
   {
      if (IsIconic (m_hWnd))
         ShowWindow (m_hWnd, SW_RESTORE);

      SetForegroundWindow (m_hWnd);

      bDefWndProc = false;

      return 0;
   }

   // Any process on the desktop can send this, so only the form FileUrl
   // produces is taken. The tab opens from ProcessInput, outside the
   // sender's wait and outside any nested message loop.
   LRESULT onCopyData (bool& bDefWndProc, LPARAM lParam)
   {
      LRESULT               lResult         = FALSE;
      const COPYDATASTRUCT* pCopyDataStruct = reinterpret_cast<const COPYDATASTRUCT*> (lParam);

      if (pCopyDataStruct  &&  pCopyDataStruct->dwData == COPYDATA_LAUNCH)
      {
         bDefWndProc = false;

         if (pCopyDataStruct->lpData  &&  pCopyDataStruct->cbData > 0)
         {
            std::string sUrl (static_cast<const char*> (pCopyDataStruct->lpData), pCopyDataStruct->cbData);

            if (WINUTILS::IsFileUrl (sUrl))
            {
               m_asUrl_Pending.push_back (sUrl);

               onLaunch (bDefWndProc);
               PostMessageA (m_hWnd, WM_NULL, 0, 0);

               lResult = TRUE;
            }
         }
      }

      return lResult;
   }

public:
   APPFRAME_NATIVE*              m_pAppFrame;
   HINSTANCE                     m_hInst;
   HWND                          m_hWnd;
   LOGGER*                       m_pLogger;
   SNEEZE::ENGINE*               m_pSneeze;

   HMENU                         m_hPopupMenu;
   HMENU                         m_hLogLevelMenu;

   APPFRAMETAB_NATIVE*           m_pAppFrameTab[TAB_MAX_COUNT];
   int                           m_nTabCount;
   eHOVERBTN                     m_eHoverBtn;
   eHOVERTAB                     m_eHoverTab;
   int                           m_nTabIx_Hover;
   int                           m_nTabIx_Active;

   bool                          m_bClickActivates;   // the click being handled brought the window forward
   int                           m_nTabIx_Press;      // the tab in front, while a press on it may become a click, or -1

   SNEEZE::CONTEXT::eSESSION     m_eSession;
   std::string                   m_sUrl_Launch;
   std::vector<std::string>      m_asUrl_Pending;  // URLs later launches handed over, opened on the next ProcessInput
};

/*******************************************************************************************************************************
**                                                      Class: APPFRAME_NATIVE                                                **
***************************************************************************************************************************** */

APPFRAME_NATIVE::APPFRAME_NATIVE (IAPPWINDOW* pController, SNEEZE::ENGINE* pSneeze, LOGGER* pLogger) :
   APPFRAME (pController, pLogger),
   m_pImpl (new Impl (this, GetModuleHandleA (nullptr), pLogger, pSneeze))
{
}

APPFRAME_NATIVE::~APPFRAME_NATIVE ()
{
   delete m_pImpl;
}

void APPFRAME_NATIVE::Url_Launch (const std::string& sUrl)
{
   m_pImpl->m_sUrl_Launch = sUrl;
}

void* APPFRAME_NATIVE::Init (APPFRAME* pAppFrame_From, SNEEZE::CONTEXT::eSESSION eSession)
{
   int nX, nY, nWidth, nHeight;
   bool bMaximized;

   m_pImpl->m_eSession = eSession;

   m_pController->Window_OnCreate (this, pAppFrame_From, nX, nY, nWidth, nHeight, bMaximized);
   if (CreateWindowExA (WS_EX_APPWINDOW, PRODUCT_WINDOW_CLASS, PRODUCT_NAME, WS_THICKFRAME | WS_SYSMENU | WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_CLIPCHILDREN | WS_VISIBLE, nX, nY, nWidth, nHeight, nullptr, nullptr, m_pImpl->m_hInst, m_pImpl) != NULL)
   {
      if (bMaximized)
         ShowWindow (m_pImpl->m_hWnd, SW_MAXIMIZE);
   }

   return m_pImpl->m_hWnd;
}

void APPFRAME_NATIVE::ProcessInput ()
{
   m_pImpl->ProcessInput ();
}

void* APPFRAME_NATIVE::NativeWindow () const
{
   return m_pImpl->m_hWnd;
}

LRESULT CALLBACK APPFRAME_NATIVE::WndProc (HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
   bool bDefWndProc = true;
   LRESULT lResult = 0;
   APPFRAME_NATIVE::Impl* pImpl;

   if (message == WM_CREATE)
   {
      // This message is invoked during the call to CreateWindowExA, before it returns

      CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);

      pImpl = reinterpret_cast<APPFRAME_NATIVE::Impl*>(pCreate->lpCreateParams);

      SetWindowLongPtr (hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pImpl));

      if (pImpl->Init (hWnd))
      {
         SetWindowPos (hWnd, NULL, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
      }
      else lResult = -1;

      bDefWndProc = false;
   }
   else
   {
      pImpl = reinterpret_cast<APPFRAME_NATIVE::Impl*>(GetWindowLongPtr (hWnd, GWLP_USERDATA));
   }

   if (pImpl != nullptr)
   {
      switch (message)
      {
      case WM_DESTROY:
         SetWindowLongPtr (hWnd, GWLP_USERDATA, 0);
         pImpl->m_pAppFrame->m_pController->Window_OnDestroy (pImpl->m_pAppFrame);
         bDefWndProc = false;
         break;

      case WM_CLOSE:
         DestroyWindow (hWnd);
         bDefWndProc = false;
         break;

      case WM_NCCALCSIZE:           lResult = pImpl->onNCCalcSize      (bDefWndProc, wParam, lParam);         break;
      case WM_ACTIVATE:             lResult = pImpl->onActivate        (bDefWndProc, wParam, lParam);         break;
      case WM_NCHITTEST:            lResult = pImpl->onNCHitTest       (bDefWndProc, wParam, lParam);         break;
      case WM_PAINT:                lResult = pImpl->onPaint           (bDefWndProc, wParam, lParam);         break;
      case WM_MOUSEMOVE:            lResult = pImpl->onMouseMove       (bDefWndProc, wParam, lParam);         break;
      case WM_MOUSELEAVE:
      case WM_NCMOUSELEAVE:         lResult = pImpl->onMouseLeave      (bDefWndProc);                         break;
      case WM_MOUSEACTIVATE:                  pImpl->onMouseActivate   ();                                    break;
      case WM_LBUTTONDOWN:          lResult = pImpl->onLButtonDown     (bDefWndProc, wParam, lParam);         break;
      case WM_LBUTTONUP:            lResult = pImpl->onLButtonUp       (bDefWndProc, wParam, lParam);         break;
      case WM_PARENTNOTIFY:         lResult = pImpl->onParentNotify    (bDefWndProc, wParam, lParam);         break;
      case WM_NCMOUSEMOVE:          lResult = pImpl->onNCMouseMove     (bDefWndProc, wParam, lParam);         break;
      case WM_NCLBUTTONDOWN:        lResult = pImpl->onNCLButtonDown   (bDefWndProc, wParam, lParam);         break;
      case WM_NCLBUTTONUP:          lResult = pImpl->onNCLButtonUp     (bDefWndProc, wParam, lParam);         break;
      case WM_NCRBUTTONUP:          lResult = pImpl->onNCRButtonUp     (bDefWndProc, wParam, lParam);         break;
      case WM_SIZE:                 lResult = pImpl->onSize            (bDefWndProc, wParam, lParam);         break;
      case WM_EXITSIZEMOVE:         lResult = pImpl->onExitSizeMove    (bDefWndProc, wParam, lParam);         break;
      case WM_GETMINMAXINFO:        lResult = pImpl->onGetMinMaxInfo   (bDefWndProc, wParam, lParam);         break;
      case WM_ERASEBKGND:           lResult = pImpl->onEraseBkgnd      (bDefWndProc, wParam, lParam);         break;
      case WM_KEYDOWN:
      case WM_CHAR:
      case WM_IME_STARTCOMPOSITION: lResult = pImpl->onTyping          (bDefWndProc, message, wParam);        break;

      case WM_LAUNCH:               lResult = pImpl->onLaunch    (bDefWndProc);                               break;
      case WM_COPYDATA:             lResult = pImpl->onCopyData  (bDefWndProc, lParam);                      break;

      case WM_SETCURSOR:
         SetCursor (LoadCursor (NULL, IDC_ARROW));
         break;

      case WM_COMMAND:
         {
            int wmId = LOWORD (wParam);

            switch (wmId)
            {
            case IDM_WINDOW_PERSISTENT:
               pImpl->m_pAppFrame->m_pController->Window_OnNew (pImpl->m_pAppFrame, SNEEZE::CONTEXT::kSESSION_PERSISTENT);
               break;

            case IDM_WINDOW_TRANSITORY:
               pImpl->m_pAppFrame->m_pController->Window_OnNew (pImpl->m_pAppFrame, SNEEZE::CONTEXT::kSESSION_TRANSITORY);
               break;

            case IDM_LOG_TRACE:              pImpl->SetLogLevel (LOGGER::kLOGLEVEL_Trace);   break;
            case IDM_LOG_INFO:               pImpl->SetLogLevel (LOGGER::kLOGLEVEL_Info);    break;
            case IDM_LOG_WARNING:            pImpl->SetLogLevel (LOGGER::kLOGLEVEL_Warning); break;
            case IDM_LOG_ERROR:              pImpl->SetLogLevel (LOGGER::kLOGLEVEL_Error);   break;
            case IDM_LOG_OFF:                pImpl->SetLogLevel (LOGGER::kLOGLEVEL_Off);     break;

            case IDM_RELOAD:                 pImpl->Reload (false);                          break;
            case IDM_RELOAD_RESET:           pImpl->Reload (true);                           break;
            case IDM_ADDRESS:                pImpl->ShowAddress ();                          break;
            case IDM_MENU:                   pImpl->ToggleMenu ();                           break;

            case IDM_INSPECTOR_RML:          pImpl->ToggleInspector ();                      break;
            case IDM_RELEASE_NOTES:          pImpl->ShowReleaseNotes ();                     break;
            case IDM_SETTINGS:               pImpl->ShowSettings ();                         break;
            case IDM_DEVELOPER_WINDOW:       pImpl->DeveloperWindow ();                      break;
            case IDM_DEVELOPER_GUIDES_ORBIT: pImpl->DeveloperGuidesOrbit ();                 break;
            case IDM_DEVELOPER_GUIDES_BODY:  pImpl->DeveloperGuidesBody ();                  break;
            case IDM_DEVELOPER_LABELS_BODY:  pImpl->DeveloperLabelsBody ();                  break;
            case IDM_DEVELOPER_HUD:          pImpl->DeveloperHud ();                         break;
            case IDM_CHECK_UPDATE:           pImpl->UpdateCheck ();                          break;

            case IDM_EXIT:
               pImpl->m_pAppFrame->m_pController->Window_OnExit ();
               break;
            }
         }
         break;
      }
   }

   if (bDefWndProc)
      lResult = DefWindowProcW (hWnd, message, wParam, lParam);

   return lResult;
}
