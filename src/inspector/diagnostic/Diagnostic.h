// Copyright 2026 Metaversal Corporation. All rights reserved.

#ifndef RUBIDIUM_INSPECTOR_DIAGNOSTIC_H
#define RUBIDIUM_INSPECTOR_DIAGNOSTIC_H

#include "inspector/InspectorRml.h"

namespace RUBIDIUM
{

/*******************************************************************************************************************************
**                                                       Movement                                                             **
*******************************************************************************************************************************/

class IW_DIAGNOSTIC_MOVEMENT : public INSPECTOR_WIDGET
{
public:
   IW_DIAGNOSTIC_MOVEMENT ();
   ~IW_DIAGNOSTIC_MOVEMENT () override;

   static INSPECTOR_WIDGET* Create () { return new IW_DIAGNOSTIC_MOVEMENT (); }
   const char* Id () override { return "diag-movement"; }
   bool Initialize (Rml::Element* pContainer) override;

   void Update (const SNEEZE::VIEWPORT::MOVEMENT& Movement);

private:
   Rml::Element* m_pSpeed;
   Rml::Element* m_pRootDist;
   Rml::Element* m_pMoveScale;
};

/*******************************************************************************************************************************
**                                                       Position                                                             **
*******************************************************************************************************************************/

class IW_DIAGNOSTIC_POSITION : public INSPECTOR_WIDGET
{
public:
   IW_DIAGNOSTIC_POSITION ();
   ~IW_DIAGNOSTIC_POSITION () override;

   static INSPECTOR_WIDGET* Create () { return new IW_DIAGNOSTIC_POSITION (); }
   const char* Id () override { return "diag-position"; }
   bool Initialize (Rml::Element* pContainer) override;

   void Update (const SNEEZE::VIEWPORT::POSITION& Position);

private:
   Rml::Element* m_pAnchor;
   Rml::Element* m_pLatitude;
   Rml::Element* m_pLongitude;
   Rml::Element* m_pAltSurface;
   Rml::Element* m_pFps;
   Rml::Element* m_pCamera;
   Rml::Element* m_pCamera_Body;
   Rml::Element* m_pDirection;
   Rml::Element* m_pDirection_Body;
};

/*******************************************************************************************************************************
**                                                   Diagnostic Frame                                                         **
*******************************************************************************************************************************/

class IW_DIAGNOSTIC : public INSPECTOR_WIDGET, public Rml::EventListener
{
public:
   IW_DIAGNOSTIC ();
   ~IW_DIAGNOSTIC () override;

   static INSPECTOR_WIDGET* Create () { return new IW_DIAGNOSTIC (); }
   const char* Id () override { return "diagnostic"; }
   bool Initialize (Rml::Element* pContainer) override;

   void ProcessEvent (Rml::Event& Event) override;

   IW_DIAGNOSTIC_MOVEMENT* Movement () const;
   IW_DIAGNOSTIC_POSITION* Position () const;

   static std::string CommaGroup (double dValue, int nDecimals);

   enum eWIDGET
   {
      kWIDGET_MOVEMENT = 0,
      kWIDGET_POSITION = 1,
      kWIDGET_COUNT    = 2
   };

private:
   static const char*           s_sRml;
   static const FN_CREATEWIDGET s_afnCreateWidget[kWIDGET_COUNT];
};

} // namespace RUBIDIUM

#endif // RUBIDIUM_INSPECTOR_DIAGNOSTIC_H
