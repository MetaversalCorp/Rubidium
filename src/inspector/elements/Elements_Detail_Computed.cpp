// Copyright 2026 Metaversal Corporation. All rights reserved.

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

static const double kPI = 3.14159265358979323846;

static std::string FormatDouble (double dValue)
{
   char acBuffer[64];

   std::snprintf (acBuffer, sizeof (acBuffer), "%g", dValue);

   return std::string (acBuffer);
}

static std::string FormatDegrees (double dRadians)
{
   char acBuffer[64];

   std::snprintf (acBuffer, sizeof (acBuffer), "%g\xC2\xB0", dRadians * 180.0 / kPI);   // UTF-8 degree sign

   return std::string (acBuffer);
}

static std::string FormatMetres (double dMetres)
{
   char acBuffer[64];

   std::snprintf (acBuffer, sizeof (acBuffer), "%g m", dMetres);

   return std::string (acBuffer);
}

// Hamilton product q1 * q2 (both unit quaternions, xyzw). Mirrors the engine's
// own MAP_OBJECT::QuatMultiply so the composed rotation matches the renderer.
static RMAP::MAP::MAP_OBJECT::QUAT QuatMultiply (const RMAP::MAP::MAP_OBJECT::QUAT& q1, const RMAP::MAP::MAP_OBJECT::QUAT& q2)
{
   RMAP::MAP::MAP_OBJECT::QUAT qResult;

   qResult.dW = q1.dW * q2.dW - q1.dX * q2.dX - q1.dY * q2.dY - q1.dZ * q2.dZ;
   qResult.dX = q1.dW * q2.dX + q1.dX * q2.dW + q1.dY * q2.dZ - q1.dZ * q2.dY;
   qResult.dY = q1.dW * q2.dY - q1.dX * q2.dZ + q1.dY * q2.dW + q1.dZ * q2.dX;
   qResult.dZ = q1.dW * q2.dZ + q1.dX * q2.dY - q1.dY * q2.dX + q1.dZ * q2.dW;

   return qResult;
}

// Rotate vVec by unit quaternion qRot (v' = q * v * q^-1), expanded to the
// standard vector form. Mirrors the engine's MAP_OBJECT::RotateByQuat.
static RMAP::MAP::MAP_OBJECT::VEC3 RotateByQuat (const RMAP::MAP::MAP_OBJECT::QUAT& qRot, const RMAP::MAP::MAP_OBJECT::VEC3& vVec)
{
   double dTx = 2.0 * (qRot.dY * vVec.dZ - qRot.dZ * vVec.dY);
   double dTy = 2.0 * (qRot.dZ * vVec.dX - qRot.dX * vVec.dZ);
   double dTz = 2.0 * (qRot.dX * vVec.dY - qRot.dY * vVec.dX);

   RMAP::MAP::MAP_OBJECT::VEC3 vResult;

   vResult.dX = vVec.dX + qRot.dW * dTx + (qRot.dY * dTz - qRot.dZ * dTy);
   vResult.dY = vVec.dY + qRot.dW * dTy + (qRot.dZ * dTx - qRot.dX * dTz);
   vResult.dZ = vVec.dZ + qRot.dW * dTz + (qRot.dX * dTy - qRot.dY * dTx);

   return vResult;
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
         // tmNow comes from the owning viewport's current simulation tick. The
         // terrestrial chain is time-invariant, but celestial nodes in the chain
         // (if any) resolve their live orbital transform at this tick.
         int64_t tmNow = 0;

         if (SNEEZE::FABRIC* pFabric = pNode->Fabric ())
         {
            if (SNEEZE::SCENE* pScene = pFabric->Scene ())
            {
               if (SNEEZE::CONTEXT* pContext = pScene->Context ())
               {
                  if (SNEEZE::VIEWPORT* pViewport = pContext->Viewport ())
                     tmNow = pViewport->m_tmNow;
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

         RMAP::MAP::MAP_OBJECT::VEC3 vPosition = { 0.0, 0.0, 0.0 };
         RMAP::MAP::MAP_OBJECT::QUAT qRotation = { 0.0, 0.0, 0.0, 1.0 };

         for (std::vector<SNEEZE::NODE*>::reverse_iterator it = apChain.rbegin (); it != apChain.rend (); ++it)
         {
            RMAP::MAP::MAP_OBJECT* pLink = (*it)->Map_Object ();

            if (pLink)
            {
               RMAP::MAP::MAP_OBJECT::VEC3 vLocal;
               RMAP::MAP::MAP_OBJECT::QUAT qLocal;

               pLink->Position (tmNow, vLocal);
               pLink->Rotation (tmNow, qLocal);

               vPosition = vPosition + RotateByQuat (qRotation, vLocal);
               qRotation = QuatMultiply (qRotation, qLocal);
            }
         }

         Set ("eldc-x", FormatDouble (vPosition.dX));
         Set ("eldc-y", FormatDouble (vPosition.dY));
         Set ("eldc-z", FormatDouble (vPosition.dZ));

         Set ("eldc-qx", FormatDouble (qRotation.dX));
         Set ("eldc-qy", FormatDouble (qRotation.dY));
         Set ("eldc-qz", FormatDouble (qRotation.dZ));
         Set ("eldc-qw", FormatDouble (qRotation.dW));

         // Tait-Bryan ZYX (roll=X, pitch=Y, yaw=Z), output in degrees.
         double dSinRoll  = 2.0 * (qRotation.dW * qRotation.dX + qRotation.dY * qRotation.dZ);
         double dCosRoll  = 1.0 - 2.0 * (qRotation.dX * qRotation.dX + qRotation.dY * qRotation.dY);
         double dRoll     = std::atan2 (dSinRoll, dCosRoll);

         double dSinPitch = 2.0 * (qRotation.dW * qRotation.dY - qRotation.dZ * qRotation.dX);
         double dPitch    = (std::fabs (dSinPitch) >= 1.0) ? std::copysign (kPI / 2.0, dSinPitch) : std::asin (dSinPitch);

         double dSinYaw   = 2.0 * (qRotation.dW * qRotation.dZ + qRotation.dX * qRotation.dY);
         double dCosYaw   = 1.0 - 2.0 * (qRotation.dY * qRotation.dY + qRotation.dZ * qRotation.dZ);
         double dYaw      = std::atan2 (dSinYaw, dCosYaw);

         Set ("eldc-roll",  FormatDegrees (dRoll));
         Set ("eldc-pitch", FormatDegrees (dPitch));
         Set ("eldc-yaw",   FormatDegrees (dYaw));

         // Geographic coordinates in the surface's ECEF frame (Z = north pole,
         // +X = Greenwich/0 deg, +Y = 90 deg E -- the terrestrial root's Rz(+90)
         // meridian fix is already folded into vPosition). Spherical model:
         //   latitude  = asin (z / r)          (north positive)
         //   longitude = atan2 (y, x)          (east positive, 0 at Greenwich)
         //   altitude  = r - surface radius    (metres above the sphere)
         double dRadius = std::sqrt (vPosition.dX * vPosition.dX + vPosition.dY * vPosition.dY + vPosition.dZ * vPosition.dZ);

         if (dRadius > 0.0)
         {
            double dLatitude  = std::asin (vPosition.dZ / dRadius);
            double dLongitude = std::atan2 (vPosition.dY, vPosition.dX);
            double dAltitude  = dRadius - pSurface->Map_Object ()->Radius ();

            Set ("eldc-lat", FormatDegrees (dLatitude));
            Set ("eldc-lon", FormatDegrees (dLongitude));
            Set ("eldc-alt", FormatMetres  (dAltitude));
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
