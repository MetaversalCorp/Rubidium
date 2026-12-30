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
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span><span class="comp-title">Anchors</span><div class="comp-copy-section">&#xE14D;</div></div>
<div class="detail-section-body">
<div class="comp-row comp-head"><div class="comp-label"></div><div class="comp-value comp-text comp-name">Name</div><div class="comp-value comp-text comp-class">Class</div><div class="comp-value comp-text comp-type">Type</div><div class="comp-value comp-object">Object</div><div class="comp-value">Distance</div></div>
<div class="comp-row"><div class="comp-label">Up</div><div class="comp-value comp-text comp-name" id="comp-val-anchor-up-name">--</div><div class="comp-value comp-text comp-class" id="comp-val-anchor-up-class">--</div><div class="comp-value comp-text comp-type" id="comp-val-anchor-up-type">--</div><div class="comp-value comp-object" id="comp-val-anchor-up-object">--</div><div class="comp-value" id="comp-val-anchor-up-distance">--</div><div class="comp-unit">km</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Camera</div><div class="comp-value comp-text comp-name" id="comp-val-anchor-camera-name">--</div><div class="comp-value comp-text comp-class" id="comp-val-anchor-camera-class">--</div><div class="comp-value comp-text comp-type" id="comp-val-anchor-camera-type">--</div><div class="comp-value comp-object" id="comp-val-anchor-camera-object">--</div><div class="comp-value" id="comp-val-anchor-camera-distance">--</div><div class="comp-unit">km</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Movement</div><div class="comp-value comp-text comp-name" id="comp-val-anchor-movement-name">--</div><div class="comp-value comp-text comp-class" id="comp-val-anchor-movement-class">--</div><div class="comp-value comp-text comp-type" id="comp-val-anchor-movement-type">--</div><div class="comp-value comp-object" id="comp-val-anchor-movement-object">--</div><div class="comp-value" id="comp-val-anchor-movement-distance">--</div><div class="comp-unit">km</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Location</div><div class="comp-value comp-text comp-name" id="comp-val-anchor-location-name">--</div><div class="comp-value comp-text comp-class" id="comp-val-anchor-location-class">--</div><div class="comp-value comp-text comp-type" id="comp-val-anchor-location-type">--</div><div class="comp-value comp-object" id="comp-val-anchor-location-object">--</div><div class="comp-value" id="comp-val-anchor-location-distance">--</div><div class="comp-unit">km</div><div class="comp-copy">&#xE14D;</div></div>
</div>
)rml";

// A cell's id is "comp-val-anchor-<row>-<column>".
static const char* const s_asAnchor[IW_COMPOSITOR_ANCHORS::kANCHOR_COUNT] = { "up", "camera", "movement", "location", };
static const char* const s_asColumn[IW_COMPOSITOR_ANCHORS::kCOLUMN_COUNT] = { "name", "class", "type", "object", "distance", };

IW_COMPOSITOR_ANCHORS::IW_COMPOSITOR_ANCHORS () :
   m_apCell  { },
   m_aAnchor { }
{
}

IW_COMPOSITOR_ANCHORS::~IW_COMPOSITOR_ANCHORS ()
{
}

bool IW_COMPOSITOR_ANCHORS::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      bResult = true;

      for (int nAnchor = 0; nAnchor < kANCHOR_COUNT; nAnchor++)
      {
         for (int nColumn = 0; nColumn < kCOLUMN_COUNT; nColumn++)
         {
            m_apCell[nAnchor][nColumn] = m_pContainer->GetElementById (std::string ("comp-val-anchor-") + s_asAnchor[nAnchor] + "-" + s_asColumn[nColumn]);
            bResult                    = bResult  &&  m_apCell[nAnchor][nColumn] != nullptr;
         }
      }
   }

   return bResult;
}

void IW_COMPOSITOR_ANCHORS::Update (const SNEEZE::VIEWPORT::POSITION& Position)
{
   m_aAnchor[kANCHOR_UP]       = Position.Anchor_Up;
   m_aAnchor[kANCHOR_CAMERA]   = Position.Anchor_Camera;
   m_aAnchor[kANCHOR_MOVEMENT] = Position.Anchor_Movement;
   m_aAnchor[kANCHOR_LOCATION] = Position.Anchor_Location;

   for (int nAnchor = 0; nAnchor < kANCHOR_COUNT; nAnchor++)
   {
      const SNEEZE::VIEWPORT::ANCHOR& Anchor = m_aAnchor[nAnchor];
      Rml::Element* const*            apCell = m_apCell[nAnchor];

      if (Anchor.bValid)
      {
         apCell[kCOLUMN_NAME]    ->SetInnerRML (UTILS::Escape (Anchor.sName,  false));
         apCell[kCOLUMN_CLASS]   ->SetInnerRML (UTILS::Escape (Anchor.sClass, false));
         apCell[kCOLUMN_TYPE]    ->SetInnerRML (UTILS::Escape (Anchor.sType,  false));
         apCell[kCOLUMN_OBJECT]  ->SetInnerRML (std::to_string (Anchor.qwObjectIx));
         apCell[kCOLUMN_DISTANCE]->SetInnerRML ((Anchor.dDistance >= 0.0) ? IW_COMPOSITOR::CommaGroup (Anchor.dDistance / 1000.0, 4) : std::string ("--"));
      }
      else
      {
         for (int nColumn = 0; nColumn < kCOLUMN_COUNT; nColumn++)
            apCell[nColumn]->SetInnerRML ("--");
      }
   }
}

std::vector<std::string> IW_COMPOSITOR_ANCHORS::Row (const Rml::Element* pRow) const
{
   std::vector<std::string> asResult;

   for (int nAnchor = 0; nAnchor < kANCHOR_COUNT; nAnchor++)
   {
      if (pRow == m_apCell[nAnchor][0]->GetParentNode ())
      {
         const SNEEZE::VIEWPORT::ANCHOR& Anchor = m_aAnchor[nAnchor];

         if (Anchor.bValid)
            asResult = { Anchor.sName, Anchor.sClass, Anchor.sType, std::to_string (Anchor.qwObjectIx), (Anchor.dDistance >= 0.0) ? IW_COMPOSITOR::Exact (Anchor.dDistance, -3) : std::string ("--"), };
         else
            asResult.assign (kCOLUMN_COUNT, "--");
      }
   }

   return asResult;
}

nlohmann::ordered_json IW_COMPOSITOR_ANCHORS::Json () const
{
   static const char* const s_asRow[kANCHOR_COUNT] = { "Up", "Camera", "Movement", "Location", };

   nlohmann::ordered_json jResult = nlohmann::ordered_json::object ();

   for (int nAnchor = 0; nAnchor < kANCHOR_COUNT; nAnchor++)
   {
      const SNEEZE::VIEWPORT::ANCHOR& Anchor = m_aAnchor[nAnchor];
      nlohmann::ordered_json          jRow   = nullptr;

      if (Anchor.bValid)
      {
         jRow               = nlohmann::ordered_json::object ();
         jRow["sName"]      = Anchor.sName;
         jRow["sClass"]     = Anchor.sClass;
         jRow["sType"]      = Anchor.sType;
         jRow["qwObjectIx"] = Anchor.qwObjectIx;

         if (Anchor.dDistance >= 0.0)
            jRow["dDistance"] = Anchor.dDistance;
         else
            jRow["dDistance"] = nullptr;
      }

      jResult[s_asRow[nAnchor]] = jRow;
   }

   return jResult;
}

} // namespace RUBIDIUM
