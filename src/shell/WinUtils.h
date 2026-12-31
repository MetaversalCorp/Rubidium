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

#ifndef RUBIDIUM_SHELL_WINUTILS_H
#define RUBIDIUM_SHELL_WINUTILS_H

#include <string>

namespace RUBIDIUM
{
   class WINUTILS
   {
   public:
      static int ScaleDpi   (HWND hWnd, int nValue);
      static int ScaleDpiEx (int nValue, UINT uDpi);

      // UTF-8 face name of the current Windows UI font (lfMessageFont), DPI-aware.
      static std::string DefaultFontFamily (HWND hWnd = nullptr);

      // Installed font file name for a family (e.g. "segoeui.ttf"). Empty if not found.
      static std::string FontFilename (const std::string& sFontFamily);

      // Absolute UTF-8 path to the regular face of an installed family. Empty if not found.
      static std::string FontFilePath (const std::string& sFontFamily);

      // Percent-encoded file:// URL of a path, made absolute against the current directory. Empty if the path is unusable.
      static std::string FileUrl (const wchar_t* pPath);

      // True when sUrl has the form FileUrl produces.
      static bool IsFileUrl (const std::string& sUrl);

      static void SetMenuItemState (HMENU hMenu, UINT uItem, bool enabled);
      static void RectCenterBox (RECT& rcBox, const RECT& rcBound);
   };
}

#endif
