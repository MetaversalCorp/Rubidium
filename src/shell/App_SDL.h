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
// SDL-based platform entry (macOS, Linux, iOS, Android). Mirrors APPNATIVE on
// Windows: Meyers singleton, IAPPWINDOW callbacks in Impl, APP owns settings.

#ifndef RUBIDIUM_SHELL_APP_SDL_H
#define RUBIDIUM_SHELL_APP_SDL_H

#include "shell/App.h"

namespace RUBIDIUM
{
   class APPSDL : public APP
   {
   private:
      class Impl;
      Impl* m_pImpl;

   public:
      static APPSDL* GetInstance ();

      int Run () override;

      bool MovementKeysSuppressed () const override;

#ifdef __ANDROID__
      void* XrAndroidVm ()       const override;
      void* XrAndroidActivity () const override;
#endif

   private:
      APPSDL ();
      ~APPSDL ();

      static std::string ResolveAppDataPath ();

      APPSDL (const APPSDL&)            = delete;
      void operator= (const APPSDL&)     = delete;
   };
}

#ifndef RUBIDIUM_PLATFORM_WINDOWS
#define APPNATIVE APPSDL
#endif

#endif // RUBIDIUM_SHELL_APP_SDL_H
