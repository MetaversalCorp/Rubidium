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

#include "AppFrameTab_SDL.h"
#include "Brand.h"

using namespace RUBIDIUM;

/*******************************************************************************************************************************
**                                                      Class: CONTEXT_HOST                                                   **
*******************************************************************************************************************************/

class CONTEXT_HOST : public SNEEZE::ICONTEXT
{
public:
   CONTEXT_HOST (RUBIDIUM::INSPECTOR_RML** ppInspectorRml, TABHUD* pTabHud) :
      m_ppInspectorRml (ppInspectorRml),
      m_pTabHud        (pTabHud)
   {
   }

   void OnPrimaryOpened (SNEEZE::FABRIC* pFabric, const std::string& sUrl, SNEEZE::USER_DEFAULT& User) override
   {
      m_pTabHud->Primary_Opened (pFabric, sUrl, User);
   }

   void OnNetworkCacheCreated (SNEEZE::CACHE* pCache) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnNetworkCacheCreated (pCache);
   }

   void OnNetworkCacheDeleted (SNEEZE::CACHE* pCache) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnNetworkCacheDeleted (pCache);
   }

   bool OnNetworkFileCreated (SNEEZE::FILE* pNotification) override
   {
      bool bResult = false;

      if (*m_ppInspectorRml)
         bResult = (*m_ppInspectorRml)->OnNetworkFileCreated (pNotification);

      return bResult;
   }

   void OnNetworkFileChanged (SNEEZE::FILE* pNotification) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnNetworkFileChanged (pNotification);
   }

   void OnNetworkFileDeleted (SNEEZE::FILE* pNotification) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnNetworkFileDeleted (pNotification);
   }

   void OnConsoleEntryCreated (std::shared_ptr<const SNEEZE::ENTRY> pEntryPtr) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnConsoleEntryCreated (pEntryPtr);
   }

   void OnConsoleEntryDeleted (std::shared_ptr<const SNEEZE::ENTRY> pEntryPtr) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnConsoleEntryDeleted (pEntryPtr);
   }

   void OnStorageSiloCreated (SNEEZE::SILO* pSilo) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnStorageSiloCreated (pSilo);
   }

   void OnStorageSiloDeleted (SNEEZE::SILO* pSilo) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnStorageSiloDeleted (pSilo);
   }

   void OnStorageUnitCreated (SNEEZE::SILO* pSilo, SNEEZE::eSILO_SCOPE eScope) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnStorageUnitChanged (pSilo, eScope);
   }

   void OnStorageUnitChanged (SNEEZE::SILO* pSilo, SNEEZE::eSILO_SCOPE eScope, const std::string&) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnStorageUnitChanged (pSilo, eScope);
   }

   void OnStorageUnitDeleted (SNEEZE::SILO* pSilo, SNEEZE::eSILO_SCOPE eScope) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnStorageUnitChanged (pSilo, eScope);
   }

private:
   INSPECTOR_RML** m_ppInspectorRml;
   TABHUD*         m_pTabHud;
};

/*******************************************************************************************************************************
**                                                      Class: VIEWPORT_HOST                                                  **
*******************************************************************************************************************************/

class VIEWPORT_HOST_SDL : public SNEEZE::IVIEWPORT
{
public:
   VIEWPORT_HOST_SDL (RUBIDIUM::CANVAS* pCanvas) :
      m_pCanvas (pCanvas)
   {
   }

   void* FrameWindow () override                    { return m_pCanvas->NativeWindowHandle (); }

   bool FrameSize (int& nWidth, int& nHeight) override
   {
      return m_pCanvas->FrameSize (nWidth, nHeight);
   }

   void OnFrameReady (const uint32_t* pFB, int nFbW, int nFbH) override
   {
      m_pCanvas->Present (pFB, nFbW, nFbH);
   }

private:
   RUBIDIUM::CANVAS* m_pCanvas;
};

/*******************************************************************************************************************************
**                                                      Class: APPFRAMETAB_SDL                                                **
*******************************************************************************************************************************/

APPFRAMETAB_SDL::APPFRAMETAB_SDL (SNEEZE::ENGINE* pSneeze, LOGGER* pLogger) :
   m_pLogger       (pLogger),
   m_pSneeze       (pSneeze),
   m_pInspectorRml (nullptr),
   m_pCanvas       (new CANVAS_NATIVE (pLogger)),
   m_pContext      (nullptr),
   m_pViewport     (nullptr),
   m_pCtxHost      (nullptr),
   m_pVPHost       (nullptr),
   m_pTabHud       (nullptr),
   m_pDesktop      (nullptr),
   m_eSession      (SNEEZE::CONTEXT::kSESSION_PERSISTENT),
   m_bActive       (false),
   m_bInputBlocked (false),
   m_nContentTop   (0)
{
}

APPFRAMETAB_SDL::~APPFRAMETAB_SDL ()
{
   DestroyContext ();

   if (m_pInspectorRml)
   {
      delete m_pInspectorRml;
      m_pInspectorRml = nullptr;
   }

   // It draws in the canvas's window, and holds the HUD.
   delete m_pDesktop;

   delete m_pCanvas;
   m_pCanvas = nullptr;

   delete m_pTabHud;
   delete m_pVPHost;
   delete m_pCtxHost;
}

bool APPFRAMETAB_SDL::Init (void* pParentNative, int nContentTop, int nWidth, int nHeight, SNEEZE::CONTEXT::eSESSION eSession)
{
   bool bResult = false;

   m_nContentTop = nContentTop;
   m_eSession    = eSession;

   if (m_pCanvas->Initialize (pParentNative, nWidth, nHeight - nContentTop))
   {
      m_pCanvas->SetChildGeometry (0, nContentTop, nWidth, nHeight - nContentTop);

      m_pInspectorRml = new INSPECTOR_RML ();
      if (!m_pInspectorRml->Initialize ())
      {
         m_pLogger->Log (LOGGER::kLOGLEVEL_Warning, "Tab", "RmlUi Inspector failed to initialize");
         delete m_pInspectorRml;
         m_pInspectorRml = nullptr;
      }
      else
      {
         // The inspector's glb Preview tab opens its own preview context/viewport.
         m_pInspectorRml->SetEngine (m_pSneeze);
      }

      m_pTabHud  = new TABHUD (this, m_pSneeze);
      m_pCtxHost = new CONTEXT_HOST (&m_pInspectorRml, m_pTabHud);
      m_pVPHost  = new VIEWPORT_HOST_SDL (m_pCanvas);
      m_pDesktop = new SNEEZE::DESKTOP (m_pSneeze);

      m_sUrl = APPNATIVE::GetInstance ()->Storage_Get (SNEEZE::kSILO_SCOPE_PERMANENT_USER, "homepage", PRODUCT_HOME_URL).get<std::string> ();

      bResult = CreateContext ();
   }

   return bResult;
}

bool APPFRAMETAB_SDL::CreateContext (bool bReset)
{
   bool bResult = false;

   m_pTabHud->Context_Opening (m_sUrl, m_eSession);

   if ((m_pContext = m_pSneeze->Context_Open (m_pCtxHost, m_sUrl, m_eSession, bReset)) != nullptr)
   {
      m_pTabHud->Context_Opened (m_pContext);

      m_pViewport = m_pContext->Viewport ();
      m_pViewport->Hud          (m_pTabHud->Hud ());
      m_pViewport->Desktop      (m_pDesktop);
      m_pViewport->DisplayScale (m_pCanvas->DisplayScale ());

      if (m_pInspectorRml)
      {
         m_pInspectorRml->SetContext (m_pContext);
         m_pInspectorRml->SetScene   (m_pContext->Scene ());
      }

      bResult = true;
   }

   return bResult;
}

// The desktop keeps the renderer, and the window its picture, for the context
// that comes next.
void APPFRAMETAB_SDL::DestroyContext ()
{
   if (m_bActive)
   {
      m_bActive = false;

      if (m_pViewport)
         m_pViewport->Deactivate ();
   }

   if (m_pContext)
   {
      m_pTabHud->Context_Closing ();
      m_pSneeze->Context_Close (m_pContext);
      m_pContext  = nullptr;
      m_pViewport = nullptr;
      m_pTabHud->Context_Closed ();
   }
}

void APPFRAMETAB_SDL::ProcessInput ()
{
   if (m_pViewport  &&  !m_bInputBlocked)
      m_pCanvas->ProcessInput (m_pViewport);

   if (m_pInspectorRml)
      m_pInspectorRml->ProcessPendingFiles ();
}

void APPFRAMETAB_SDL::Tick ()
{
   m_pTabHud->Tick ();
}

// The loop comes around every 16 ms by itself.
void APPFRAMETAB_SDL::TabHud_Wake ()
{
}

void APPFRAMETAB_SDL::TabHud_Go (const std::string& sUrl)
{
   Url (sUrl);
}

void APPFRAMETAB_SDL::TabHud_Reload ()
{
   Reload (false);
}

void APPFRAMETAB_SDL::ApplyMovementKeyEvent (SDL_Event& Event)
{
   if (m_pCanvas)
      m_pCanvas->ApplyMovementKeyEvent (Event);
}

void APPFRAMETAB_SDL::BlockInput (bool bBlocked)
{
   m_bInputBlocked = bBlocked;
}

void APPFRAMETAB_SDL::Show (bool bShow)
{
   m_pCanvas->SetVisible (bShow);
}

void APPFRAMETAB_SDL::Resize (int nWidth, int nHeight, int nContentTop)
{
   m_nContentTop = nContentTop;

   // CANVAS::Resize (invoked by SetChildGeometry) stages the new size; Sneeze
   // picks it up through the VIEWPORT_HOST_SDL::FrameSize callback, exactly as
   // the Win32 tab does -- no direct viewport resize call needed.
   m_pCanvas->SetChildGeometry (0, nContentTop, nWidth, nHeight - nContentTop);
}

void APPFRAMETAB_SDL::ViewportAttach ()
{
   m_bActive = true;

   if (m_pViewport)
      m_pViewport->Activate (m_pVPHost);
}

void APPFRAMETAB_SDL::ViewportDetach ()
{
   m_bActive = false;

   if (m_pViewport)
      m_pViewport->Deactivate ();

   if (m_pDesktop)
      m_pDesktop->Release ();
}

void APPFRAMETAB_SDL::ToggleInspector ()
{
   if (m_pInspectorRml)
      m_pInspectorRml->Toggle ();
}

TABHUD*            APPFRAMETAB_SDL::TabHud () const { return m_pTabHud; }
const std::string& APPFRAMETAB_SDL::Url   () const { return m_sUrl; }
CANVAS*            APPFRAMETAB_SDL::Canvas () const { return m_pCanvas; }
SNEEZE::VIEWPORT*  APPFRAMETAB_SDL::Viewport () const { return m_pViewport; }

void APPFRAMETAB_SDL::Url (const std::string& sUrl)
{
   bool bActive = m_bActive;

   m_sUrl = sUrl;

   DestroyContext ();

   if (m_pInspectorRml)
      m_pInspectorRml->Reset ();

   if (CreateContext ())
   {
      if (bActive)
         ViewportAttach ();
   }
}

void APPFRAMETAB_SDL::Reload (bool bReset)
{
   bool bActive = m_bActive;

   DestroyContext ();

   if (m_pInspectorRml)
      m_pInspectorRml->Reset ();

   if (CreateContext (bReset))
   {
      if (bActive)
         ViewportAttach ();

      // The renderer comes to the new scene with the default backdrop.
      // Re-assert the scene's stored colour so the
      // consume-once changed flag trips again and the compositor pushes it to
      // the new renderer (same pattern as PREVIEW3D::Show).
      if (m_pContext  &&  m_pContext->Scene ())
         m_pContext->Scene ()->Background (m_pContext->Scene ()->Background ());
   }
}
