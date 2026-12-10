// Copyright 2026 Metaversal Corporation. All rights reserved.

#include "cli/MsfConvert.h"

#include <iomanip>
#include <unordered_map>

namespace RUBIDIUM
{

using ORDERED_JSON   = nlohmann::ordered_json;
using MO_CELESTIAL   = RMAP::MAP::MAP_OBJECT_CELESTIAL;
using MO_TERRESTRIAL = RMAP::MAP::MAP_OBJECT_TERRESTRIAL;
using MO_LIGHT       = RMAP::MAP::MAP_OBJECT_LIGHT;

static constexpr uint16_t kCLASS_ROOT        = RMAP::MAP::MAP_OBJECT_CLASS_ROOT;
static constexpr uint16_t kCLASS_CELESTIAL   = RMAP::MAP::MAP_OBJECT_CLASS_CELESTIAL;
static constexpr uint16_t kCLASS_TERRESTRIAL = RMAP::MAP::MAP_OBJECT_CLASS_TERRESTRIAL;
static constexpr uint16_t kCLASS_PHYSICAL    = RMAP::MAP::MAP_OBJECT_CLASS_PHYSICAL;
static constexpr uint16_t kCLASS_PANEL       = RMAP::MAP::MAP_OBJECT_CLASS_PANEL;
static constexpr uint16_t kCLASS_LIGHT       = RMAP::MAP::MAP_OBJECT_CLASS_LIGHT;

#define CONVERT_INDEX_MASK  0x0000FFFFFFFFFFFFull
#define CONVERT_LINE_WIDTH  100
#define CONVERT_INDENT      3

// Older type numbers to sType, in table order (spec Appendix A.1).
static const char* s_asType_Celestial[] =
{
   "",
   "universe", "supercluster", "galaxy-cluster", "galaxy", "galaxy-sector", "nebula", "star-cluster", "black-hole", "star-system", "star",
   "planet-system", "planet", "moon-system", "moon", "debris-system", "debris", "satellite-system", "satellite", "transport", "surface",
};

static const char* s_asType_Terrestrial[] =
{
   "",
   "root", "water", "land", "country", "territory", "state", "county", "city", "community", "sector", "parcel",
};

// A node's class and older type number. wClass 0 is "no node" (the parent of a top node).
struct KIND
{
   uint16_t wClass;
   uint8_t  bType;
};

// ---------------------------------------------------------------------------
// JSON helpers
// ---------------------------------------------------------------------------

static const ORDERED_JSON* Member (const ORDERED_JSON& j, const char* sKey)
{
   const ORDERED_JSON* pResult = nullptr;

   if (j.is_object ())
   {
      auto it = j.find (sKey);

      if (it != j.end ())
         pResult = &*it;
   }

   return pResult;
}

// The member when it is an object, else an empty object.
static const ORDERED_JSON& Group (const ORDERED_JSON& j, const char* sKey)
{
   static const ORDERED_JSON s_jEmpty = ORDERED_JSON::object ();
   const ORDERED_JSON*       pGroup   = Member (j, sKey);

   return (pGroup  &&  pGroup->is_object ()) ? *pGroup : s_jEmpty;
}

static double Number (const ORDERED_JSON& j, const char* sKey)
{
   const ORDERED_JSON* pValue = Member (j, sKey);

   return (pValue  &&  pValue->is_number ()) ? pValue->get<double> () : 0.0;
}

static int64_t Integer (const ORDERED_JSON& j, const char* sKey)
{
   const ORDERED_JSON* pValue  = Member (j, sKey);
   int64_t             nResult = 0;

   if (pValue  &&  pValue->is_number_integer ())
      nResult = pValue->get<int64_t> ();
   else if (pValue  &&  pValue->is_number ())
      nResult = static_cast<int64_t> (pValue->get<double> ());

   return nResult;
}

static std::string Text (const ORDERED_JSON& j, const char* sKey)
{
   const ORDERED_JSON* pValue = Member (j, sKey);

   return (pValue  &&  pValue->is_string ()) ? pValue->get<std::string> () : std::string ();
}

static double Element (const ORDERED_JSON& j, size_t nIx)
{
   return (j.is_array ()  &&  nIx < j.size ()  &&  j[nIx].is_number ()) ? j[nIx].get<double> () : 0.0;
}

// True for a number that is 0, or an array of them. Anything that is not a number counts as 0.
static bool IsZero (const ORDERED_JSON& j)
{
   bool bResult = true;

   if (j.is_array ())
   {
      for (auto it = j.begin (); it != j.end ()  &&  bResult; ++it)
         bResult = IsZero (*it);
   }
   else
      bResult = !j.is_number ()  ||  j.get<double> () == 0.0;

   return bResult;
}

// [0, 0, 0, 1], or the all-zero quaternion Map also reads as no rotation.
static bool IsIdentity (const ORDERED_JSON& j)
{
   double dW = Element (j, 3);

   return j.is_array ()  &&  j.size () == 4  &&  Element (j, 0) == 0.0  &&  Element (j, 1) == 0.0  &&  Element (j, 2) == 0.0  &&  (dW == 1.0  ||  dW == 0.0);
}

static bool IsUnit (const ORDERED_JSON& j)
{
   return j.is_array ()  &&  j.size () == 3  &&  Element (j, 0) == 1.0  &&  Element (j, 1) == 1.0  &&  Element (j, 2) == 1.0;
}

static void Copy (const ORDERED_JSON& jFrom, const char* sKey, ORDERED_JSON& jTo, const char* sKey_To)
{
   const ORDERED_JSON* pValue = Member (jFrom, sKey);

   if (pValue)
      jTo[sKey_To] = *pValue;
}

static void Copy_Nonzero (const ORDERED_JSON& jFrom, const char* sKey, ORDERED_JSON& jTo, const char* sKey_To)
{
   const ORDERED_JSON* pValue = Member (jFrom, sKey);

   if (pValue  &&  pValue->is_number ()  &&  !IsZero (*pValue))
      jTo[sKey_To] = *pValue;
}

static void Copy_Text (const ORDERED_JSON& jFrom, const char* sKey, ORDERED_JSON& jTo, const char* sKey_To)
{
   std::string sValue = Text (jFrom, sKey);

   if (!sValue.empty ())
      jTo[sKey_To] = sValue;
}

static void Put (ORDERED_JSON& jTo, const char* sKey, const ORDERED_JSON& jValue)
{
   if (!jValue.is_null ())
      jTo[sKey] = jValue;
}

// fColor as the engine reads it: an integer, "0xRRGGBB" or "#RRGGBB".
static uint32_t Color_Value (const ORDERED_JSON& jColor)
{
   uint32_t nResult = 0;

   if (jColor.is_string ())
   {
      std::string sColor  = jColor.get<std::string> ();
      size_t      nOffset = 0;

      if (!sColor.empty ()  &&  sColor[0] == '#')
         nOffset = 1;
      else if (sColor.size () >= 2  &&  sColor[0] == '0'  &&  (sColor[1] == 'x'  ||  sColor[1] == 'X'))
         nOffset = 2;

      nResult = static_cast<uint32_t> (strtoul (sColor.c_str () + nOffset, nullptr, 16));
   }
   else if (jColor.is_number ())
      nResult = static_cast<uint32_t> (jColor.get<double> ());

   return nResult;
}

static std::string Color_Text (uint32_t nColor)
{
   char szColor[8];

   snprintf (szColor, sizeof (szColor), "%06X", nColor & 0xFFFFFF);

   return szColor;
}

// ---------------------------------------------------------------------------
// Types and placement (spec sections 4.1 to 4.3)
// ---------------------------------------------------------------------------

static bool IsCelestial (const KIND& Kind, uint8_t bType)
{
   return Kind.wClass == kCLASS_CELESTIAL  &&  Kind.bType == bType;
}

// Map's body: sits at its system's centre; Transform.Position is its tilt's angular velocity.
static bool IsBody (const KIND& Kind)
{
   return IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_STAR)
       ||  IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_PLANET)
       ||  IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_MOON)
       ||  IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_DEBRIS);
}

// Map's system: an orbit whose Transform.Position holds its element rates and whose node axis is fBrightness, fReflectivity.
static bool IsSystem (const KIND& Kind)
{
   return IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_PLANETSYSTEM)
       ||  IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_MOONSYSTEM)
       ||  IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_DEBRISSYSTEM)
       ||  IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_SATELLITESYSTEM);
}

// May sit inside a node of the same type.
static bool IsNestable (const KIND& Kind)
{
   bool bResult = false;

   if (Kind.wClass == kCLASS_CELESTIAL)
   {
      bResult = Kind.bType == MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_SUPERCLUSTER
            ||  Kind.bType == MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_GALAXYCLUSTER
            ||  Kind.bType == MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_STARCLUSTER
            ||  Kind.bType == MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_SECTOR
            ||  Kind.bType == MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_STARSYSTEM
            ||  IsSystem (Kind);
   }
   else if (Kind.wClass == kCLASS_TERRESTRIAL)
      bResult = Kind.bType >= MO_TERRESTRIAL::TERRITORY  &&  Kind.bType <= MO_TERRESTRIAL::SECTOR;

   return bResult;
}

static std::string Type_Name (const KIND& Kind)
{
   std::string sResult = "physical object";

   if (Kind.wClass == kCLASS_CELESTIAL)
      sResult = s_asType_Celestial[Kind.bType];
   else if (Kind.wClass == kCLASS_TERRESTRIAL)
      sResult = s_asType_Terrestrial[Kind.bType];
   else if (Kind.wClass == kCLASS_PANEL)
      sResult = "panel";
   else if (Kind.wClass == kCLASS_LIGHT)
      sResult = (Kind.bType == MO_LIGHT::MAP_OBJECT_TYPE_LIGHT_SPOT  ||  Kind.bType == MO_LIGHT::MAP_OBJECT_TYPE_LIGHT_SPOT__DEPRECATED) ? "spot-light" : "point-light";

   return sResult;
}

static bool IsPlaced (const KIND& Parent, const KIND& Kind)
{
   bool bResult       = true;
   bool bIn_Celestial = Parent.wClass == kCLASS_CELESTIAL;
   bool bIn_Surface   = IsCelestial (Parent, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_SURFACE);
   bool bIn_Terrain   = Parent.wClass == kCLASS_TERRESTRIAL;
   bool bIn_Parcel    = bIn_Terrain  &&  Parent.bType == MO_TERRESTRIAL::PARCEL;
   bool bAbove        = Parent.bType < Kind.bType  ||  (Parent.bType == Kind.bType  &&  IsNestable (Kind));

   if (Parent.wClass == 0)
      bResult = true;
   else if (Kind.wClass == kCLASS_CELESTIAL)
      bResult = bIn_Celestial  &&  !bIn_Surface  &&  bAbove;
   else if (Kind.wClass == kCLASS_TERRESTRIAL)
      bResult = bIn_Surface  ||  (bIn_Terrain  &&  !bIn_Parcel  &&  bAbove);
   else
      bResult = bIn_Parcel  ||  Parent.wClass == kCLASS_PHYSICAL;

   return bResult;
}

// Head.Self: "C-96" (class letter, index; "?" for a browser-assigned index) or a composed integer (class in the top 16 bits).
static bool Self_Parse (const ORDERED_JSON& jNode, uint16_t& wClass, uint64_t& twObjectIx)
{
   bool                bResult = false;
   const ORDERED_JSON* pSelf   = Member (Group (jNode, "Head"), "Self");

   if (pSelf  &&  pSelf->is_string ())
   {
      std::string sSelf = pSelf->get<std::string> ();
      size_t      nDash = sSelf.find ('-');

      if (nDash != std::string::npos  &&  nDash > 0)
      {
         char cClass = sSelf[0];

         if      (cClass == 'R') wClass = kCLASS_ROOT;
         else if (cClass == 'C') wClass = kCLASS_CELESTIAL;
         else if (cClass == 'T') wClass = kCLASS_TERRESTRIAL;
         else if (cClass == 'N') wClass = kCLASS_PANEL;
         else if (cClass == 'L') wClass = kCLASS_LIGHT;
         else                    wClass = kCLASS_PHYSICAL;

         twObjectIx = (sSelf[nDash + 1] == '?') ? CONVERT_INDEX_MASK : strtoull (sSelf.c_str () + nDash + 1, nullptr, 10);
         bResult    = true;
      }
   }
   else if (pSelf  &&  pSelf->is_number_integer ())
   {
      uint64_t qwComposed = pSelf->get<uint64_t> ();

      wClass     = static_cast<uint16_t> (qwComposed >> 48);
      twObjectIx = qwComposed & CONVERT_INDEX_MASK;
      bResult    = true;
   }

   return bResult;
}

static bool IsNode (const ORDERED_JSON& j)
{
   return Member (Group (j, "Head"), "Self") != nullptr;
}

// A child is a physical object, panel or light.
static bool IsHolding_Physical (const ORDERED_JSON& jNode)
{
   const ORDERED_JSON* pChildren = Member (jNode, "aChildren");
   bool                bResult   = false;

   if (pChildren  &&  pChildren->is_array ())
   {
      for (auto it = pChildren->begin (); it != pChildren->end ()  &&  !bResult; ++it)
      {
         uint16_t wClass     = 0;
         uint64_t twObjectIx = 0;

         bResult = Self_Parse (*it, wClass, twObjectIx)  &&  (wClass == kCLASS_PHYSICAL  ||  wClass == kCLASS_PANEL  ||  wClass == kCLASS_LIGHT);
      }
   }

   return bResult;
}

// A debris body directly on a planet or moon body with inner > 0 and outer > inner (Map's ring rule). Ring wins over Orbit.
static bool Ring_Radius (const KIND& Kind, const KIND& Parent, const ORDERED_JSON& jOrbit, const ORDERED_JSON& jRing, ORDERED_JSON& jRadius)
{
   bool bResult = false;

   if (IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_DEBRIS)  &&  (IsCelestial (Parent, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_PLANET)  ||  IsCelestial (Parent, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_MOON)))
   {
      const ORDERED_JSON* pInner = jRing.empty () ? Member (jOrbit, "dB") : Member (jRing, "dInner");
      const ORDERED_JSON* pOuter = jRing.empty () ? Member (jOrbit, "dA") : Member (jRing, "dOuter");

      if (pInner  &&  pOuter  &&  pInner->is_number ()  &&  pOuter->is_number ()  &&  pInner->get<double> () > 0.0  &&  pOuter->get<double> () > pInner->get<double> ())
      {
         jRadius = ORDERED_JSON::array ({ *pInner, *pOuter });
         bResult = true;
      }
   }

   return bResult;
}

// ---------------------------------------------------------------------------
// Output: 3-space indent, Allman brackets, a value on one line when it fits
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

// Writes one value at nIndent, preceded by its key (pKey null for an array element), with no trailing comma or line break.
// A list of numbers or text is always one line; an object is one line when it fits.
static void Value_Write (const ORDERED_JSON& j, const std::string* pKey, size_t nIndent, std::string& sOut)
{
   std::string sPad (nIndent, ' ');
   std::string sPrefix = pKey ? Scalar_Text (ORDERED_JSON (*pKey)) + ":" : std::string ();
   bool        bInline = !j.is_structured ()  ||  j.empty ()  ||  IsScalar_Array (j);
   std::string sInline;

   if (!bInline  &&  nIndent > 0  &&  IsInline_Allowed (j))
   {
      sInline = Inline_Text (j);
      bInline = nIndent + sPrefix.size () + 1 + sInline.size () + 1 <= CONVERT_LINE_WIDTH;
   }

   if (bInline)
   {
      if (sInline.empty ())
         sInline = Inline_Text (j);

      sOut += sPad + sPrefix + (pKey ? " " : "") + sInline;
   }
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
// CONVERTER
// ---------------------------------------------------------------------------

class CONVERTER
{
public:
   CONVERTER ();

   void   Document (const ORDERED_JSON& jIn, ORDERED_JSON& jOut);
   void   Report (const char* sInPath) const;
   size_t Tree_Count () const;

private:
   struct NOTE
   {
      std::string sText;
      size_t      nCount;
      std::string sLabel;
   };

   std::vector<NOTE>                       m_aNote;
   std::unordered_map<std::string, size_t> m_umpNote;
   size_t                                  m_nNode;
   size_t                                  m_nTree;

   void        Note (const std::string& sText, const std::string& sLabel);
   void        Keys_Check (const ORDERED_JSON& jGroup, const char* sGroup, std::initializer_list<const char*> asKey, const std::string& sLabel);
   bool        Node (const ORDERED_JSON& jNode, const KIND& Parent, uint32_t nDepth_Parent, ORDERED_JSON& jOut);
   std::string Subtype (const KIND& Kind, uint8_t bSubtype, uint32_t nDepth, bool bRing, const std::string& sLabel);
   void        Resource (const ORDERED_JSON& jResource, bool bAttachment, const std::string& sLabel, std::string& sAttachment, ORDERED_JSON& jResource_Out);
   void        Properties (const KIND& Kind, const ORDERED_JSON& jProperty, const std::string& sLabel, ORDERED_JSON& jOut);
   void        Choice (const ORDERED_JSON& jProperty, const char* sKey, const char* sKey_To, std::initializer_list<const char*> asName, const std::string& sLabel, ORDERED_JSON& jOut);
};

CONVERTER::CONVERTER () :
   m_nNode (0),
   m_nTree (0)
{
}

size_t CONVERTER::Tree_Count () const
{
   return m_nTree;
}

void CONVERTER::Note (const std::string& sText, const std::string& sLabel)
{
   auto it = m_umpNote.find (sText);

   if (it == m_umpNote.end ())
   {
      m_umpNote[sText] = m_aNote.size ();
      m_aNote.push_back ({ sText, 1, sLabel });
   }
   else
      m_aNote[it->second].nCount++;
}

void CONVERTER::Report (const char* sInPath) const
{
   std::cout << "Converted " << m_nNode << " nodes in " << m_nTree << (m_nTree == 1 ? " node tree" : " node trees") << " from " << sInPath << "\n";

   if (!m_aNote.empty ())
   {
      std::cout << "\nNotes (how many nodes, what, the first node):\n";

      for (const NOTE& Entry : m_aNote)
         std::cout << std::setw (8) << Entry.nCount << "  " << Entry.sText << "  (" << Entry.sLabel << ")\n";
   }
}

void CONVERTER::Keys_Check (const ORDERED_JSON& jGroup, const char* sGroup, std::initializer_list<const char*> asKey, const std::string& sLabel)
{
   for (auto it = jGroup.begin (); it != jGroup.end (); ++it)
   {
      bool bKnown = false;

      for (const char* sKey : asKey)
         bKnown = bKnown  ||  it.key () == sKey;

      if (!bKnown)
         Note ("unknown key " + std::string (sGroup) + (*sGroup ? "." : "") + it.key () + " dropped", sLabel);
   }
}

// Every object with a Head.Self is a node tree; everything else is copied as it is.
void CONVERTER::Document (const ORDERED_JSON& jIn, ORDERED_JSON& jOut)
{
   if (jIn.is_object ()  &&  IsNode (jIn))
   {
      KIND Parent = {};

      m_nTree++;

      if (!Node (jIn, Parent, 0, jOut))
         jOut = nullptr;
   }
   else if (jIn.is_object ())
   {
      jOut = ORDERED_JSON::object ();

      for (auto it = jIn.begin (); it != jIn.end (); ++it)
         Document (it.value (), jOut[it.key ()]);
   }
   else if (jIn.is_array ())
   {
      jOut = ORDERED_JSON::array ();

      for (const ORDERED_JSON& jItem : jIn)
      {
         jOut.push_back (nullptr);
         Document (jItem, jOut.back ());
      }
   }
   else
      jOut = jIn;
}

std::string CONVERTER::Subtype (const KIND& Kind, uint8_t bSubtype, uint32_t nDepth, bool bRing, const std::string& sLabel)
{
   std::string sResult;
   std::string sType    = Type_Name (Kind);
   std::string sOld     = std::to_string (bSubtype);
   bool        bDebris  = IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_DEBRIS)  ||  IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_DEBRISSYSTEM);
   bool        bWater   = Kind.wClass == kCLASS_TERRESTRIAL  &&  Kind.bType == MO_TERRESTRIAL::WATER;

   if (bSubtype == 255)
      sResult = "";
   else if (IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_SURFACE))
   {
      if (bSubtype == 1)
         sResult = "cylindrical";
      else if (bSubtype == 2)
         sResult = "cartesian";
      else if (bSubtype != 0)
         Note ("surface subtype " + sOld + " dropped (spherical)", sLabel);
   }
   else if (bRing)
   {
      sResult = "ring";
      if (bSubtype != 1)
         Note ("debris with ring radii on a planet or moon written as a ring (its subtype was " + sOld + ")", sLabel);
   }
   else if (bDebris)
   {
      if (bSubtype == 1)
         sResult = "ring";
      else if (bSubtype == 2)
         sResult = "comet";
      else if (bSubtype == 3)
         sResult = "asteroid";
      else if (bSubtype == 0)
         Note (sType + " with no subtype: add ring, comet or asteroid by hand", sLabel);
      else
         Note (sType + " subtype " + sOld + " dropped", sLabel);
   }
   else if (bWater)
   {
      if (bSubtype == 1)
         sResult = "ocean";
      else if (bSubtype == 2)
         sResult = "sea";
      else if (bSubtype != 0)
         Note ("water subtype " + sOld + " dropped", sLabel);
   }
   else if (IsNestable (Kind))
   {
      if (bSubtype != 0  &&  bSubtype != nDepth)
         Note (sType + " subtype " + sOld + " is not its nesting depth " + std::to_string (nDepth) + "; dropped (the depth comes from the tree)", sLabel);
   }
   else if (bSubtype != 0)
      Note ("subtype " + sOld + " on a " + sType + " dropped", sLabel);

   return sResult;
}

void CONVERTER::Resource (const ORDERED_JSON& jResource, bool bAttachment, const std::string& sLabel, std::string& sAttachment, ORDERED_JSON& jResource_Out)
{
   jResource_Out = ORDERED_JSON::object ();

   if (bAttachment)
   {
      sAttachment = Text (jResource, "sReference");

      if (sAttachment.empty ())
         Note ("attachment point (subtype 255) with no Resource.sReference", sLabel);
      if (Number (jResource, "qwResource") != 0.0  ||  !Text (jResource, "sName").empty ()  ||  Member (jResource, "aSupplementary"))
         Note ("Resource of an attachment point dropped (its sReference became sAttachment)", sLabel);
   }
   else
   {
      const ORDERED_JSON* pSupplementary = Member (jResource, "aSupplementary");

      Copy_Nonzero (jResource, "qwResource", jResource_Out, "qwResource");
      Copy_Text    (jResource, "sName",      jResource_Out, "sName");
      Copy_Text    (jResource, "sReference", jResource_Out, "sReference");

      if (pSupplementary  &&  pSupplementary->is_array ())
      {
         ORDERED_JSON jSupplementary = ORDERED_JSON::array ();

         for (const ORDERED_JSON& jItem : *pSupplementary)
         {
            std::string sKey = Text (jItem, "sKey");

            if (!sKey.empty ())
            {
               std::string sReference = Text (jItem, "sReference");

               if (sReference.empty ())
                  sReference = Text (jItem, "sValue");
               if (!sReference.empty ())
                  jSupplementary.push_back (ORDERED_JSON { { "sKey", sKey }, { "sReference", sReference } });
            }
            else if (jItem.is_object ())
            {
               for (auto it = jItem.begin (); it != jItem.end (); ++it)
               {
                  if (it.value ().is_string ()  &&  !it.key ().empty ()  &&  !it.value ().get<std::string> ().empty ())
                     jSupplementary.push_back (ORDERED_JSON { { "sKey", it.key () }, { "sReference", it.value () } });
               }
            }
         }

         if (!jSupplementary.empty ())
            jResource_Out["aSupplementary"] = jSupplementary;
      }
   }
}

// An older number property to a name: 0 is the default (left out), n is asName[n].
void CONVERTER::Choice (const ORDERED_JSON& jProperty, const char* sKey, const char* sKey_To, std::initializer_list<const char*> asName, const std::string& sLabel, ORDERED_JSON& jOut)
{
   int64_t nValue = Integer (jProperty, sKey);

   if (nValue > 0  &&  nValue < static_cast<int64_t> (asName.size ()))
      jOut[sKey_To] = asName.begin ()[nValue];
   else if (nValue != 0)
      Note ("panel " + std::string (sKey) + " " + std::to_string (nValue) + " dropped (default " + asName.begin ()[0] + ")", sLabel);
}

// Properties become keys of the node. Order: fMass, fGravity, fReflectivity, fBrightness, fTemperature, rgbColor, panel keys, light keys, then any other key as it is.
void CONVERTER::Properties (const KIND& Kind, const ORDERED_JSON& jProperty, const std::string& sLabel, ORDERED_JSON& jOut)
{
   bool                     bStar   = IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_STAR);
   bool                     bSpot   = Type_Name (Kind) == "spot-light";
   std::string              sType   = Type_Name (Kind);
   const ORDERED_JSON*      pColor  = Member (jProperty, "fColor");
   std::vector<std::string> asKey_Done;

   if (Kind.wClass == kCLASS_PANEL)
   {
      asKey_Done = { "nWidth", "nHeight", "bDensity", "bScale", "bBillboard", "bFilter", "fColor" };
   }
   else if (Kind.wClass == kCLASS_LIGHT)
   {
      asKey_Done = { "fBrightness", "fColor", "fAngleOpening", "fAngleFalloff" };
      Copy_Nonzero (jProperty, "fBrightness", jOut, "fBrightness");
   }
   else
   {
      asKey_Done = { "fMass", "fGravity", "fReflectivity", "fBrightness", "fTemperature", "fColor" };
      Copy_Nonzero (jProperty, "fMass",    jOut, "fMass");
      Copy_Nonzero (jProperty, "fGravity", jOut, "fGravity");

      if (!IsSystem (Kind))
      {
         Copy_Nonzero (jProperty, "fReflectivity", jOut, "fReflectivity");
         Copy_Nonzero (jProperty, "fBrightness",   jOut, "fBrightness");
      }

      if (Member (jProperty, "fTemperature"))
      {
         if (bStar)
            Copy_Nonzero (jProperty, "fTemperature", jOut, "fTemperature");
         else
            Note ("fTemperature on a " + sType + " dropped (stars only)", sLabel);
      }
   }

   if (pColor)
   {
      uint32_t nColor = Color_Value (*pColor);

      if (pColor->is_number_float ()  &&  pColor->get<double> () != 0.0  &&  pColor->get<double> () < 1.0)
         Note ("fColor written as a float's bits dropped (rewrite it as 0xRRGGBB)", sLabel);
      else if (nColor > 0xFFFFFF)
         Note ("fColor above 0xFFFFFF dropped", sLabel);
      else if (nColor != 0  &&  bStar)
         Note ("fColor on a star dropped (a star's colour comes from fTemperature)", sLabel);
      else if (nColor != 0)
         jOut["rgbColor"] = Color_Text (nColor);
   }

   if (Kind.wClass == kCLASS_PANEL)
   {
      Copy_Nonzero (jProperty, "nWidth",   jOut, "nWidth");
      Copy_Nonzero (jProperty, "nHeight",  jOut, "nHeight");
      Copy_Nonzero (jProperty, "bDensity", jOut, "bDensity");
      Choice (jProperty, "bScale",     "sScale",     { "fov", "node" },             sLabel, jOut);
      Choice (jProperty, "bBillboard", "sBillboard", { "world", "camera", "off" },  sLabel, jOut);
      Choice (jProperty, "bFilter",    "sFilter",    { "mipmap", "nearest", "linear" }, sLabel, jOut);
   }
   else if (Kind.wClass == kCLASS_LIGHT)
   {
      if (bSpot)
      {
         Copy_Nonzero (jProperty, "fAngleOpening", jOut, "fAngleOpening");
         Copy_Nonzero (jProperty, "fAngleFalloff", jOut, "fAngleFalloff");
      }
      else if (Number (jProperty, "fAngleOpening") != 0.0  ||  Number (jProperty, "fAngleFalloff") != 0.0)
         Note ("cone angles on a point light dropped", sLabel);
   }

   for (auto it = jProperty.begin (); it != jProperty.end (); ++it)
   {
      if (std::find (asKey_Done.begin (), asKey_Done.end (), it.key ()) == asKey_Done.end ()  &&  !jOut.contains (it.key ()))
         jOut[it.key ()] = it.value ();
   }
}

// Reads a node the way the engine's fabric reader and Map read it today, and writes it in the current format.
bool CONVERTER::Node (const ORDERED_JSON& jNode, const KIND& Parent, uint32_t nDepth_Parent, ORDERED_JSON& jOut)
{
   bool                bResult    = false;
   uint64_t            twObjectIx = 0;
   KIND                Kind       = {};
   const ORDERED_JSON& jType      = Group (jNode, "Type");
   uint8_t             bSubtype   = static_cast<uint8_t> (Integer (jType, "bSubtype"));
   std::string         sName      = Text (jNode, "Name");
   std::string         sLabel     = sName.empty () ? "(unnamed)" : sName;

   Kind.bType = static_cast<uint8_t> (Integer (jType, "bType"));

   if (Self_Parse (jNode, Kind.wClass, twObjectIx)  &&  Kind.wClass == kCLASS_TERRESTRIAL  &&  Kind.bType == 0)
   {
      Kind.bType = IsHolding_Physical (jNode) ? MO_TERRESTRIAL::PARCEL : MO_TERRESTRIAL::SECTOR;
      Note ("terrestrial node with no type written as a " + Type_Name (Kind) + " (guessed from its children; check it)", sLabel);
   }

   if (!Self_Parse (jNode, Kind.wClass, twObjectIx))
      Note ("node with an unreadable Head.Self skipped, with its children", sLabel);
   else if (Kind.wClass == kCLASS_ROOT)
      Note ("root-class (R) node skipped, with its children", sLabel);
   else if (Kind.wClass == kCLASS_CELESTIAL  &&  (Kind.bType < 1  ||  Kind.bType > MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_SURFACE))
      Note ("celestial node with type " + std::to_string (Kind.bType) + " skipped, with its children", sLabel);
   else if (Kind.wClass == kCLASS_TERRESTRIAL  &&  (Kind.bType < 1  ||  Kind.bType > MO_TERRESTRIAL::PARCEL))
      Note ("terrestrial node with type " + std::to_string (Kind.bType) + " skipped, with its children", sLabel);
   else if (Kind.wClass == kCLASS_LIGHT  &&  (Kind.bType < 1  ||  Kind.bType > MO_LIGHT::MAP_OBJECT_TYPE_LIGHT_SPOT__DEPRECATED))
      Note ("light with type " + std::to_string (Kind.bType) + " skipped, with its children", sLabel);
   else if (Kind.wClass != kCLASS_CELESTIAL  &&  Kind.wClass != kCLASS_TERRESTRIAL  &&  Kind.wClass != kCLASS_PHYSICAL  &&  Kind.wClass != kCLASS_PANEL  &&  Kind.wClass != kCLASS_LIGHT)
      Note ("node of class " + std::to_string (Kind.wClass) + " skipped, with its children", sLabel);
   else
   {
      const ORDERED_JSON& jResource   = Group (jNode, "Resource");
      const ORDERED_JSON& jTransform  = Group (jNode, "Transform");
      const ORDERED_JSON& jOrbit      = Group (jNode, "Orbit");
      const ORDERED_JSON& jTilt       = Group (jNode, "Tilt");
      const ORDERED_JSON& jSpin       = Group (jNode, "Spin");
      const ORDERED_JSON& jRing       = Group (jNode, "Ring");
      const ORDERED_JSON& jProperty   = Group (jNode, "Properties");
      const ORDERED_JSON* pChildren   = Member (jNode, "aChildren");
      const ORDERED_JSON* pRotation   = Member (jTransform, "Rotation");
      const ORDERED_JSON* pScale      = Member (jTransform, "Scale");
      const ORDERED_JSON* pBound      = Member (jNode, "Bound");
      std::string         sType       = Type_Name (Kind);
      uint32_t            nDepth      = (Kind.wClass == Parent.wClass  &&  Kind.bType == Parent.bType) ? nDepth_Parent + 1 : 0;
      bool                bAttachment = bSubtype == 255;
      bool                bBody       = IsBody (Kind);
      bool                bSystem     = IsSystem (Kind);
      bool                bSurface    = IsCelestial (Kind, MO_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_SURFACE);
      bool                bOrbit      = Kind.wClass == kCLASS_CELESTIAL  &&  !bBody  &&  !bSurface  &&  Number (jOrbit, "dA") != 0.0  &&  Integer (jOrbit, "dtxPeriod") != 0;
      ORDERED_JSON        jRadius;
      bool                bRing       = Ring_Radius (Kind, Parent, jOrbit, jRing, jRadius);
      std::string         sSubtype    = Subtype (Kind, bSubtype, nDepth, bRing, sLabel);
      std::string         sAttachment;
      ORDERED_JSON        jResource_Out;
      ORDERED_JSON        jPosition;
      ORDERED_JSON        jPrecession_Body;
      ORDERED_JSON        jPrecession_Orbit;
      ORDERED_JSON        jAxis;
      ORDERED_JSON        jOrbit_Out;
      ORDERED_JSON        jSpin_Out;
      ORDERED_JSON        jBound;

      if (!IsPlaced (Parent, Kind))
         Note (sType + " inside a " + Type_Name (Parent) + ": not allowed by section 4.2 (kept)", sLabel);

      Keys_Check (jNode,               "",          { "Head", "Name", "Type", "Owner", "Resource", "Transform", "Orbit", "Tilt", "Spin", "Ring", "Bound", "Properties", "aChildren" }, sLabel);
      Keys_Check (Group (jNode, "Head"), "Head",    { "Self", "Event", "Parent" }, sLabel);
      Keys_Check (jType,               "Type",      { "bType", "bSubtype", "bFiction" }, sLabel);
      Keys_Check (jResource,           "Resource",  { "qwResource", "sName", "sReference", "aSupplementary" }, sLabel);
      Keys_Check (jTransform,          "Transform", { "Position", "Rotation", "Scale" }, sLabel);
      Keys_Check (jOrbit,              "Orbit",     { "dA", "dB", "dtxPeriod", "dtxOrigin", "Precession", "Axis", "tmPeriod", "tmOrigin" }, sLabel);
      Keys_Check (jTilt,               "Tilt",      { "Precession" }, sLabel);
      Keys_Check (jSpin,               "Spin",      { "dtxPeriod", "dtxOrigin" }, sLabel);
      Keys_Check (jRing,               "Ring",      { "dInner", "dOuter" }, sLabel);

      if (Member (jOrbit, "tmPeriod")  ||  Member (jOrbit, "tmOrigin"))
         Note ("Orbit.tmPeriod / tmOrigin not converted (ticks since 1601; use dtxPeriod / dtxOrigin)", sLabel);

      Resource (jResource, bAttachment, sLabel, sAttachment, jResource_Out);

      // The engine reads Tilt.Precession, else Orbit.Precession, else Transform.Position into one
      // field; Map reads it by type: a body's tilt rate, an orbiting system's element rates, else a
      // position.
      {
         const ORDERED_JSON* pShared        = Member (jTilt, "Precession");
         bool                bPrecessionKey = false;

         if (!pShared)
            pShared = Member (jOrbit, "Precession");
         bPrecessionKey = pShared != nullptr;
         if (!pShared)
            pShared = Member (jTransform, "Position");

         if (pShared  &&  pShared->is_array ()  &&  !IsZero (*pShared))
         {
            if (bBody)
               jPrecession_Body = *pShared;
            else if (bSystem  &&  bOrbit)
               jPrecession_Orbit = *pShared;
            else if (bSurface)
               Note ("position on a surface dropped (a surface sits at its body's centre)", sLabel);
            else if (bOrbit)
               Note ("position on an orbiting " + sType + " dropped (the orbit places it)", sLabel);
            else
            {
               jPosition = *pShared;
               if (bPrecessionKey)
                  Note ("precession on a " + sType + " read as its position, as the engine does", sLabel);
            }
         }
      }

      // A system's node axis: Orbit.Axis, else Properties.fBrightness / fReflectivity.
      {
         const ORDERED_JSON* pAxis  = Member (jOrbit, "Axis");
         double              dAxisX = pAxis ? Element (*pAxis, 0) : Number (jProperty, "fBrightness");
         double              dAxisY = pAxis ? Element (*pAxis, 1) : Number (jProperty, "fReflectivity");
         double              dSq    = dAxisX * dAxisX + dAxisY * dAxisY;

         if (!bSystem  &&  pAxis)
            Note ("Orbit.Axis on a " + sType + " dropped (systems only)", sLabel);
         else if (bSystem  &&  dSq > 0.0  &&  !bOrbit)
            Note ("orbit axis on a system with no orbit dropped", sLabel);
         else if (bSystem  &&  dSq > 0.0)
         {
            if (dSq > 1.0)
               Note ("orbit axis longer than 1 (its z written as 0)", sLabel);

            jAxis = ORDERED_JSON::array ({ dAxisX, dAxisY, std::sqrt ((std::max) (0.0, 1.0 - dSq)) });
         }
      }

      if (bOrbit)
      {
         jOrbit_Out = ORDERED_JSON::object ();
         Copy         (jOrbit, "dA",        jOrbit_Out, "dA");
         Copy         (jOrbit, "dB",        jOrbit_Out, "dB");
         Copy         (jOrbit, "dtxPeriod", jOrbit_Out, "dtxPeriod");
         Copy_Nonzero (jOrbit, "dtxOrigin", jOrbit_Out, "dtxOrigin");
         Put          (jOrbit_Out, "d3Precession", jPrecession_Orbit);
         Put          (jOrbit_Out, "dv3Axis",      jAxis);
      }
      else if (bSurface)
      {
         const ORDERED_JSON& jSource = jSpin.empty () ? jOrbit : jSpin;

         if (Integer (jSource, "dtxPeriod") != 0)
         {
            jSpin_Out = ORDERED_JSON::object ();
            Copy         (jSource, "dtxPeriod", jSpin_Out, "dtxPeriod");
            Copy_Nonzero (jSource, "dtxOrigin", jSpin_Out, "dtxOrigin");
         }
         if (Number (jOrbit, "dA") != 0.0  ||  Number (jOrbit, "dB") != 0.0)
            Note ("orbit ellipse on a surface dropped", sLabel);
      }
      else if (!bRing  &&  (Number (jOrbit, "dA") != 0.0  ||  Number (jOrbit, "dB") != 0.0  ||  Integer (jOrbit, "dtxPeriod") != 0))
      {
         if (bBody)
            Note ("Orbit on a " + sType + " dropped (a body's system orbits, not the body)", sLabel);
         else
            Note ("Orbit with no ellipse or no period dropped (it moves nothing)", sLabel);
      }

      if (!bSurface  &&  !jSpin.empty ())
         Note ("Spin on a " + sType + " dropped (surfaces only, today)", sLabel);
      if (!bRing  &&  !jRing.empty ())
         Note ("Ring on a node that is not a ring dropped", sLabel);

      if (pBound  &&  pBound->is_object ())
         pBound = Member (*pBound, "Max");
      if (pBound  &&  pBound->is_array ()  &&  !IsZero (*pBound))
         jBound = *pBound;

      jOut = ORDERED_JSON::object ();

      if (Kind.wClass != kCLASS_PHYSICAL)
         jOut["sType"] = sType;
      if (!sSubtype.empty ())
         jOut["sSubtype"] = sSubtype;
      if (twObjectIx != CONVERT_INDEX_MASK)
         jOut["twObjectIx"] = twObjectIx;
      if (!sName.empty ())
         jOut["sName"] = sName;
      if (Integer (jType, "bFiction") != 0)
         jOut["bFiction"] = 1;
      if (!sAttachment.empty ())
         jOut["sAttachment"] = sAttachment;
      if (!jResource_Out.empty ())
         jOut["Resource"] = jResource_Out;

      Put (jOut, "dp3Position", jPosition);
      if (pRotation  &&  pRotation->is_array ()  &&  !IsIdentity (*pRotation))
         jOut["dq4Rotation"] = *pRotation;
      if (pScale  &&  pScale->is_array ()  &&  !IsUnit (*pScale))
         jOut["dd3Scale"] = *pScale;
      Put (jOut, "dd3Bound",      jBound);
      Put (jOut, "Orbit",         jOrbit_Out);
      Put (jOut, "Spin",          jSpin_Out);
      Put (jOut, "dv3Precession", jPrecession_Body);
      Put (jOut, "d2Radius",      jRadius);

      Properties (Kind, jProperty, sLabel, jOut);

      if (pChildren  &&  pChildren->is_array ()  &&  !pChildren->empty ())
      {
         if (bAttachment)
            Note ("children of an attachment point dropped", sLabel);
         else
         {
            ORDERED_JSON jChild = ORDERED_JSON::array ();

            for (const ORDERED_JSON& jNode_Child : *pChildren)
            {
               ORDERED_JSON jOut_Child;

               if (Node (jNode_Child, Kind, nDepth, jOut_Child))
                  jChild.push_back (std::move (jOut_Child));
            }

            if (!jChild.empty ())
               jOut["aChild"] = std::move (jChild);
         }
      }

      m_nNode++;
      bResult = true;
   }

   return bResult;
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
      CONVERTER    Converter;
      ORDERED_JSON jOutput;

      Converter.Document (jInput, jOutput);

      if (Converter.Tree_Count () == 0)
         std::cerr << "Error: no node tree (no object with a Head.Self; already converted?) in " << sInPath << "\n";
      else
      {
         sOutput.clear ();
         Value_Write (jOutput, nullptr, 0, sOutput);
         sOutput += "\n";

         Converter.Report (sInPath);
         if (bSigned)
            std::cout << "\nThe input was a signed .msf: the output is its payload, unsigned. Sign it again with --sign.\n";

         bResult = true;
      }
   }

   return bResult;
}

} // namespace RUBIDIUM
