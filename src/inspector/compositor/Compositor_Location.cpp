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
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span><span class="comp-title">Location</span><div class="comp-copy-section">&#xE14D;</div></div>
<div class="detail-section-body">
<div class="comp-row"><div class="comp-label">Latitude</div><div class="comp-value" id="comp-val-latitude">--</div><div class="comp-unit">&#176;</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Longitude</div><div class="comp-value" id="comp-val-longitude">--</div><div class="comp-unit">&#176;</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Altitude</div><div class="comp-value" id="comp-val-altitude">--</div><div class="comp-unit">km</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Surface radius</div><div class="comp-value" id="comp-val-surfaceradius">--</div><div class="comp-unit">km</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Heading</div><div class="comp-value" id="comp-val-heading">--</div><div class="comp-unit">&#176;</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Pitch</div><div class="comp-value" id="comp-val-pitch">--</div><div class="comp-unit">&#176;</div><div class="comp-copy">&#xE14D;</div></div>
</div>
)rml";

static const double RADIANS_TO_DEGREES = 180.0 / 3.14159265358979323846;

IW_COMPOSITOR_LOCATION::IW_COMPOSITOR_LOCATION () :
   m_pLatitude      (nullptr),
   m_pLongitude     (nullptr),
   m_pAltitude      (nullptr),
   m_pSurfaceRadius (nullptr),
   m_pHeading       (nullptr),
   m_pPitch         (nullptr),
   m_Position       { }
{
}

IW_COMPOSITOR_LOCATION::~IW_COMPOSITOR_LOCATION ()
{
}

bool IW_COMPOSITOR_LOCATION::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      m_pLatitude      = m_pContainer->GetElementById ("comp-val-latitude");
      m_pLongitude     = m_pContainer->GetElementById ("comp-val-longitude");
      m_pAltitude      = m_pContainer->GetElementById ("comp-val-altitude");
      m_pSurfaceRadius = m_pContainer->GetElementById ("comp-val-surfaceradius");
      m_pHeading       = m_pContainer->GetElementById ("comp-val-heading");
      m_pPitch         = m_pContainer->GetElementById ("comp-val-pitch");

      bResult = (m_pLatitude  &&  m_pLongitude  &&  m_pAltitude  &&  m_pSurfaceRadius  &&  m_pHeading  &&  m_pPitch);
   }

   return bResult;
}

void IW_COMPOSITOR_LOCATION::Update (const SNEEZE::VIEWPORT::POSITION& Position)
{
   char szBuf[64];

   m_Position = Position;

   if (Position.bLatLon)
   {
      std::snprintf (szBuf, sizeof (szBuf), "%.6f", Position.dLatitude  * RADIANS_TO_DEGREES);
      m_pLatitude->SetInnerRML (szBuf);

      std::snprintf (szBuf, sizeof (szBuf), "%.6f", Position.dLongitude * RADIANS_TO_DEGREES);
      m_pLongitude->SetInnerRML (szBuf);

      m_pAltitude->SetInnerRML (IW_COMPOSITOR::CommaGroup (Position.dAltitude / 1000.0, 4));
      m_pSurfaceRadius->SetInnerRML (IW_COMPOSITOR::CommaGroup (Position.dSurfaceRadius / 1000.0, 4));

      if (Position.bHeading)
      {
         double dHeading = Position.dHeading * RADIANS_TO_DEGREES;

         std::snprintf (szBuf, sizeof (szBuf), "%.2f", (dHeading >= 359.995) ? 0.0 : dHeading);
         m_pHeading->SetInnerRML (szBuf);
      }
      else
         m_pHeading->SetInnerRML ("--");

      std::snprintf (szBuf, sizeof (szBuf), "%.2f", Position.dPitch * RADIANS_TO_DEGREES);
      m_pPitch->SetInnerRML (szBuf);
   }
   else
   {
      m_pLatitude     ->SetInnerRML ("--");
      m_pLongitude    ->SetInnerRML ("--");
      m_pAltitude     ->SetInnerRML ("--");
      m_pSurfaceRadius->SetInnerRML ("--");
      m_pHeading      ->SetInnerRML ("--");
      m_pPitch        ->SetInnerRML ("--");
   }
}

std::vector<std::string> IW_COMPOSITOR_LOCATION::Row (const Rml::Element* pRow) const
{
   const SNEEZE::VIEWPORT::POSITION& Position = m_Position;
   std::string                       sValue   = "--";
   bool                              bRow     = true;

   if (pRow == m_pLatitude->GetParentNode ())
      sValue = IW_COMPOSITOR::Exact (Position.dLatitude * RADIANS_TO_DEGREES);
   else if (pRow == m_pLongitude->GetParentNode ())
      sValue = IW_COMPOSITOR::Exact (Position.dLongitude * RADIANS_TO_DEGREES);
   else if (pRow == m_pAltitude->GetParentNode ())
      sValue = IW_COMPOSITOR::Exact (Position.dAltitude, -3);
   else if (pRow == m_pSurfaceRadius->GetParentNode ())
      sValue = IW_COMPOSITOR::Exact (Position.dSurfaceRadius, -3);
   else if (pRow == m_pHeading->GetParentNode ())
      sValue = Position.bHeading ? IW_COMPOSITOR::Exact (Position.dHeading * RADIANS_TO_DEGREES) : std::string ("--");
   else if (pRow == m_pPitch->GetParentNode ())
      sValue = IW_COMPOSITOR::Exact (Position.dPitch * RADIANS_TO_DEGREES);
   else
      bRow = false;

   std::vector<std::string> asResult;

   if (bRow)
      asResult.push_back (Position.bLatLon ? sValue : std::string ("--"));

   return asResult;
}

// Degrees and metres.
nlohmann::ordered_json IW_COMPOSITOR_LOCATION::Json () const
{
   const SNEEZE::VIEWPORT::POSITION& Position = m_Position;
   nlohmann::ordered_json            jResult  = nlohmann::ordered_json::object ();

   jResult["dLatitude"]      = Position.dLatitude  * RADIANS_TO_DEGREES;
   jResult["dLongitude"]     = Position.dLongitude * RADIANS_TO_DEGREES;
   jResult["dAltitude"]      = Position.dAltitude;
   jResult["dSurfaceRadius"] = Position.dSurfaceRadius;
   jResult["dHeading"]       = Position.dHeading   * RADIANS_TO_DEGREES;
   jResult["dPitch"]         = Position.dPitch     * RADIANS_TO_DEGREES;

   if (!Position.bHeading)
      jResult["dHeading"] = nullptr;

   if (!Position.bLatLon)
   {
      for (nlohmann::ordered_json& jValue : jResult)
         jValue = nullptr;
   }

   return jResult;
}

} // namespace RUBIDIUM
