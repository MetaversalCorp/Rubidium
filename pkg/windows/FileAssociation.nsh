; Copyright 2026 Metaversal Corporation
;
; Licensed under the Apache License, Version 2.0 (the "License");
; you may not use this file except in compliance with the License.
; You may obtain a copy of the License at
;
;     http://www.apache.org/licenses/LICENSE-2.0
;
; Unless required by applicable law or agreed to in writing, software
; distributed under the License is distributed on an "AS IS" BASIS,
; WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
; See the License for the specific language governing permissions and
; limitations under the License.
;
; Registers the product as the handler of .msf files. src/CMakeLists.txt
; defines FILEASSOC_PRODUCT, FILEASSOC_COMPANY and FILEASSOC_DESCRIPTION.

!include LogicLib.nsh

!define FILEASSOC_PROGID       "${FILEASSOC_PRODUCT}.msf"
!define FILEASSOC_EXE          "$INSTDIR\bin\${FILEASSOC_PRODUCT}.exe"
!define FILEASSOC_KEY_VENDOR   "Software\${FILEASSOC_COMPANY}"
!define FILEASSOC_KEY_PRODUCT  "${FILEASSOC_KEY_VENDOR}\${FILEASSOC_PRODUCT}"
!define FILEASSOC_KEY_CAPS     "${FILEASSOC_KEY_PRODUCT}\Capabilities"

; SHCNE_ASSOCCHANGED, SHCNF_IDLIST
!macro FileAssoc_Notify
   System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
!macroend

!macro FileAssoc_Install
   SetRegView 64

   WriteRegStr HKLM "Software\Classes\${FILEASSOC_PROGID}"                    "" "Metaverse Spatial Fabric"
   WriteRegStr HKLM "Software\Classes\${FILEASSOC_PROGID}\DefaultIcon"        "" '"${FILEASSOC_EXE}",0'
   WriteRegStr HKLM "Software\Classes\${FILEASSOC_PROGID}\shell\open\command" "" '"${FILEASSOC_EXE}" "%1"'

   WriteRegNone HKLM "Software\Classes\.msf\OpenWithProgids" "${FILEASSOC_PROGID}"
   WriteRegStr  HKLM "Software\Classes\.msf" "" "${FILEASSOC_PROGID}"

   ; Lists the product under Settings > Apps > Default apps.
   WriteRegStr HKLM "${FILEASSOC_KEY_CAPS}"                  "ApplicationName"        "${FILEASSOC_PRODUCT}"
   WriteRegStr HKLM "${FILEASSOC_KEY_CAPS}"                  "ApplicationDescription" "${FILEASSOC_DESCRIPTION}"
   WriteRegStr HKLM "${FILEASSOC_KEY_CAPS}"                  "ApplicationIcon"        '"${FILEASSOC_EXE}",0'
   WriteRegStr HKLM "${FILEASSOC_KEY_CAPS}\FileAssociations" ".msf"                   "${FILEASSOC_PROGID}"
   WriteRegStr HKLM "Software\RegisteredApplications"        "${FILEASSOC_PRODUCT}"   "${FILEASSOC_KEY_CAPS}"

   SetRegView 32

   !insertmacro FileAssoc_Notify
!macroend

!macro FileAssoc_Uninstall
   SetRegView 64

   ; Another product may have taken .msf since this one was installed.
   Push $0
   ReadRegStr $0 HKLM "Software\Classes\.msf" ""
   ${If} $0 == "${FILEASSOC_PROGID}"
      DeleteRegValue HKLM "Software\Classes\.msf" ""
   ${EndIf}
   Pop $0

   DeleteRegValue HKLM "Software\Classes\.msf\OpenWithProgids" "${FILEASSOC_PROGID}"
   DeleteRegKey /ifempty HKLM "Software\Classes\.msf\OpenWithProgids"
   DeleteRegKey /ifempty HKLM "Software\Classes\.msf"
   DeleteRegKey HKLM "Software\Classes\${FILEASSOC_PROGID}"

   DeleteRegValue HKLM "Software\RegisteredApplications" "${FILEASSOC_PRODUCT}"
   DeleteRegKey HKLM "${FILEASSOC_KEY_CAPS}"
   DeleteRegKey /ifempty HKLM "${FILEASSOC_KEY_PRODUCT}"
   DeleteRegKey /ifempty HKLM "${FILEASSOC_KEY_VENDOR}"

   SetRegView 32

   !insertmacro FileAssoc_Notify
!macroend
