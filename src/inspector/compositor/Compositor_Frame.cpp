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

#include "inspector/compositor/Compositor.h"
#include "inspector/common/Collapse.h"

namespace RUBIDIUM
{

const char* IW_COMPOSITOR::s_sRml =
R"rml(
<div class="comp-sheet" id="comp-sheet">
<div id="comp-time"></div>
<div id="comp-anchors"></div>
<div id="comp-camera"></div>
<div id="comp-movement"></div>
<div id="comp-location"></div>
<div id="comp-rendering"></div>
<div id="comp-view"></div>
</div>
)rml";

// A section's JSON copy is an object under this name.
const char* const IW_COMPOSITOR::s_asSection[kWIDGET_COUNT] = { "Time", "Anchors", "Camera", "Movement", "Location", "Rendering", "View", };

const FN_CREATEWIDGET IW_COMPOSITOR::s_afnCreateWidget[kWIDGET_COUNT] =
{
   IW_COMPOSITOR_TIME::Create,
   IW_COMPOSITOR_ANCHORS::Create,
   IW_COMPOSITOR_CAMERA::Create,
   IW_COMPOSITOR_MOVEMENT::Create,
   IW_COMPOSITOR_LOCATION::Create,
   IW_COMPOSITOR_RENDERING::Create,
   IW_COMPOSITOR_VIEW::Create,
};

IW_COMPOSITOR::IW_COMPOSITOR ()
{
}

IW_COMPOSITOR::~IW_COMPOSITOR ()
{
   COLLAPSE::Detach (this, m_apSections);

   if (m_pContainer)
      m_pContainer->RemoveEventListener (Rml::EventId::Click, this);
}

bool IW_COMPOSITOR::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);
      m_pContainer->AddEventListener (Rml::EventId::Click, this);

      bResult = CreateWidgets (s_afnCreateWidget, kWIDGET_COUNT);

      Rml::Element* pSheet = m_pContainer->GetElementById ("comp-sheet");

      if (pSheet)
      {
         for (int nSection = 0; nSection < pSheet->GetNumChildren (); nSection++)
            COLLAPSE::Attach (pSheet->GetChild (nSection), this, m_apSections);
      }
   }

   return bResult;
}

// A section's header collapses or expands it, as in the Elements tab, except
// on its copy button. A click on that button reaches the header's listener
// first and then bubbles to the container's, so it copies only on the first.
void IW_COMPOSITOR::ProcessEvent (Rml::Event& Event)
{
   Rml::Element* pCurrent = Event.GetCurrentElement ();
   Rml::Element* pTarget  = Event.GetTargetElement ();

   if (pTarget  &&  pTarget->IsClassSet ("comp-copy-section"))
   {
      if (pCurrent == pTarget->GetParentNode ())
         Section_Copy (pTarget);
   }
   else if (COLLAPSE::Toggle (pCurrent))
   {
      Rml::Element* pArrow = pCurrent->GetFirstChild ();

      if (pArrow)
         pArrow->SetInnerRML (pCurrent->IsClassSet ("collapsed") ? "&#xE5C6;" : "&#xE5C5;");
   }
   else if (pTarget  &&  pTarget->IsClassSet ("comp-copy"))
      Row_Copy (pTarget->GetParentNode ());
}

// The index of the section holding pElement, kWIDGET_COUNT when none does.
int IW_COMPOSITOR::Section (const Rml::Element* pElement) const
{
   int nResult = kWIDGET_COUNT;

   for (; pElement  &&  nResult == kWIDGET_COUNT; pElement = pElement->GetParentNode ())
   {
      for (int nWidget = 0; nWidget < static_cast<int> (m_apChildren.size ()); nWidget++)
      {
         if (Container (nWidget) == pElement)
            nResult = nWidget;
      }
   }

   return nResult;
}

// The row's values as plain text, at full precision: joined by ", ", then the
// row's last non-empty unit (a blank column ends in an empty one).
void IW_COMPOSITOR::Row_Copy (Rml::Element* pRow)
{
   int nSection = Section (pRow);

   if (nSection < kWIDGET_COUNT  &&  Rml::GetSystemInterface ())
   {
      std::vector<std::string> asValue = static_cast<IW_COMPOSITOR_SECTION*> (Widget (nSection))->Row (pRow);
      std::string              sCopy;
      std::string              sUnit;

      for (size_t nValue = 0; nValue < asValue.size (); nValue++)
         sCopy += ((nValue == 0) ? "" : ", ") + asValue[nValue];

      for (int nChild = 0; nChild < pRow->GetNumChildren (); nChild++)
      {
         Rml::Element* pChild = pRow->GetChild (nChild);
         std::string   sText  = Rml::StringUtilities::DecodeRml (pChild->GetInnerRML ());

         if (pChild->IsClassSet ("comp-unit")  &&  !sText.empty ())
            sUnit = sText;
      }

      if (!sUnit.empty ())
         sCopy += " " + sUnit;

      if (!asValue.empty ())
         Rml::GetSystemInterface ()->SetClipboardText (sCopy);
   }
}

// The whole section as JSON, under the section's name.
void IW_COMPOSITOR::Section_Copy (Rml::Element* pButton)
{
   int nSection = Section (pButton);

   if (nSection < kWIDGET_COUNT  &&  Rml::GetSystemInterface ())
   {
      nlohmann::ordered_json jCopy = nlohmann::ordered_json::object ();

      jCopy[s_asSection[nSection]] = static_cast<IW_COMPOSITOR_SECTION*> (Widget (nSection))->Json ();

      Rml::GetSystemInterface ()->SetClipboardText (jCopy.dump (3, ' ', false, nlohmann::ordered_json::error_handler_t::replace));
   }
}

void IW_COMPOSITOR::Update (const SNEEZE::VIEWPORT* pViewport)
{
   IW_COMPOSITOR_TIME*      pTime      = static_cast<IW_COMPOSITOR_TIME*>      (Widget (kWIDGET_TIME));
   IW_COMPOSITOR_ANCHORS*   pAnchors   = static_cast<IW_COMPOSITOR_ANCHORS*>   (Widget (kWIDGET_ANCHORS));
   IW_COMPOSITOR_CAMERA*    pCamera    = static_cast<IW_COMPOSITOR_CAMERA*>    (Widget (kWIDGET_CAMERA));
   IW_COMPOSITOR_MOVEMENT*  pMovement  = static_cast<IW_COMPOSITOR_MOVEMENT*>  (Widget (kWIDGET_MOVEMENT));
   IW_COMPOSITOR_LOCATION*  pLocation  = static_cast<IW_COMPOSITOR_LOCATION*>  (Widget (kWIDGET_LOCATION));
   IW_COMPOSITOR_RENDERING* pRendering = static_cast<IW_COMPOSITOR_RENDERING*> (Widget (kWIDGET_RENDERING));
   IW_COMPOSITOR_VIEW*      pView      = static_cast<IW_COMPOSITOR_VIEW*>      (Widget (kWIDGET_VIEW));

   if (pTime  &&  pAnchors  &&  pCamera  &&  pMovement  &&  pLocation  &&  pRendering  &&  pView)
   {
      SNEEZE::VIEWPORT::MOVEMENT  Movement  = pViewport->Movement ();
      SNEEZE::VIEWPORT::POSITION  Position  = pViewport->Position ();
      SNEEZE::VIEWPORT::RENDERING Rendering = pViewport->Rendering ();

      pTime     ->Update (pViewport);
      pAnchors  ->Update (Position);
      pCamera   ->Update (Position);
      pMovement ->Update (Movement);
      pLocation ->Update (Position);
      pRendering->Update (Rendering);
      pView     ->Update (pViewport, Position);
   }
}

// MSVC's printf has no grouping flag, so group by hand.
std::string IW_COMPOSITOR::CommaGroup (double dValue, int nDecimals)
{
   char szRaw[64];
   std::snprintf (szRaw, sizeof (szRaw), "%.*f", nDecimals, dValue);

   std::string sRaw (szRaw);
   bool        bNeg = (!sRaw.empty ()  &&  sRaw[0] == '-');
   if (bNeg)
      sRaw.erase (sRaw.begin ());

   std::string::size_type nDot  = sRaw.find ('.');
   std::string            sInt  = (nDot == std::string::npos) ? sRaw : sRaw.substr (0, nDot);
   std::string            sFrac = (nDot == std::string::npos) ? ""   : sRaw.substr (nDot);

   std::string sGrouped;
   int         nCount = 0;
   for (std::string::size_type i = sInt.size (); i > 0; --i)
   {
      sGrouped.insert (sGrouped.begin (), sInt[i - 1]);
      if (++nCount % 3 == 0  &&  i > 1)
         sGrouped.insert (sGrouped.begin (), ',');
   }

   std::string sResult = (bNeg ? "-" : "") + sGrouped + sFrac;
   return sResult;
}

// The fewest digits that read back as exactly dValue (as a float when bFloat),
// laid out the way JavaScript writes a number: in full from 1e-7 up to 1e21,
// in exponent form beyond. nPower moves the decimal point in the text, so a
// metre value read as km keeps its own digits.
static std::string Shortest (double dValue, bool bFloat, int nPower)
{
   std::string sResult = "--";

   if (std::isfinite (dValue))
   {
      char szBuf[64] = { };
      bool bExact    = false;

      for (int nDigit = 1; nDigit <= (bFloat ? 9 : 17)  &&  !bExact; nDigit++)
      {
         std::snprintf (szBuf, sizeof (szBuf), "%.*e", nDigit - 1, dValue);
         bExact = bFloat ? (std::strtof (szBuf, nullptr) == static_cast<float> (dValue)) : (std::strtod (szBuf, nullptr) == dValue);
      }

      // szBuf is "[-]d.ddde[+-]xx".
      std::string            sBuf = szBuf;
      std::string::size_type nE   = sBuf.find ('e');
      bool                   bNeg = (sBuf[0] == '-');
      int                    nExp = std::atoi (sBuf.c_str () + nE + 1) + nPower;
      std::string            sDigit;

      for (std::string::size_type n = (bNeg ? 1 : 0); n < nE; n++)
      {
         if (sBuf[n] != '.')
            sDigit += sBuf[n];
      }

      int nDigit = static_cast<int> (sDigit.size ());

      if (nExp < -7  ||  nExp >= 21)
         sResult = sDigit.substr (0, 1) + ((nDigit > 1) ? "." + sDigit.substr (1) : std::string ()) + ((nExp < 0) ? "e-" : "e+") + std::to_string ((nExp < 0) ? -nExp : nExp);
      else if (nExp < 0)
         sResult = "0." + std::string (-nExp - 1, '0') + sDigit;
      else if (nExp < nDigit - 1)
         sResult = sDigit.substr (0, nExp + 1) + "." + sDigit.substr (nExp + 1);
      else
         sResult = sDigit + std::string (nExp - (nDigit - 1), '0');

      if (bNeg)
         sResult = "-" + sResult;
   }

   return sResult;
}

std::string IW_COMPOSITOR::Exact (double dValue, int nPower)
{
   return Shortest (dValue, false, nPower);
}

std::string IW_COMPOSITOR::Exact (float fValue)
{
   return Shortest (fValue, true, 0);
}

} // namespace RUBIDIUM
