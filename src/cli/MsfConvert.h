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
// ============================================================================
// SCHEDULED FOR DELETION ON OR AFTER MARCH 31, 2027.
// The older-format conversion goes away as one piece: this file and
// MsfConvert.cpp, the --convert-msf option in MsfCli.cpp/.h, and the engine's
// SNEEZE::Msf_Convert (see the top of its src/context/msf/MsfConvert.cpp).
// ============================================================================
//
// MSF_CONVERT -- brings an older fabric up to the current format with the
// engine's SNEEZE::Msf_Convert (node trees per SneezeDoc
// spec/msf-node-tree.md, Appendix A; Services and the Primary keys) and writes
// it in the current layout. Driven by MSF_CLI's --convert-msf mode; needs no
// ENGINE.

#ifndef RUBIDIUM_CLI_MSFCONVERT_H
#define RUBIDIUM_CLI_MSFCONVERT_H

namespace RUBIDIUM
{
   class MSF_CONVERT
   {
   public:
      // Converts sInput (fabric JSON, or a signed .msf whose payload is used) into sOutput. A fabric already in the current format is written unchanged in the current layout. Prints a summary and every problem found to stdout. Returns false only when the input is not a fabric.
      static bool Convert (const std::string& sInput, const char* sInPath, std::string& sOutput);
   };
}

#endif // RUBIDIUM_CLI_MSFCONVERT_H
