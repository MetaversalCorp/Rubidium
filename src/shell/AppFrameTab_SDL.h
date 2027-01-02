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
// SDL per-tab state -- the cross-platform analogue of APPFRAMETAB_NATIVE
// (Win32). Owns one tab's CANVAS (Filament surface), Sneeze context +
// viewport, and RmlUi inspector. The Linux APPFRAME_SDL tab manager owns an
// array of these; on macOS / iOS / Android exactly one is created and its
// canvas reuses the host window directly.

#include "inspector/InspectorRml.h"
#include "shell/TabHud.h"

#include <SDL3/SDL_events.h>

#ifndef RUBIDIUM_SHELL_APPFRAMETAB_SDL_H
#define RUBIDIUM_SHELL_APPFRAMETAB_SDL_H

namespace RUBIDIUM
{
   class APPFRAMETAB_SDL : public ITABHUD
   {
   public:
      APPFRAMETAB_SDL (SNEEZE::ENGINE* pSneeze, LOGGER* pLogger);
      ~APPFRAMETAB_SDL ();

      // pParentNative is the reparent target: an X11 Window (cast to void*)
      // on Linux, or the host SDL_Window* on macOS / iOS / Android.
      bool Init (void* pParentNative, int nContentTop, int nWidth, int nHeight, SNEEZE::CONTEXT::eSESSION eSession);

      // ProcessInput is for the tab in front; Tick for every tab, after it. Tick
      // can replace the tab's context, and the viewport with it.
      void ProcessInput ();
      void Tick ();
      void Show (bool bShow);
      void Resize (int nWidth, int nHeight, int nContentTop);

      // Forward KEY_DOWN/KEY_UP to the canvas movement-key tracker.
      void ApplyMovementKeyEvent (SDL_Event& Event);

      // While blocked, per-frame canvas input is not forwarded to the viewport
      // (the 3D scene stops responding). Driven by APPFRAME_SDL::ProcessInput
      // to enforce modality of the "Release Notes" popup on backends where SDL
      // windowing modality is a no-op (e.g. Wayland).
      void BlockInput (bool bBlocked);

      void ViewportAttach ();
      void ViewportDetach ();

      void ToggleInspector ();

      // Accessors
      TABHUD*            TabHud () const;
      const std::string& Url   () const;
      CANVAS*            Canvas () const;
      SNEEZE::VIEWPORT*  Viewport () const;

      // Modifiers
      void Url    (const std::string& sUrl);
      void Reload (bool bReset);

   private: // ITABHUD
      void TabHud_Wake   () override;
      void TabHud_Go     (const std::string& sUrl) override;
      void TabHud_Reload () override;

   private:
      LOGGER*                    m_pLogger;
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
      bool                       m_bInputBlocked;
      int                        m_nContentTop;

      bool CreateContext (bool bReset = false);
      void DestroyContext ();
   };
}

#endif // RUBIDIUM_SHELL_APPFRAMETAB_SDL_H
