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
// SCHEDULED FOR DELETION ON OR AFTER MARCH 31, 2027, with everything listed at
// the top of MsfConvert.h.

#include "cli/MsfConvert.h"

#include <iomanip>

namespace RUBIDIUM
{

using ORDERED_JSON = nlohmann::ordered_json;

#define CONVERT_INDENT      3
#define CONVERT_KEY_TYPE    "sType"
#define CONVERT_KEY_CHILD   "aChild"

// ---------------------------------------------------------------------------
// Output: 3-space indent, Allman brackets, one node per line
// ---------------------------------------------------------------------------

// The shortest text that reads back as the same double, always with a '.' or an exponent.
static std::string Float_Text (double d)
{
   std::string sResult = "null";

   if (std::isfinite (d))
   {
      char szText[40];
      bool bExact = false;

      for (int nPrecision = 15; nPrecision <= 17  &&  !bExact; nPrecision++)
      {
         snprintf (szText, sizeof (szText), "%.*g", nPrecision, d);
         bExact = strtod (szText, nullptr) == d;
      }

      sResult = szText;
      if (sResult.find_first_of (".e") == std::string::npos)
         sResult += ".0";
   }

   return sResult;
}

static std::string Scalar_Text (const ORDERED_JSON& j)
{
   return j.is_number_float () ? Float_Text (j.get<double> ()) : j.dump (-1, ' ', false, ORDERED_JSON::error_handler_t::replace);
}

static bool IsScalar_Array (const ORDERED_JSON& j)
{
   bool bResult = j.is_array ();

   for (auto it = j.begin (); it != j.end ()  &&  bResult; ++it)
      bResult = !it->is_structured ();

   return bResult;
}

// No array of objects anywhere inside (a child list is never folded onto one line).
static bool IsInline_Allowed (const ORDERED_JSON& j)
{
   bool bResult = true;

   if (j.is_array ())
   {
      for (auto it = j.begin (); it != j.end ()  &&  bResult; ++it)
         bResult = !it->is_object ()  &&  IsInline_Allowed (*it);
   }
   else if (j.is_object ())
   {
      for (auto it = j.begin (); it != j.end ()  &&  bResult; ++it)
         bResult = IsInline_Allowed (it.value ());
   }

   return bResult;
}

// A physical node has no sType, so a node is known by either key.
static bool IsNode (const ORDERED_JSON& j)
{
   return j.is_object ()  &&  (j.contains (CONVERT_KEY_TYPE)  ||  j.contains (CONVERT_KEY_CHILD));
}

static bool Contains_Node (const ORDERED_JSON& j)
{
   bool bResult = IsNode (j);

   if (j.is_structured ())
   {
      for (auto it = j.begin (); it != j.end ()  &&  !bResult; ++it)
         bResult = Contains_Node (*it);
   }

   return bResult;
}

static std::string Inline_Text (const ORDERED_JSON& j)
{
   std::string sResult;

   if (j.is_object ()  &&  !j.empty ())
   {
      sResult = "{ ";
      for (auto it = j.begin (); it != j.end (); ++it)
         sResult += (it == j.begin () ? "" : ", ") + Scalar_Text (ORDERED_JSON (it.key ())) + ": " + Inline_Text (it.value ());
      sResult += " }";
   }
   else if (j.is_array ()  &&  !j.empty ())
   {
      sResult = "[";
      for (auto it = j.begin (); it != j.end (); ++it)
         sResult += (it == j.begin () ? "" : ", ") + Inline_Text (*it);
      sResult += "]";
   }
   else
      sResult = Scalar_Text (j);

   return sResult;
}

// Writes one node at nIndent: its own fields on one line, however long, ending in "aChild": when it
// has children, which follow one per line, each indented a further two steps.
static void Node_Write (const ORDERED_JSON& j, size_t nIndent, std::string& sOut)
{
   std::string         sPad (nIndent, ' ');
   std::string         sLine;
   const ORDERED_JSON* pChild = nullptr;

   for (auto it = j.begin (); it != j.end (); ++it)
   {
      if (it.key () == CONVERT_KEY_CHILD  &&  it.value ().is_array ()  &&  !it.value ().empty ())
         pChild = &it.value ();
      else
         sLine += (sLine.empty () ? "" : ", ") + Scalar_Text (ORDERED_JSON (it.key ())) + ": " + Inline_Text (it.value ());
   }

   if (pChild)
   {
      sOut += sPad + "{ " + sLine + (sLine.empty () ? "" : ", ") + "\"" CONVERT_KEY_CHILD "\":\n";
      sOut += sPad + std::string (CONVERT_INDENT, ' ') + "[\n";

      for (auto it = pChild->begin (); it != pChild->end (); ++it)
      {
         Node_Write (*it, nIndent + 2 * CONVERT_INDENT, sOut);
         sOut += (std::next (it) == pChild->end ()) ? "\n" : ",\n";
      }

      sOut += sPad + std::string (CONVERT_INDENT, ' ') + "]\n";
      sOut += sPad + "}";
   }
   else
      sOut += sPad + (sLine.empty () ? "{}" : "{ " + sLine + " }");
}

// Writes one value at nIndent, preceded by its key (pKey null for an array element), with no trailing comma or line break.
// A node is written by Node_Write, under its key on a line of its own. The document's top-level values, objects in a
// list, and anything holding a node or a list of objects open over several lines; everything else is one line.
static void Value_Write (const ORDERED_JSON& j, const std::string* pKey, size_t nIndent, std::string& sOut)
{
   std::string sPad (nIndent, ' ');
   std::string sPrefix = pKey ? Scalar_Text (ORDERED_JSON (*pKey)) + ":" : std::string ();
   bool        bNode   = IsNode (j);
   bool        bInline = !bNode  &&  (!j.is_structured ()  ||  j.empty ()  ||  IsScalar_Array (j)  ||  (nIndent > CONVERT_INDENT  &&  pKey  &&  IsInline_Allowed (j)  &&  !Contains_Node (j)));

   if (bNode)
   {
      if (pKey)
         sOut += sPad + sPrefix + "\n";

      Node_Write (j, nIndent, sOut);
   }
   else if (bInline)
      sOut += sPad + sPrefix + (pKey ? " " : "") + Inline_Text (j);
   else
   {
      bool bObject = j.is_object ();

      if (pKey)
         sOut += sPad + sPrefix + "\n";

      sOut += sPad + (bObject ? "{" : "[") + "\n";

      for (auto it = j.begin (); it != j.end (); ++it)
      {
         std::string sKey = bObject ? it.key () : std::string ();

         Value_Write (it.value (), bObject ? &sKey : nullptr, nIndent + CONVERT_INDENT, sOut);
         sOut += (std::next (it) == j.end ()) ? "\n" : ",\n";
      }

      sOut += sPad + (bObject ? "}" : "]");
   }
}

// ---------------------------------------------------------------------------
// The document is converted by the engine (SNEEZE::Msf_Convert).
// ---------------------------------------------------------------------------

static void Report_Write (bool bChanged, const SNEEZE::MSF_CONVERT_REPORT& Report, const char* sInPath)
{
   if (!bChanged)
      std::cout << "Nothing to change in " << sInPath << " (already in the current format)\n";
   else
      std::cout << "Converted " << Report.nNode << " nodes in " << Report.nTree << (Report.nTree == 1 ? " node tree" : " node trees") << " and " << Report.nKey << " other keys from " << sInPath << "\n";

   if (!Report.aNote.empty ())
   {
      std::cout << "\nNotes (how many, what, the first node or key):\n";

      for (const SNEEZE::MSF_CONVERT_NOTE& Entry : Report.aNote)
         std::cout << std::setw (8) << Entry.nCount << "  " << Entry.sText << "  (" << Entry.sLabel << ")\n";
   }
}

// ---------------------------------------------------------------------------
// MSF_CONVERT
// ---------------------------------------------------------------------------

bool MSF_CONVERT::Convert (const std::string& sInput, const char* sInPath, std::string& sOutput)
{
   bool         bResult = false;
   bool         bSigned = false;
   ORDERED_JSON jInput  = ORDERED_JSON::parse (sInput, nullptr, false);

   if (jInput.is_discarded ())
   {
      SNEEZE::MSF Msf;

      if (Msf.Parse (sInput, sInPath)  &&  Msf.Payload ().is_object ())
      {
         jInput  = ORDERED_JSON::parse (Msf.Payload ().dump (), nullptr, false);
         bSigned = true;
      }
   }

   if (jInput.is_discarded ()  ||  !jInput.is_object ())
      std::cerr << "Error: not a fabric (neither JSON nor a signed .msf): " << sInPath << "\n";
   else
   {
      SNEEZE::MSF_CONVERT_REPORT Report   = {};
      ORDERED_JSON               jOutput;
      bool                       bChanged = SNEEZE::Msf_Convert (jInput, jOutput, Report);

      sOutput.clear ();
      Value_Write (jOutput, nullptr, 0, sOutput);
      sOutput += "\n";

      Report_Write (bChanged, Report, sInPath);
      if (bSigned)
         std::cout << "\nThe input was a signed .msf: the output is its payload, unsigned. Sign it again with --sign.\n";

      bResult = true;
   }

   return bResult;
}

} // namespace RUBIDIUM
