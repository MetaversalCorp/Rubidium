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

namespace RUBIDIUM
{

static const char* s_sRml =
R"rml(
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span><span class="comp-title">View</span><div class="comp-copy-section">&#xE14D;</div></div>
<div class="detail-section-body">
<div class="comp-row"><div class="comp-label">Spread</div><div class="comp-value" id="comp-val-spread">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Time scale</div><div class="comp-value" id="comp-val-timescale">--</div><div class="comp-unit">&#215;</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Trail length</div><div class="comp-value" id="comp-val-traillength">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Ambient</div><div class="comp-value" id="comp-val-ambient">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Zoom</div><div class="comp-value" id="comp-val-zoom">--</div><div class="comp-unit">&#215;</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row comp-head"><div class="comp-label">Up</div><div class="comp-value">X</div><div class="comp-unit"></div><div class="comp-value">Y</div><div class="comp-unit"></div><div class="comp-value">Z</div><div class="comp-unit"></div></div>
<div class="comp-row"><div class="comp-label">World</div><div class="comp-value" id="comp-val-up-x">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-up-y">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-up-z">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Local</div><div class="comp-value" id="comp-val-up-local-x">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-up-local-y">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-up-local-z">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
</div>
)rml";

// The cells of a row are "<sPrefix>-x", "-y" and "-z".
static bool Up_Find (Rml::Element* pContainer, const std::string& sPrefix, Rml::Element* apValue[3])
{
   static const char* const s_asAxis[3] = { "-x", "-y", "-z", };
   bool                     bResult     = true;

   for (int nAxis = 0; nAxis < 3; nAxis++)
   {
      apValue[nAxis] = pContainer->GetElementById (sPrefix + s_asAxis[nAxis]);
      bResult        = bResult  &&  apValue[nAxis] != nullptr;
   }

   return bResult;
}

static void Up_Set (Rml::Element* const apValue[3], const ECLIPS3::DVECTOR3& dv3Up)
{
   apValue[0]->SetInnerRML (IW_COMPOSITOR::CommaGroup (dv3Up.dX, 6));
   apValue[1]->SetInnerRML (IW_COMPOSITOR::CommaGroup (dv3Up.dY, 6));
   apValue[2]->SetInnerRML (IW_COMPOSITOR::CommaGroup (dv3Up.dZ, 6));
}

static std::vector<std::string> Up_Text (const ECLIPS3::DVECTOR3& dv3Up)
{
   std::vector<std::string> asResult = { IW_COMPOSITOR::Exact (dv3Up.dX), IW_COMPOSITOR::Exact (dv3Up.dY), IW_COMPOSITOR::Exact (dv3Up.dZ), };

   return asResult;
}

// The double nearest fValue's shortest text, so the JSON shows the float's own
// digits rather than its binary expansion as a double.
static double Float_Json (float fValue)
{
   double dResult = std::strtod (IW_COMPOSITOR::Exact (fValue).c_str (), nullptr);

   return dResult;
}

IW_COMPOSITOR_VIEW::IW_COMPOSITOR_VIEW () :
   m_pSpread      (nullptr),
   m_pTimeScale   (nullptr),
   m_pTrailLength (nullptr),
   m_pAmbient     (nullptr),
   m_pZoom        (nullptr),
   m_apUp         { },
   m_apUp_Local   { },
   m_fSpread      (0.0f),
   m_fTimeScale   (0.0f),
   m_fTrailLength (0.0f),
   m_fAmbient     (0.0f),
   m_fZoom        (0.0f),
   m_Position     { }
{
}

IW_COMPOSITOR_VIEW::~IW_COMPOSITOR_VIEW ()
{
}

bool IW_COMPOSITOR_VIEW::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      m_pSpread      = m_pContainer->GetElementById ("comp-val-spread");
      m_pTimeScale   = m_pContainer->GetElementById ("comp-val-timescale");
      m_pTrailLength = m_pContainer->GetElementById ("comp-val-traillength");
      m_pAmbient     = m_pContainer->GetElementById ("comp-val-ambient");
      m_pZoom        = m_pContainer->GetElementById ("comp-val-zoom");

      bool bUp       = Up_Find (m_pContainer, "comp-val-up",       m_apUp);
      bool bUp_Local = Up_Find (m_pContainer, "comp-val-up-local", m_apUp_Local);

      bResult = (m_pSpread  &&  m_pTimeScale  &&  m_pTrailLength  &&  m_pAmbient  &&  m_pZoom  &&  bUp  &&  bUp_Local);
   }

   return bResult;
}

void IW_COMPOSITOR_VIEW::Update (const SNEEZE::VIEWPORT* pViewport, const SNEEZE::VIEWPORT::POSITION& Position)
{
   m_fSpread      = pViewport->Spread ();
   m_fTimeScale   = pViewport->TimeScale ();
   m_fTrailLength = pViewport->TrailLength ();
   m_fAmbient     = pViewport->Ambient ();
   m_fZoom        = pViewport->Zoom ();
   m_Position     = Position;

   m_pSpread     ->SetInnerRML (IW_COMPOSITOR::CommaGroup (m_fSpread,      4));
   m_pTimeScale  ->SetInnerRML (IW_COMPOSITOR::CommaGroup (m_fTimeScale,   2));
   m_pTrailLength->SetInnerRML (IW_COMPOSITOR::CommaGroup (m_fTrailLength, 4));
   m_pAmbient    ->SetInnerRML (IW_COMPOSITOR::CommaGroup (m_fAmbient,     4));
   m_pZoom       ->SetInnerRML (IW_COMPOSITOR::CommaGroup (m_fZoom,        4));

   Up_Set (m_apUp,       Position.dv3Up);
   Up_Set (m_apUp_Local, Position.dv3Up_Local);
}

std::vector<std::string> IW_COMPOSITOR_VIEW::Row (const Rml::Element* pRow) const
{
   std::vector<std::string> asResult;

   if (pRow == m_pSpread->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_fSpread), };
   else if (pRow == m_pTimeScale->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_fTimeScale), };
   else if (pRow == m_pTrailLength->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_fTrailLength), };
   else if (pRow == m_pAmbient->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_fAmbient), };
   else if (pRow == m_pZoom->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_fZoom), };
   else if (pRow == m_apUp[0]->GetParentNode ())
      asResult = Up_Text (m_Position.dv3Up);
   else if (pRow == m_apUp_Local[0]->GetParentNode ())
      asResult = Up_Text (m_Position.dv3Up_Local);

   return asResult;
}

nlohmann::ordered_json IW_COMPOSITOR_VIEW::Json () const
{
   nlohmann::ordered_json jResult = nlohmann::ordered_json::object ();
   nlohmann::ordered_json jUp     = nlohmann::ordered_json::object ();

   jUp["dv3World"] = { m_Position.dv3Up.dX,       m_Position.dv3Up.dY,       m_Position.dv3Up.dZ,       };
   jUp["dv3Local"] = { m_Position.dv3Up_Local.dX, m_Position.dv3Up_Local.dY, m_Position.dv3Up_Local.dZ, };

   jResult["fSpread"]      = Float_Json (m_fSpread);
   jResult["fTimeScale"]   = Float_Json (m_fTimeScale);
   jResult["fTrailLength"] = Float_Json (m_fTrailLength);
   jResult["fAmbient"]     = Float_Json (m_fAmbient);
   jResult["fZoom"]        = Float_Json (m_fZoom);
   jResult["Up"]           = jUp;

   return jResult;
}

} // namespace RUBIDIUM
