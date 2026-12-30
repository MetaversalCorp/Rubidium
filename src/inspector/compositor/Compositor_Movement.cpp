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
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span><span class="comp-title">Movement</span><div class="comp-copy-section">&#xE14D;</div></div>
<div class="detail-section-body">
<div class="comp-row"><div class="comp-label">Distance</div><div class="comp-value" id="comp-val-distance">--</div><div class="comp-unit">km</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Move scale</div><div class="comp-value" id="comp-val-movescale">--</div><div class="comp-unit">&#215;</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Current speed</div><div class="comp-value" id="comp-val-speed">--</div><div class="comp-unit">km/s</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Key speed</div><div class="comp-value" id="comp-val-speed-key">--</div><div class="comp-unit">km/s</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Shift+Key speed</div><div class="comp-value" id="comp-val-speed-shift">--</div><div class="comp-unit">km/s</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Scrollwheel distance</div><div class="comp-value" id="comp-val-wheelstep">--</div><div class="comp-unit">km</div><div class="comp-copy">&#xE14D;</div></div>
</div>
)rml";

IW_COMPOSITOR_MOVEMENT::IW_COMPOSITOR_MOVEMENT () :
   m_pAltitude    (nullptr),
   m_pMoveScale   (nullptr),
   m_pSpeed       (nullptr),
   m_pSpeed_Key   (nullptr),
   m_pSpeed_Shift (nullptr),
   m_pWheelStep   (nullptr),
   m_Movement     { }
{
}

IW_COMPOSITOR_MOVEMENT::~IW_COMPOSITOR_MOVEMENT ()
{
}

bool IW_COMPOSITOR_MOVEMENT::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      m_pAltitude    = m_pContainer->GetElementById ("comp-val-distance");
      m_pMoveScale   = m_pContainer->GetElementById ("comp-val-movescale");
      m_pSpeed       = m_pContainer->GetElementById ("comp-val-speed");
      m_pSpeed_Key   = m_pContainer->GetElementById ("comp-val-speed-key");
      m_pSpeed_Shift = m_pContainer->GetElementById ("comp-val-speed-shift");
      m_pWheelStep   = m_pContainer->GetElementById ("comp-val-wheelstep");

      bResult = (m_pAltitude  &&  m_pMoveScale  &&  m_pSpeed  &&  m_pSpeed_Key  &&  m_pSpeed_Shift  &&  m_pWheelStep);
   }

   return bResult;
}

void IW_COMPOSITOR_MOVEMENT::Update (const SNEEZE::VIEWPORT::MOVEMENT& Movement)
{
   m_Movement = Movement;

   m_pAltitude   ->SetInnerRML (IW_COMPOSITOR::CommaGroup (Movement.dAltitude       / 1000.0, 4));
   m_pMoveScale  ->SetInnerRML (IW_COMPOSITOR::CommaGroup (Movement.dMoveScale,               2));
   m_pSpeed      ->SetInnerRML (IW_COMPOSITOR::CommaGroup (Movement.dSpeedMps       / 1000.0, 4));
   m_pSpeed_Key  ->SetInnerRML (IW_COMPOSITOR::CommaGroup (Movement.dSpeedMps_Key   / 1000.0, 4));
   m_pSpeed_Shift->SetInnerRML (IW_COMPOSITOR::CommaGroup (Movement.dSpeedMps_Shift / 1000.0, 4));
   m_pWheelStep  ->SetInnerRML (IW_COMPOSITOR::CommaGroup (Movement.dWheelStep      / 1000.0, 4));
}

std::vector<std::string> IW_COMPOSITOR_MOVEMENT::Row (const Rml::Element* pRow) const
{
   std::vector<std::string> asResult;

   if (pRow == m_pAltitude->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_Movement.dAltitude, -3), };
   else if (pRow == m_pMoveScale->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_Movement.dMoveScale), };
   else if (pRow == m_pSpeed->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_Movement.dSpeedMps, -3), };
   else if (pRow == m_pSpeed_Key->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_Movement.dSpeedMps_Key, -3), };
   else if (pRow == m_pSpeed_Shift->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_Movement.dSpeedMps_Shift, -3), };
   else if (pRow == m_pWheelStep->GetParentNode ())
      asResult = { IW_COMPOSITOR::Exact (m_Movement.dWheelStep, -3), };

   return asResult;
}

// Metres and metres per second.
nlohmann::ordered_json IW_COMPOSITOR_MOVEMENT::Json () const
{
   nlohmann::ordered_json jResult = nlohmann::ordered_json::object ();

   jResult["dDistance"]             = m_Movement.dAltitude;
   jResult["dMoveScale"]            = m_Movement.dMoveScale;
   jResult["dSpeed_Current"]        = m_Movement.dSpeedMps;
   jResult["dSpeed_Key"]            = m_Movement.dSpeedMps_Key;
   jResult["dSpeed_Shift"]          = m_Movement.dSpeedMps_Shift;
   jResult["dDistance_Scrollwheel"] = m_Movement.dWheelStep;

   return jResult;
}

} // namespace RUBIDIUM
