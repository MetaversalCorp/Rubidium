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
// Windows APPFRAME - native Win32 shell with custom dark-mode chrome.
// Does NOT use SDL for the top-level window (only the Canvas child
// surface does). Keeps the implementation isolated to Windows so
// every other platform's APPFRAME_NATIVE inherits from APPFRAME_SDL instead.

#include "inspector/InspectorRml.h"
#include "shell/TabHud.h"

#ifndef RUBIDIUM_SHELL_APPFRAMETAB_NATIVE_H
#define RUBIDIUM_SHELL_APPFRAMETAB_NATIVE_H

namespace RUBIDIUM 
{ 
   class APPFRAMETAB_NATIVE : public ITABHUD
   {
   public:
      APPFRAMETAB_NATIVE (HINSTANCE hInst, LOGGER* pLogger, SNEEZE::ENGINE* pSneeze);
      ~APPFRAMETAB_NATIVE ();

      bool Init (HWND hwndParent, int nX, int nY, int nWidth, int nHeight, SNEEZE::CONTEXT::eSESSION eSession, const std::string& sUrl = "");

      void NotifyChildReady (HWND hwndParent, bool bRaiseToTop = false);
      void Resize (HWND hwndParent);

      // ProcessInput is for the tab in front; Tick for every tab, after it. Tick
      // can replace the tab's context, and the viewport with it.
      void ProcessInput ();
      void Tick ();

      // A key, a character, or an input method starting, sent to the frame. True
      // when a text field in the HUD or the scene took it.
      bool Typing (HWND hwndParent, UINT uMessage, WPARAM wParam);

      void Show (bool bShow);

      void ViewportAttach ();
      void ViewportDetach ();

      void ToggleInspector ();

      // Accessors
      std::wstring        Title () const;      // the name of the fabric it is on
      TABHUD*             TabHud () const;

      // The fabric's logo at that height, else its icon, with the width it comes to,
      // or null when it has neither. Made the first time it is asked for, until
      // Icon_Clear.
      HICON Icon       (int nSize, int& nSize_Across);
      void  Icon_Clear ();
      SNEEZE::VIEWPORT*   Viewport () const;

      // Modifiers
      void Url    (const std::string& sUrl);
      void Reload (bool bReset);

   private: // ITABHUD
      void TabHud_Wake   () override;
      void TabHud_Go     (const std::string& sUrl) override;
      void TabHud_Reload () override;

   private:
      HINSTANCE                  m_hInst;
      LOGGER*                    m_pLogger;
      HWND                       m_hWndParent;
      SNEEZE::ENGINE*            m_pSneeze;
      INSPECTOR_RML*             m_pInspectorRml;
      CANVAS*                    m_pCanvas;
      SNEEZE::CONTEXT*           m_pContext;
      SNEEZE::VIEWPORT*          m_pViewport;
      SNEEZE::ICONTEXT*          m_pCtxHost;
      SNEEZE::IVIEWPORT*         m_pVPHost;
      TABHUD*                    m_pTabHud;
      SNEEZE::DESKTOP*           m_pDesktop;

      std::string                m_sUrl;
      SNEEZE::CONTEXT::eSESSION  m_eSession;
      bool                       m_bActive;
      int                        m_nCanvasPosY;
      wchar_t                    m_wcHigh;            // the first half of a character sent in two
      HICON                      m_hIcon;
      int                        m_nIconSize;         // what it was made for, or 0 when it has not been
      int                        m_nIconSize_Across;

      bool CreateContext (bool bReset = false);
      void DestroyContext ();
   };
}

#endif // RUBIDIUM_SHELL_APPFRAMETAB_NATIVE_H
