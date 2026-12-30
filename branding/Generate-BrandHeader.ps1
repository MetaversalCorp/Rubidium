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
#
# Substitutes branding/Brand.h.in from branding/Product.cmake into -OutFile.
# Used by the hand-maintained MSVC PreBuildEvent (CMake uses configure_file).
# Writes the output only when the generated text differs, so a Sneeze rebuild
# (which still runs this PreBuildEvent) does not bump the header timestamp
# and force Brand.h consumers to recompile.

param (
   [Parameter (Mandatory = $true)]
   [string] $RepoRoot,
   [Parameter (Mandatory = $true)]
   [string] $OutFile
)

$ErrorActionPreference = 'Stop'

$cmake = Get-Content (Join-Path $RepoRoot 'branding\Product.cmake') -Raw
$template = Get-Content (Join-Path $RepoRoot 'branding\Brand.h.in') -Raw

function Get-ProductValue ([string] $Name)
{
   $pattern = 'set \(' + [regex]::Escape($Name) + '\s+"([^"]*)"\)'
   $match = [regex]::Match($cmake, $pattern)
   if (-not $match.Success)
   {
      throw "branding/Product.cmake is missing $Name"
   }
   $match.Groups[1].Value
}

$header = [regex]::Replace($template, '@(\w+)@', {
   param ($Match)
   Get-ProductValue $Match.Groups[1].Value
})

$outDir = Split-Path -Parent $OutFile
if (-not (Test-Path $outDir))
{
   New-Item -ItemType Directory -Force -Path $outDir | Out-Null
}

$bWrite = $true
if (Test-Path $OutFile)
{
   if ([IO.File]::ReadAllText($OutFile) -eq $header)
   {
      $bWrite = $false
   }
}
if ($bWrite)
{
   [IO.File]::WriteAllText($OutFile, $header)
}
