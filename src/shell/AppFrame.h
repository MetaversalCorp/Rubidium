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

#ifndef RUBIDIUM_SHELL_APPFRAME_H
#define RUBIDIUM_SHELL_APPFRAME_H

#define WM_LAUNCH                                         (WM_USER + 150)
#define COPYDATA_LAUNCH                                   0x4D534631   // WM_COPYDATA dwData: a file:// URL for the running instance to open

namespace RUBIDIUM 
{
   class APPFRAME
   {
   public:
      APPFRAME (IAPPWINDOW* pController, LOGGER* pLogger);
      virtual ~APPFRAME ();

      void Log (LOGGER::eLOGLEVEL Level, const std::string& sModule, const std::string& sMessage);

      virtual void  ProcessInput ()                                                                                             = 0;
      virtual void* NativeWindow () const                                                                                      = 0;
      virtual void* Init (APPFRAME* pAppFrame_From, SNEEZE::CONTEXT::eSESSION eSession = SNEEZE::CONTEXT::kSESSION_PERSISTENT) = 0;

      virtual void  ToggleInspector ()                                                                                          {}

   protected:
      IAPPWINDOW*                m_pController;
      LOGGER*                    m_pLogger;
   };
}
#endif // RUBIDIUM_SHELL_APPFRAME_H
