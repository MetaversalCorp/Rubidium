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
// Linux APPFRAME — plain SDL3 shell. No overrides today; lives as a
// named subclass so X11 / Wayland-specific hooks have a natural home
// when we need them (clipboard integration, IME config, etc.).

#ifndef RUBIDIUM_SHELL_APPFRAME_NATIVE_H
#define RUBIDIUM_SHELL_APPFRAME_NATIVE_H

#include "AppFrame_SDL.h"

namespace RUBIDIUM {

class APPFRAME_NATIVE : public APPFRAME_SDL
{
public:
   using APPFRAME_SDL::APPFRAME_SDL;
};

} // namespace RUBIDIUM

#endif // RUBIDIUM_SHELL_APPFRAME_NATIVE_H
