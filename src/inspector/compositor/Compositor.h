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

#ifndef RUBIDIUM_INSPECTOR_COMPOSITOR_H
#define RUBIDIUM_INSPECTOR_COMPOSITOR_H

#include "inspector/InspectorRml.h"

namespace RUBIDIUM
{

/*******************************************************************************************************************************
**                                                        Section                                                             **
*******************************************************************************************************************************/

// A section of the sheet. It keeps what it last showed, so its copy buttons
// can hand the values out in full.
class IW_COMPOSITOR_SECTION : public INSPECTOR_WIDGET
{
public:
   // The values of pRow, one of this section's rows, at full precision in the
   // units the row shows; empty when pRow is none of them.
   virtual std::vector<std::string> Row (const Rml::Element* pRow) const = 0;

   // Every value in the section at full precision, in the units of the
   // engine's snapshot.
   virtual nlohmann::ordered_json Json () const = 0;
};

/*******************************************************************************************************************************
**                                                         Time                                                               **
*******************************************************************************************************************************/

class IW_COMPOSITOR_TIME : public IW_COMPOSITOR_SECTION
{
public:
   IW_COMPOSITOR_TIME ();
   ~IW_COMPOSITOR_TIME () override;

   static INSPECTOR_WIDGET* Create () { return new IW_COMPOSITOR_TIME (); }
   const char* Id () override { return "comp-time"; }
   bool Initialize (Rml::Element* pContainer) override;

   void Update (const SNEEZE::VIEWPORT* pViewport);

   std::vector<std::string> Row  (const Rml::Element* pRow) const override;
   nlohmann::ordered_json   Json ()                         const override;

   enum eROW
   {
      kROW_CURRENT  = 0,
      kROW_VIEWPORT = 1,
      kROW_COUNT    = 2
   };

   enum eCOLUMN
   {
      kCOLUMN_LOCAL = 0,
      kCOLUMN_UTC   = 1,
      kCOLUMN_MTC   = 2,
      kCOLUMN_COUNT = 3
   };

private:
   struct INSTANT
   {
      int64_t ut;
      int64_t tt;
   };

   Rml::Element* m_apCell[kROW_COUNT][kCOLUMN_COUNT];
   INSTANT       m_aInstant[kROW_COUNT];
};

/*******************************************************************************************************************************
**                                                       Anchors                                                              **
*******************************************************************************************************************************/

class IW_COMPOSITOR_ANCHORS : public IW_COMPOSITOR_SECTION
{
public:
   IW_COMPOSITOR_ANCHORS ();
   ~IW_COMPOSITOR_ANCHORS () override;

   static INSPECTOR_WIDGET* Create () { return new IW_COMPOSITOR_ANCHORS (); }
   const char* Id () override { return "comp-anchors"; }
   bool Initialize (Rml::Element* pContainer) override;

   void Update (const SNEEZE::VIEWPORT::POSITION& Position);

   std::vector<std::string> Row  (const Rml::Element* pRow) const override;
   nlohmann::ordered_json   Json ()                         const override;

   enum eANCHOR
   {
      kANCHOR_UP       = 0,
      kANCHOR_CAMERA   = 1,
      kANCHOR_MOVEMENT = 2,
      kANCHOR_LOCATION = 3,
      kANCHOR_COUNT    = 4
   };

   enum eCOLUMN
   {
      kCOLUMN_NAME     = 0,
      kCOLUMN_CLASS    = 1,
      kCOLUMN_TYPE     = 2,
      kCOLUMN_OBJECT   = 3,
      kCOLUMN_DISTANCE = 4,
      kCOLUMN_COUNT    = 5
   };

private:
   Rml::Element*            m_apCell[kANCHOR_COUNT][kCOLUMN_COUNT];
   SNEEZE::VIEWPORT::ANCHOR m_aAnchor[kANCHOR_COUNT];
};

/*******************************************************************************************************************************
**                                                       Camera                                                               **
*******************************************************************************************************************************/

class IW_COMPOSITOR_CAMERA : public IW_COMPOSITOR_SECTION
{
public:
   IW_COMPOSITOR_CAMERA ();
   ~IW_COMPOSITOR_CAMERA () override;

   static INSPECTOR_WIDGET* Create () { return new IW_COMPOSITOR_CAMERA (); }
   const char* Id () override { return "comp-camera"; }
   bool Initialize (Rml::Element* pContainer) override;

   void Update (const SNEEZE::VIEWPORT::POSITION& Position);

   std::vector<std::string> Row  (const Rml::Element* pRow) const override;
   nlohmann::ordered_json   Json ()                         const override;

private:
   Rml::Element*              m_apCamera[3];
   Rml::Element*              m_apDirection[3];
   Rml::Element*              m_apRotation[4];
   Rml::Element*              m_apCamera_Local[3];
   Rml::Element*              m_apDirection_Local[3];
   Rml::Element*              m_apRotation_Local[4];
   SNEEZE::VIEWPORT::POSITION m_Position;
};

/*******************************************************************************************************************************
**                                                       Movement                                                             **
*******************************************************************************************************************************/

class IW_COMPOSITOR_MOVEMENT : public IW_COMPOSITOR_SECTION
{
public:
   IW_COMPOSITOR_MOVEMENT ();
   ~IW_COMPOSITOR_MOVEMENT () override;

   static INSPECTOR_WIDGET* Create () { return new IW_COMPOSITOR_MOVEMENT (); }
   const char* Id () override { return "comp-movement"; }
   bool Initialize (Rml::Element* pContainer) override;

   void Update (const SNEEZE::VIEWPORT::MOVEMENT& Movement);

   std::vector<std::string> Row  (const Rml::Element* pRow) const override;
   nlohmann::ordered_json   Json ()                         const override;

private:
   Rml::Element*              m_pAltitude;
   Rml::Element*              m_pMoveScale;
   Rml::Element*              m_pSpeed;
   Rml::Element*              m_pSpeed_Key;
   Rml::Element*              m_pSpeed_Shift;
   Rml::Element*              m_pWheelStep;
   SNEEZE::VIEWPORT::MOVEMENT m_Movement;
};

/*******************************************************************************************************************************
**                                                       Location                                                             **
*******************************************************************************************************************************/

class IW_COMPOSITOR_LOCATION : public IW_COMPOSITOR_SECTION
{
public:
   IW_COMPOSITOR_LOCATION ();
   ~IW_COMPOSITOR_LOCATION () override;

   static INSPECTOR_WIDGET* Create () { return new IW_COMPOSITOR_LOCATION (); }
   const char* Id () override { return "comp-location"; }
   bool Initialize (Rml::Element* pContainer) override;

   void Update (const SNEEZE::VIEWPORT::POSITION& Position);

   std::vector<std::string> Row  (const Rml::Element* pRow) const override;
   nlohmann::ordered_json   Json ()                         const override;

private:
   Rml::Element*              m_pLatitude;
   Rml::Element*              m_pLongitude;
   Rml::Element*              m_pAltitude;
   Rml::Element*              m_pSurfaceRadius;
   Rml::Element*              m_pHeading;
   Rml::Element*              m_pPitch;
   SNEEZE::VIEWPORT::POSITION m_Position;
};

/*******************************************************************************************************************************
**                                                       Rendering                                                            **
*******************************************************************************************************************************/

class IW_COMPOSITOR_RENDERING : public IW_COMPOSITOR_SECTION
{
public:
   IW_COMPOSITOR_RENDERING ();
   ~IW_COMPOSITOR_RENDERING () override;

   static INSPECTOR_WIDGET* Create () { return new IW_COMPOSITOR_RENDERING (); }
   const char* Id () override { return "comp-rendering"; }
   bool Initialize (Rml::Element* pContainer) override;

   void Update (const SNEEZE::VIEWPORT::RENDERING& Rendering);

   std::vector<std::string> Row  (const Rml::Element* pRow) const override;
   nlohmann::ordered_json   Json ()                         const override;

   enum eVALUE
   {
      kVALUE_DISPLAY    = 0,
      kVALUE_COMPOSITOR = 1,
      kVALUE_SIZE       = 2,
      kVALUE_SPHERE     = 3,
      kVALUE_CURVE      = 4,
      kVALUE_MESH       = 5,
      kVALUE_TICK       = 6,
      kVALUE_INPUT      = 7,
      kVALUE_SCENE      = 8,
      kVALUE_SUBMIT     = 9,
      kVALUE_RENDER     = 10,
      kVALUE_GPU        = 11,
      kVALUE_PUBLISH    = 12,
      kVALUE_COUNT      = 13
   };

   enum eWINDOW
   {
      kWINDOW_LAST  = 0,
      kWINDOW_TREND = 1,
      kWINDOW_COUNT = 2
   };

private:
   const SNEEZE::VIEWPORT::RENDERING_WINDOW& Window (int nWindow) const;

   Rml::Element*               m_apValue[kVALUE_COUNT][kWINDOW_COUNT];
   SNEEZE::VIEWPORT::RENDERING m_Rendering;
};

/*******************************************************************************************************************************
**                                                         View                                                               **
*******************************************************************************************************************************/

class IW_COMPOSITOR_VIEW : public IW_COMPOSITOR_SECTION
{
public:
   IW_COMPOSITOR_VIEW ();
   ~IW_COMPOSITOR_VIEW () override;

   static INSPECTOR_WIDGET* Create () { return new IW_COMPOSITOR_VIEW (); }
   const char* Id () override { return "comp-view"; }
   bool Initialize (Rml::Element* pContainer) override;

   void Update (const SNEEZE::VIEWPORT* pViewport, const SNEEZE::VIEWPORT::POSITION& Position);

   std::vector<std::string> Row  (const Rml::Element* pRow) const override;
   nlohmann::ordered_json   Json ()                         const override;

private:
   Rml::Element*              m_pSpread;
   Rml::Element*              m_pTimeScale;
   Rml::Element*              m_pTrailLength;
   Rml::Element*              m_pAmbient;
   Rml::Element*              m_pZoom;
   Rml::Element*              m_apUp[3];
   Rml::Element*              m_apUp_Local[3];
   float                      m_fSpread;
   float                      m_fTimeScale;
   float                      m_fTrailLength;
   float                      m_fAmbient;
   float                      m_fZoom;
   SNEEZE::VIEWPORT::POSITION m_Position;
};

/*******************************************************************************************************************************
**                                                   Compositor Frame                                                         **
*******************************************************************************************************************************/

class IW_COMPOSITOR : public INSPECTOR_WIDGET, public Rml::EventListener
{
public:
   IW_COMPOSITOR ();
   ~IW_COMPOSITOR () override;

   static INSPECTOR_WIDGET* Create () { return new IW_COMPOSITOR (); }
   const char* Id () override { return "compositor"; }
   bool Initialize (Rml::Element* pContainer) override;

   void ProcessEvent (Rml::Event& Event) override;

   void Update (const SNEEZE::VIEWPORT* pViewport);

   static std::string CommaGroup (double dValue, int nDecimals);

   // The shortest text that reads back as exactly the value, for a copy;
   // nPower shifts the decimal point (-3 gives a metre value in km).
   static std::string Exact (double dValue, int nPower = 0);
   static std::string Exact (float fValue);

   enum eWIDGET
   {
      kWIDGET_TIME      = 0,
      kWIDGET_ANCHORS   = 1,
      kWIDGET_CAMERA    = 2,
      kWIDGET_MOVEMENT  = 3,
      kWIDGET_LOCATION  = 4,
      kWIDGET_RENDERING = 5,
      kWIDGET_VIEW      = 6,
      kWIDGET_COUNT     = 7
   };

private:
   int  Section      (const Rml::Element* pElement) const;
   void Row_Copy     (Rml::Element* pRow);
   void Section_Copy (Rml::Element* pButton);

   static const char*           s_sRml;
   static const char* const     s_asSection[kWIDGET_COUNT];
   static const FN_CREATEWIDGET s_afnCreateWidget[kWIDGET_COUNT];

   std::vector<Rml::Element*> m_apSections;
};

} // namespace RUBIDIUM

#endif // RUBIDIUM_INSPECTOR_COMPOSITOR_H
