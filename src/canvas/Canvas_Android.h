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

#ifndef RUBIDIUM_CANVAS_CANVAS_NATIVE_H
#define RUBIDIUM_CANVAS_CANVAS_NATIVE_H

// Android native canvas implementation.
//
// On Android the canvas reuses the host SDL_Window from SDLActivity — no child
// window creation or reparenting. NativeWindowHandle() reads
// SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER for Filament/Vulkan. Compiled on
// Android only; CMake marks it HEADER_FILE_ONLY on other platforms.

namespace RUBIDIUM
{
   class CANVAS_NATIVE : public CANVAS
   {
   public:
      CANVAS_NATIVE (LOGGER* pLogger);
      ~CANVAS_NATIVE ();

      bool Initialize (void* pParentHandle, int nWidth, int nHeight) override;
      void SetVisible (bool bVisible)                                override;
   };
}

#endif // RUBIDIUM_CANVAS_CANVAS_NATIVE_H
