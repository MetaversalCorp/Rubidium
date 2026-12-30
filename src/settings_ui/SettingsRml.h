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
// SETTINGS_RML - cross-platform Chrome-style Settings window. Owns an
// RMLUI_SDL window via composition (same pattern as INSPECTOR_RML) so it
// registers with the central SDL event loop and inherits DPI/font handling.

#ifndef RUBIDIUM_SETTINGS_UI_SETTINGSRML_H
#define RUBIDIUM_SETTINGS_UI_SETTINGSRML_H

namespace SNEEZE
{
   class VIEWPORT;
}

namespace RUBIDIUM
{
   // The browser window a Settings window belongs to. Settings_Viewport is
   // the viewport of its tab in front, whose presentation values the sliders
   // show and adjust; null while that tab has none. Settings asks each time
   // it needs it, so a tab switch, reload or close never leaves it holding a
   // viewport that has gone.
   class ISETTINGS_HOST
   {
   public:
      virtual ~ISETTINGS_HOST () = default;

      virtual SNEEZE::VIEWPORT* Settings_Viewport () = 0;
   };

   class SETTINGS_RML
   {
   public:
      SETTINGS_RML ();
      ~SETTINGS_RML ();

      bool Initialize ();

      // Show, de-minimize and raise the window. It is modeless: the browser
      // window stays usable while it is open, and only its own close button
      // closes it.
      void Show ();

      // The browser window this one belongs to (native handle: an HWND on
      // Windows, the SDL_Window* elsewhere), brought back to the front when
      // Settings closes. Set before the first Show ().
      void SetOwner (void* hOwner);

      // Says which viewport the sliders show (see ISETTINGS_HOST). Set before
      // the first Show ().
      void Host (ISETTINGS_HOST* pHost);

      // Once per frame from the owning browser window: while the window is
      // shown, keeps the sliders on the tab in front and its current values
      // (a tab switch, a fabric load, the zoom and speed keys) and the
      // simulated-time readout current.
      void Tick ();

   private:
      class Impl;
      Impl* m_pImpl;
   };
} // namespace RUBIDIUM

#endif // RUBIDIUM_SETTINGS_UI_SETTINGSRML_H
