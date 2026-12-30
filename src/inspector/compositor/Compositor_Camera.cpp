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
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span><span class="comp-title">Camera</span><div class="comp-copy-section">&#xE14D;</div></div>
<div class="detail-section-body">
<div class="comp-row comp-head"><div class="comp-label">World</div><div class="comp-value">X</div><div class="comp-unit"></div><div class="comp-value">Y</div><div class="comp-unit"></div><div class="comp-value">Z</div><div class="comp-unit"></div><div class="comp-value comp-w">W</div><div class="comp-unit"></div></div>
<div class="comp-row"><div class="comp-label">Position</div><div class="comp-value" id="comp-val-camera-x">--</div><div class="comp-unit">km</div><div class="comp-value" id="comp-val-camera-y">--</div><div class="comp-unit">km</div><div class="comp-value" id="comp-val-camera-z">--</div><div class="comp-unit">km</div><div class="comp-blank"></div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Direction</div><div class="comp-value" id="comp-val-direction-x">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-direction-y">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-direction-z">--</div><div class="comp-unit"></div><div class="comp-blank"></div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Rotation</div><div class="comp-value" id="comp-val-rotation-x">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-rotation-y">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-rotation-z">--</div><div class="comp-unit"></div><div class="comp-value comp-w" id="comp-val-rotation-w">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row comp-head"><div class="comp-label">Local</div><div class="comp-value">X</div><div class="comp-unit"></div><div class="comp-value">Y</div><div class="comp-unit"></div><div class="comp-value">Z</div><div class="comp-unit"></div><div class="comp-value comp-w">W</div><div class="comp-unit"></div></div>
<div class="comp-row"><div class="comp-label">Position</div><div class="comp-value" id="comp-val-camera-local-x">--</div><div class="comp-unit">km</div><div class="comp-value" id="comp-val-camera-local-y">--</div><div class="comp-unit">km</div><div class="comp-value" id="comp-val-camera-local-z">--</div><div class="comp-unit">km</div><div class="comp-blank"></div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Direction</div><div class="comp-value" id="comp-val-direction-local-x">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-direction-local-y">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-direction-local-z">--</div><div class="comp-unit"></div><div class="comp-blank"></div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Rotation</div><div class="comp-value" id="comp-val-rotation-local-x">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-rotation-local-y">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-rotation-local-z">--</div><div class="comp-unit"></div><div class="comp-value comp-w" id="comp-val-rotation-local-w">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
</div>
)rml";

// The cells of a row are "<sPrefix>-x", "-y", "-z" and, in a rotation row, "-w".
static bool Cells_Find (Rml::Element* pContainer, const std::string& sPrefix, Rml::Element* apValue[], int nCell)
{
   static const char* const s_asAxis[4] = { "-x", "-y", "-z", "-w", };
   bool                     bResult     = true;

   for (int nAxis = 0; nAxis < nCell; nAxis++)
   {
      apValue[nAxis] = pContainer->GetElementById (sPrefix + s_asAxis[nAxis]);
      bResult        = bResult  &&  apValue[nAxis] != nullptr;
   }

   return bResult;
}

static void Vector_Set (Rml::Element* const apValue[3], double dX, double dY, double dZ, double dScale, int nDecimals)
{
   apValue[0]->SetInnerRML (IW_COMPOSITOR::CommaGroup (dX * dScale, nDecimals));
   apValue[1]->SetInnerRML (IW_COMPOSITOR::CommaGroup (dY * dScale, nDecimals));
   apValue[2]->SetInnerRML (IW_COMPOSITOR::CommaGroup (dZ * dScale, nDecimals));
}

static void Rotation_Set (Rml::Element* const apValue[4], const ECLIPS3::DQUAT4& dq4Rotation)
{
   Vector_Set (apValue, dq4Rotation.dX, dq4Rotation.dY, dq4Rotation.dZ, 1.0, 6);
   apValue[3]->SetInnerRML (IW_COMPOSITOR::CommaGroup (dq4Rotation.dW, 6));
}

// A row's values at full precision; nPower -3 gives a position in km.
static std::vector<std::string> Vector_Text (double dX, double dY, double dZ, int nPower)
{
   std::vector<std::string> asResult = { IW_COMPOSITOR::Exact (dX, nPower), IW_COMPOSITOR::Exact (dY, nPower), IW_COMPOSITOR::Exact (dZ, nPower), };

   return asResult;
}

static std::vector<std::string> Rotation_Text (const ECLIPS3::DQUAT4& dq4Rotation)
{
   std::vector<std::string> asResult = Vector_Text (dq4Rotation.dX, dq4Rotation.dY, dq4Rotation.dZ, 0);

   asResult.push_back (IW_COMPOSITOR::Exact (dq4Rotation.dW));

   return asResult;
}

// One of the World and Local groups, in metres.
static nlohmann::ordered_json Frame_Json (double dX, double dY, double dZ, const ECLIPS3::DVECTOR3& dv3Direction, const ECLIPS3::DQUAT4& dq4Rotation)
{
   nlohmann::ordered_json jResult = nlohmann::ordered_json::object ();

   jResult["dp3Position"]  = { dX, dY, dZ, };
   jResult["dv3Direction"] = { dv3Direction.dX, dv3Direction.dY, dv3Direction.dZ, };
   jResult["dq4Rotation"]  = { dq4Rotation.dX, dq4Rotation.dY, dq4Rotation.dZ, dq4Rotation.dW, };

   return jResult;
}

IW_COMPOSITOR_CAMERA::IW_COMPOSITOR_CAMERA () :
   m_apCamera          { },
   m_apDirection       { },
   m_apRotation        { },
   m_apCamera_Local    { },
   m_apDirection_Local { },
   m_apRotation_Local  { },
   m_Position          { }
{
}

IW_COMPOSITOR_CAMERA::~IW_COMPOSITOR_CAMERA ()
{
}

bool IW_COMPOSITOR_CAMERA::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      bool bCamera          = Cells_Find (m_pContainer, "comp-val-camera",          m_apCamera,          3);
      bool bDirection       = Cells_Find (m_pContainer, "comp-val-direction",       m_apDirection,       3);
      bool bRotation        = Cells_Find (m_pContainer, "comp-val-rotation",        m_apRotation,        4);
      bool bCamera_Local    = Cells_Find (m_pContainer, "comp-val-camera-local",    m_apCamera_Local,    3);
      bool bDirection_Local = Cells_Find (m_pContainer, "comp-val-direction-local", m_apDirection_Local, 3);
      bool bRotation_Local  = Cells_Find (m_pContainer, "comp-val-rotation-local",  m_apRotation_Local,  4);

      bResult = (bCamera  &&  bDirection  &&  bRotation  &&  bCamera_Local  &&  bDirection_Local  &&  bRotation_Local);
   }

   return bResult;
}

void IW_COMPOSITOR_CAMERA::Update (const SNEEZE::VIEWPORT::POSITION& Position)
{
   m_Position = Position;

   Vector_Set   (m_apCamera,    Position.dp3Eye.dX,     Position.dp3Eye.dY,     Position.dp3Eye.dZ,     0.001, 4);
   Vector_Set   (m_apDirection, Position.dv3Forward.dX, Position.dv3Forward.dY, Position.dv3Forward.dZ, 1.0,   6);
   Rotation_Set (m_apRotation,  Position.dq4Rotation);

   Vector_Set   (m_apCamera_Local,    Position.dv3Eye_Local.dX,     Position.dv3Eye_Local.dY,     Position.dv3Eye_Local.dZ,     0.001, 4);
   Vector_Set   (m_apDirection_Local, Position.dv3Forward_Local.dX, Position.dv3Forward_Local.dY, Position.dv3Forward_Local.dZ, 1.0,   6);
   Rotation_Set (m_apRotation_Local,  Position.dq4Rotation_Local);
}

std::vector<std::string> IW_COMPOSITOR_CAMERA::Row (const Rml::Element* pRow) const
{
   const SNEEZE::VIEWPORT::POSITION& Position = m_Position;
   std::vector<std::string>          asResult;

   if (pRow == m_apCamera[0]->GetParentNode ())
      asResult = Vector_Text (Position.dp3Eye.dX, Position.dp3Eye.dY, Position.dp3Eye.dZ, -3);
   else if (pRow == m_apDirection[0]->GetParentNode ())
      asResult = Vector_Text (Position.dv3Forward.dX, Position.dv3Forward.dY, Position.dv3Forward.dZ, 0);
   else if (pRow == m_apRotation[0]->GetParentNode ())
      asResult = Rotation_Text (Position.dq4Rotation);
   else if (pRow == m_apCamera_Local[0]->GetParentNode ())
      asResult = Vector_Text (Position.dv3Eye_Local.dX, Position.dv3Eye_Local.dY, Position.dv3Eye_Local.dZ, -3);
   else if (pRow == m_apDirection_Local[0]->GetParentNode ())
      asResult = Vector_Text (Position.dv3Forward_Local.dX, Position.dv3Forward_Local.dY, Position.dv3Forward_Local.dZ, 0);
   else if (pRow == m_apRotation_Local[0]->GetParentNode ())
      asResult = Rotation_Text (Position.dq4Rotation_Local);

   return asResult;
}

nlohmann::ordered_json IW_COMPOSITOR_CAMERA::Json () const
{
   const SNEEZE::VIEWPORT::POSITION& Position = m_Position;
   nlohmann::ordered_json            jResult  = nlohmann::ordered_json::object ();

   jResult["World"] = Frame_Json (Position.dp3Eye.dX,       Position.dp3Eye.dY,       Position.dp3Eye.dZ,       Position.dv3Forward,       Position.dq4Rotation);
   jResult["Local"] = Frame_Json (Position.dv3Eye_Local.dX, Position.dv3Eye_Local.dY, Position.dv3Eye_Local.dZ, Position.dv3Forward_Local, Position.dq4Rotation_Local);

   return jResult;
}

} // namespace RUBIDIUM
