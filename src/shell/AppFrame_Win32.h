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
// Windows APPFRAME — native Win32 shell with custom dark-mode chrome.
// Does NOT use SDL for the top-level window (only the Canvas child
// surface does). Keeps the implementation isolated to Windows so
// every other platform's APPFRAME_NATIVE inherits from APPFRAME_SDL instead.

#ifndef RUBIDIUM_SHELL_APPFRAME_NATIVE_H
#define RUBIDIUM_SHELL_APPFRAME_NATIVE_H

namespace RUBIDIUM 
{ 
   class APPFRAME_NATIVE : public APPFRAME
   {
   public:
      APPFRAME_NATIVE (IAPPWINDOW* pController, SNEEZE::ENGINE* pSneeze, LOGGER* pLogger);
      ~APPFRAME_NATIVE () override;

      void  ProcessInput ()                                         override;
      void* NativeWindow () const                                    override;
      void* Init (APPFRAME* pAppFrame_From, SNEEZE::CONTEXT::eSESSION eSession = SNEEZE::CONTEXT::kSESSION_PERSISTENT) override;

      // The URL the first tab opens in place of the homepage. Set before Init ().
      void  Url_Launch (const std::string& sUrl);

      static LRESULT CALLBACK WndProc (HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

   private:
      void NotifyChildReady ();
      int  CanvasWidth ()  const;
      int  CanvasHeight () const;

   private:
      class Impl;
      Impl* m_pImpl;
   };
}

#endif // RUBIDIUM_SHELL_APPFRAME_NATIVE_H
