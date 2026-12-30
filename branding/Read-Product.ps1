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
# Dot-source from build scripts. Get-ProductIdentity returns Name / NameSetup
# from branding/Product.cmake.

function Get-ProductIdentity ([string] $RepoRoot)
{
   $cmake = Get-Content (Join-Path $RepoRoot 'branding\Product.cmake') -Raw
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

   [pscustomobject] @{
      Name      = Get-ProductValue 'PRODUCT_NAME'
      NameSetup = Get-ProductValue 'PRODUCT_NAME_SETUP'
      CdnUrl    = Get-ProductValue 'PRODUCT_CDN_URL'
   }
}
