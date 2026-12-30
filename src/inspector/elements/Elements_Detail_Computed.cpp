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

#include "inspector/elements/Elements.h"
#include "inspector/common/Collapse.h"

using namespace RUBIDIUM;

static const char* s_sRml =
R"rml(
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span> Position (relative to the surface)</div>
<div class="detail-section-body">
   <div class="detail-kv"><div class="detail-key">Surface:</div><div class="detail-value" id="eldc-surface"></div></div>
   <div class="detail-kv"><div class="detail-key">X:</div><div class="detail-value" id="eldc-x"></div></div>
   <div class="detail-kv"><div class="detail-key">Y:</div><div class="detail-value" id="eldc-y"></div></div>
   <div class="detail-kv"><div class="detail-key">Z:</div><div class="detail-value" id="eldc-z"></div></div>
</div>
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span> Coordinates</div>
<div class="detail-section-body">
   <div class="detail-kv"><div class="detail-key">Latitude:</div><div class="detail-value" id="eldc-lat"></div></div>
   <div class="detail-kv"><div class="detail-key">Longitude:</div><div class="detail-value" id="eldc-lon"></div></div>
   <div class="detail-kv"><div class="detail-key">Altitude:</div><div class="detail-value" id="eldc-alt"></div></div>
</div>
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span> Rotation (relative to the surface)</div>
<div class="detail-section-body">
   <div class="detail-kv"><div class="detail-key">Quaternion X:</div><div class="detail-value" id="eldc-qx"></div></div>
   <div class="detail-kv"><div class="detail-key">Quaternion Y:</div><div class="detail-value" id="eldc-qy"></div></div>
   <div class="detail-kv"><div class="detail-key">Quaternion Z:</div><div class="detail-value" id="eldc-qz"></div></div>
   <div class="detail-kv"><div class="detail-key">Quaternion W:</div><div class="detail-value" id="eldc-qw"></div></div>
</div>
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span> Euler Rotation</div>
<div class="detail-section-body">
   <div class="detail-kv"><div class="detail-key">Euler Roll (X):</div><div class="detail-value" id="eldc-roll"></div></div>
   <div class="detail-kv"><div class="detail-key">Euler Pitch (Y):</div><div class="detail-value" id="eldc-pitch"></div></div>
   <div class="detail-kv"><div class="detail-key">Euler Yaw (Z):</div><div class="detail-value" id="eldc-yaw"></div></div>
</div>
)rml";

static std::string FormatDouble (double dValue)
{
   char acBuffer[64];

   std::snprintf (acBuffer, sizeof (acBuffer), "%g", dValue);

   return std::string (acBuffer);
}

static std::string FormatDegrees (double dRadians)
{
   char acBuffer[64];

   std::snprintf (acBuffer, sizeof (acBuffer), "%g\xC2\xB0", ECLIPS3::Degrees (dRadians));   // UTF-8 degree sign

   return std::string (acBuffer);
}

static std::string FormatMetres (double dMetres)
{
   char acBuffer[64];

   std::snprintf (acBuffer, sizeof (acBuffer), "%g m", dMetres);

   return std::string (acBuffer);
}

// The parent of pNode in the SOM, crossing a fabric-attachment boundary when
// pNode is a fabric root (its NODE::Parent() is null): the attaching node in the
// parent fabric continues the chain. Returns null at the top of the SOM.
static SNEEZE::NODE* ParentCrossFabric (SNEEZE::NODE* pNode)
{
   SNEEZE::NODE* pParent = pNode ? pNode->Parent () : nullptr;

   if (!pParent  &&  pNode)
   {
      if (SNEEZE::FABRIC* pFabric = pNode->Fabric ())
         pParent = pFabric->Node_Attach ();
   }

   return pParent;
}

// The nearest ancestor that is the celestial SURFACE (the planet's surface, e.g.
// "Earth Surface"), identified by type -- class CELESTIAL + type SURFACE -- not a
// hardcoded ObjectIx. Returns null when the node has no surface ancestor (e.g. a
// celestial body, or the SOM root).
static SNEEZE::NODE* FindSurfaceAncestor (SNEEZE::NODE* pNode)
{
   SNEEZE::NODE* pSurface = nullptr;
   SNEEZE::NODE* pWalk    = pNode ? ParentCrossFabric (pNode) : nullptr;

   while (pWalk  &&  !pSurface)
   {
      RMAP::MAP::MAP_OBJECT* pMap = pWalk->Map_Object ();

      if (pMap
       && pMap->m_wClass == RMAP::MAP::MAP_OBJECT_CLASS_CELESTIAL
       && pMap->m_POD.Type.bType == RMAP::MAP::MAP_OBJECT_CELESTIAL::MAP_OBJECT_TYPE_CELESTIAL_SURFACE)
         pSurface = pWalk;
      else
         pWalk = ParentCrossFabric (pWalk);
   }

   return pSurface;
}

IW_ELEMENTS_DETAIL_COMPUTED::IW_ELEMENTS_DETAIL_COMPUTED ()
{
}

IW_ELEMENTS_DETAIL_COMPUTED::~IW_ELEMENTS_DETAIL_COMPUTED ()
{
   COLLAPSE::Detach (this, m_apSections);
}

bool IW_ELEMENTS_DETAIL_COMPUTED::Initialize (Rml::Element* pContainer)
{
   m_pContainer = pContainer;

   m_pContainer->SetInnerRML (s_sRml);

   COLLAPSE::Attach (m_pContainer, this, m_apSections);

   return true;
}

void IW_ELEMENTS_DETAIL_COMPUTED::ShowNode (SNEEZE::NODE* pNode)
{
   if (m_pContainer)
   {
      const std::string sEmpty = "&#8212;";   // em dash

      auto Set = [this, &sEmpty] (const char* sId, const std::string& sValue)
      {
         if (Rml::Element* pEl = m_pContainer->GetElementById (sId))
            pEl->SetInnerRML (sValue.empty () ? sEmpty : UTILS::Escape (sValue));
      };

      // The transform is resolved in the SURFACE's frame (the planet's surface,
      // e.g. "Earth Surface") rather than the immediate parent's: a terrestrial
      // object's authored transform is relative to its parent tile, so the useful
      // "where on the globe" value is the chain accumulated down from the surface.
      SNEEZE::NODE* pSurface = FindSurfaceAncestor (pNode);

      if (pSurface)
      {
         std::string sName = pSurface->Name ();
         Set ("eldc-surface", sName.empty () ? std::string ("(unnamed)") : sName);
      }
      else
      {
         Set ("eldc-surface", std::string ("(none)"));
      }

      if (pNode  &&  pNode->Map_Object ()  &&  pSurface)
      {
         // ttNow comes from the owning viewport's current simulation tick. The
         // terrestrial chain is time-invariant, but celestial nodes in the chain
         // (if any) resolve their live orbital transform at this tick.
         int64_t ttNow = 0;

         if (SNEEZE::FABRIC* pFabric = pNode->Fabric ())
         {
            if (SNEEZE::SCENE* pScene = pFabric->Scene ())
            {
               if (SNEEZE::CONTEXT* pContext = pScene->Context ())
               {
                  if (SNEEZE::VIEWPORT* pViewport = pContext->Viewport ())
                     ttNow = pViewport->m_ttNow;
               }
            }
         }

         // Collect the chain from the node up to (but not including) the surface,
         // then compose top-down in the surface frame. Each link is rigid --
         // position + rotation, unit scale -- so a quaternion/translation
         // accumulation matches the matrix TRS the renderer uses:
         //   P_surface = P_surface + q_surface (x) p_local ;  q_surface = q_surface * q_local
         // The surface's own transform (incl. its diurnal spin) is the reference
         // frame and is deliberately not included, so the result is time-invariant.
         std::vector<SNEEZE::NODE*> apChain;

         for (SNEEZE::NODE* pWalk = pNode; pWalk  &&  pWalk != pSurface; pWalk = ParentCrossFabric (pWalk))
            apChain.push_back (pWalk);

         ECLIPS3::DPOINT3 dp3Position = { 0.0, 0.0, 0.0 };
         ECLIPS3::DQUAT4  dq4Rotation = ECLIPS3::DQUAT4::Identity ();

         for (std::vector<SNEEZE::NODE*>::reverse_iterator it = apChain.rbegin (); it != apChain.rend (); ++it)
         {
            RMAP::MAP::MAP_OBJECT* pLink = (*it)->Map_Object ();

            if (pLink)
            {
               dp3Position += dq4Rotation.Rotate (pLink->Position (ttNow).Vector ());
               dq4Rotation *= pLink->Rotation (ttNow);
            }
         }

         Set ("eldc-x", FormatDouble (dp3Position.dX));
         Set ("eldc-y", FormatDouble (dp3Position.dY));
         Set ("eldc-z", FormatDouble (dp3Position.dZ));

         Set ("eldc-qx", FormatDouble (dq4Rotation.dX));
         Set ("eldc-qy", FormatDouble (dq4Rotation.dY));
         Set ("eldc-qz", FormatDouble (dq4Rotation.dZ));
         Set ("eldc-qw", FormatDouble (dq4Rotation.dW));

         // Tait-Bryan ZYX (roll=X, pitch=Y, yaw=Z), output in degrees.
         double dSinRoll  = 2.0 * (dq4Rotation.dW * dq4Rotation.dX + dq4Rotation.dY * dq4Rotation.dZ);
         double dCosRoll  = 1.0 - 2.0 * (dq4Rotation.dX * dq4Rotation.dX + dq4Rotation.dY * dq4Rotation.dY);
         double dRoll     = std::atan2 (dSinRoll, dCosRoll);

         double dSinPitch = 2.0 * (dq4Rotation.dW * dq4Rotation.dY - dq4Rotation.dZ * dq4Rotation.dX);
         double dPitch    = (std::fabs (dSinPitch) >= 1.0) ? std::copysign (ECLIPS3::HALF_PI, dSinPitch) : std::asin (dSinPitch);

         double dSinYaw   = 2.0 * (dq4Rotation.dW * dq4Rotation.dZ + dq4Rotation.dX * dq4Rotation.dY);
         double dCosYaw   = 1.0 - 2.0 * (dq4Rotation.dY * dq4Rotation.dY + dq4Rotation.dZ * dq4Rotation.dZ);
         double dYaw      = std::atan2 (dSinYaw, dCosYaw);

         Set ("eldc-roll",  FormatDegrees (dRoll));
         Set ("eldc-pitch", FormatDegrees (dPitch));
         Set ("eldc-yaw",   FormatDegrees (dYaw));

         // Geodetic coordinates on the surface's ellipsoid, in its own frame
         // (Z = north pole, +X = longitude 0, +Y = 90 deg E): latitude north
         // positive, longitude east positive, altitude in metres above the
         // ellipsoid along its normal. The semi-axes are the surface's bound,
         // a Y or Z of 0 taking X's, as the engine draws it.
         const double*        adBound    = pSurface->Map_Object ()->m_POD.Bound.d3Max;
         ECLIPS3::DELLIPSOID6 de6Surface = { { 0.0, 0.0, 0.0 }, { adBound[0], (adBound[1] > 0.0) ? adBound[1] : adBound[0], (adBound[2] > 0.0) ? adBound[2] : adBound[0] } };

         if (de6Surface.dd3Radius.Minimum () > 0.0  &&  dp3Position.Vector ().Length () > 0.0)
         {
            ECLIPS3::DGEODETIC3 dgd3Position = de6Surface.Geodetic (dp3Position);

            Set ("eldc-lat", FormatDegrees (dgd3Position.dLatitude));
            Set ("eldc-lon", FormatDegrees (dgd3Position.dLongitude));
            Set ("eldc-alt", FormatMetres  (dgd3Position.dAltitude));
         }
         else
         {
            Set ("eldc-lat", std::string ());
            Set ("eldc-lon", std::string ());
            Set ("eldc-alt", std::string ());
         }
      }
      else
      {
         Set ("eldc-x", std::string ());
         Set ("eldc-y", std::string ());
         Set ("eldc-z", std::string ());

         Set ("eldc-qx", std::string ());
         Set ("eldc-qy", std::string ());
         Set ("eldc-qz", std::string ());
         Set ("eldc-qw", std::string ());

         Set ("eldc-roll",  std::string ());
         Set ("eldc-pitch", std::string ());
         Set ("eldc-yaw",   std::string ());

         Set ("eldc-lat", std::string ());
         Set ("eldc-lon", std::string ());
         Set ("eldc-alt", std::string ());
      }
   }
}

void IW_ELEMENTS_DETAIL_COMPUTED::ProcessEvent (Rml::Event& Event)
{
   Rml::Element* pHeader = Event.GetCurrentElement ();

   if (COLLAPSE::Toggle (pHeader))
   {
      Rml::Element* pArrow = pHeader->GetFirstChild ();

      if (pArrow)
         pArrow->SetInnerRML (pHeader->IsClassSet ("collapsed") ? "&#xE5C6;" : "&#xE5C5;");
   }
}
