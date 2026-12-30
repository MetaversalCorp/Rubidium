#!/usr/bin/env bash
# Copyright 2026 Metaversal Corporation
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# Rewrite LC_LOAD_DYLIB entries in a universal macOS bundle so every arch slice
# points at @executable_path/<basename> for dylibs shipped in Contents/MacOS/.
# Universal fat binaries can retain per-slice absolute CI paths after a single
# install_name_tool -change (e.g. x86_64 vs arm64 Wasmtime install names).

set -euo pipefail

BIN="${1:?Rubidium binary path required}"
MACOS="$(dirname "$BIN")"

rewrite_one() {
   local f="$1"
   local pass=0
   while [ "$pass" -lt 6 ]
   do
      local changed=0
      while IFS= read -r dep
      do
         case "$dep" in
            /usr/lib/*|/System/*) continue ;;
            @executable_path/*|@rpath/*|@loader_path/*) continue ;;
         esac
         local name
         name="$(basename "$dep")"
         if [ ! -f "$MACOS/$name" ]
         then
            continue
         fi
         local target="@executable_path/$name"
         if [ "$dep" = "$target" ]
         then
            continue
         fi
         if install_name_tool -change "$dep" "$target" "$f" 2>/dev/null
         then
            changed=1
            echo "fix-macos-bundle-loads: $(basename "$f") $dep -> $target"
         fi
      done < <(otool -L "$f" | grep $'^\t' | sed 's/^\t//; s/ (compatibility version.*//')
      if [ "$changed" -eq 0 ]
      then
         break
      fi
      pass=$((pass + 1))
   done
}

rewrite_one "$BIN"
for dylib in "$MACOS"/*.dylib
do
   [ -f "$dylib" ] || continue
   rewrite_one "$dylib"
done
