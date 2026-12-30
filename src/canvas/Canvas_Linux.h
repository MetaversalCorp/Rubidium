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

// Linux-specific native canvas implementation.
//
// This translation unit is compiled on Linux only. It is listed in the MSVC
// project (msvc/Rubidium.vcxproj) as a <None> item so it shows up in the IDE
// for navigation, but is excluded from the Windows build. CMake keeps it in
// the source tree on every host and marks it HEADER_FILE_ONLY off-Linux.

namespace RUBIDIUM
{
   class CANVAS_NATIVE : public CANVAS
   {
   public:
      CANVAS_NATIVE (LOGGER* pLogger);
      ~CANVAS_NATIVE ();

      bool Initialize (void* pParentHandle, int nWidth, int nHeight) override;
      void SetVisible (bool bVisible)                                override;

   protected:
      void ApplyChildGeometry ()                                     override;
      void RaiseChild ()                                             override;
   };
}

#endif // RUBIDIUM_CANVAS_CANVAS_NATIVE_H
