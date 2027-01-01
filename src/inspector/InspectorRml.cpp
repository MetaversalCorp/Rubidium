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

#include "rmlui_sdl/RmlUi_SDL.h"

#include "inspector/InspectorRml.h"
#include "Brand.h"
#include "inspector/preview3d/Preview3D.h"
#include "inspector/elements/Elements.h"
#include "inspector/console/Console.h"
#include "inspector/sources/Sources.h"
#include "inspector/network/Network.h"
#include "inspector/performance/Performance.h"
#include "inspector/memory/Memory.h"
#include "inspector/storage/Storage.h"
#include "inspector/security/Security.h"
#include "inspector/compositor/Compositor.h"

using namespace RUBIDIUM;

INSPECTOR_WIDGET::~INSPECTOR_WIDGET ()
{
   for (auto* pChild : m_apChildren)
      delete pChild;
}

bool INSPECTOR_WIDGET::CreateWidgets (const FN_CREATEWIDGET* afnCreateWidget, int nCount)
{
   bool bResult = true;

   m_apChildren.resize (nCount);

   for (int nWidget = 0; nWidget < nCount  &&  bResult; nWidget++)
   {
      m_apChildren[nWidget] = afnCreateWidget[nWidget] ();

      bResult = m_apChildren[nWidget]->Initialize (Rml::ElementUtilities::GetElementById (m_pContainer, m_apChildren[nWidget]->Id ()));
   }

   return bResult;
}

bool INSPECTOR_WIDGET::AddWidget (INSPECTOR_WIDGET* pWidget)
{
   m_apChildren.push_back (pWidget);

   return pWidget->Initialize (Rml::ElementUtilities::GetElementById (m_pContainer, pWidget->Id ()));
}

/*******************************************************************************************************************************
**                                                 Inspector Tab                                                              **
*******************************************************************************************************************************/

class INSPECTOR_TAB
{
public:
   INSPECTOR_TAB (Rml::EventListener* pRml) :
      m_pRml              (pRml),
      m_pPanel            (nullptr),
      m_pRmlElement_Tab   (nullptr),
      m_pRmlElement_Panel (nullptr)
   {
   }

   bool Initialize (Rml::ElementDocument* pRmlDocument, FN_CREATEWIDGET fnCreateWidget)
   {
      bool bResult = false;

      m_pPanel = fnCreateWidget ();

      m_pRmlElement_Tab   = pRmlDocument->GetElementById (Rml::String ("tab-"  ) + m_pPanel->Id ());
      m_pRmlElement_Panel = pRmlDocument->GetElementById (Rml::String ("panel-") + m_pPanel->Id ());

      if (m_pRmlElement_Tab  &&  m_pRmlElement_Panel)
      {
         m_pRmlElement_Tab->AddEventListener (Rml::EventId::Click, m_pRml);

         if (m_pPanel->Initialize (m_pRmlElement_Panel))
         {
            bResult = true;
         }
      }

      return bResult;
   }

   ~INSPECTOR_TAB ()
   {
      if (m_pPanel)
      {
         delete m_pPanel;
         m_pPanel = nullptr;
      }
   }

   bool Activate (Rml::Element* pRmlElement)
   {
      bool bActivated = (pRmlElement == m_pRmlElement_Tab);
      m_pRmlElement_Tab  ->SetClass ("active", bActivated);
      m_pRmlElement_Panel->SetClass ("active", bActivated);
      return bActivated;
   }

   INSPECTOR_WIDGET* Panel () const { return m_pPanel; }

private:
   Rml::EventListener*     m_pRml;
   INSPECTOR_WIDGET*       m_pPanel;
   Rml::Element*           m_pRmlElement_Tab;
   Rml::Element*           m_pRmlElement_Panel;
};

/*******************************************************************************************************************************
**                                                     Impl                                                                   **
*******************************************************************************************************************************/

class INSPECTOR_RML::Impl : public Rml::EventListener
{
public:
   enum
   {
      kTAB_ELEMENTS    = 0,
      kTAB_CONSOLE     = 1,
      kTAB_SOURCES     = 2,
      kTAB_NETWORK     = 3,
      kTAB_PERFORMANCE = 4,
      kTAB_MEMORY      = 5,
      kTAB_STORAGE     = 6,
      kTAB_SECURITY    = 7,
      kTAB_COMPOSITOR  = 8,
      kTAB_COUNT       = 9
   };

   enum eFILE_EVENT
   {
      kFILE_EVENT_CREATED,
      kFILE_EVENT_CHANGED,
      kFILE_EVENT_DELETED,
   };

   struct FILE_EVENT
   {
      eFILE_EVENT   eEvent;
      SNEEZE::FILE* pFile;
   };

   static inline const FN_CREATEWIDGET s_afnCreateWidget[kTAB_COUNT] =
   {
      IW_ELEMENTS::Create,
      IW_CONSOLE::Create,
      IW_SOURCES::Create,
      IW_NETWORK::Create,
      IW_PERFORMANCE::Create,
      IW_MEMORY::Create,
      IW_STORAGE::Create,
      IW_SECURITY::Create,
      IW_COMPOSITOR::Create,
   };

   static inline const char* s_sRmlStyle =
#include "inspector/InspectorRml_Style.inl"
   ;

   static inline const char* s_sRmlDocument = 
R"rml(
<rml>
<head>
<style>
[{STYLE}]
</style>
</head>
<body>
<div class="tabbar">
<div class="tab"          id="tab-elements">Elements</div>
<div class="tab"          id="tab-console">Console</div>
<div class="tab"          id="tab-sources">Sources</div>
<div class="tab   active" id="tab-network">Network</div>
<div class="tab"          id="tab-performance">Performance</div>
<div class="tab"          id="tab-memory">Memory</div>
<div class="tab"          id="tab-storage">Storage</div>
<div class="tab"          id="tab-security">Security</div>
<div class="tab"          id="tab-compositor">Compositor</div>
</div>
<div class="panel"        id="panel-elements"><div class="placeholder">Elements</div></div>
<div class="panel"        id="panel-console"><div class="placeholder">Console</div></div>
<div class="panel"        id="panel-sources"><div class="placeholder">Sources</div></div>
<div class="panel active" id="panel-network"></div>
<div class="panel"        id="panel-performance"></div>
<div class="panel"        id="panel-memory"><div class="placeholder">Memory</div></div>
<div class="panel"        id="panel-storage"></div>
<div class="panel"        id="panel-security"></div>
<div class="panel"        id="panel-compositor"></div>
</body>
</rml>
)rml";

   Impl () :
      m_nActiveTab (kTAB_NETWORK),
      m_pContext            (nullptr),
      m_pNetwork_Toolbar    (nullptr),
      m_pScene              (nullptr),
      m_pEngine             (nullptr),
      m_pPreview3D          (nullptr),
      m_nLoadedGlbGen       (0),
      m_nElementsTick       (0),
      m_bElementsWasVisible (false),
      m_bPreviewNeedsLayout (false),
      m_nLastNetworkDetailTab (-1)
   {
      for (int nTab = 0; nTab < kTAB_COUNT; nTab++)
         m_apTab[nTab] = nullptr;
   }

   static void OnGeometryChanged (int nX, int nY, int nWidth, int nHeight, bool bMaximized, void* pUserData)
   {
      APPNATIVE::GetInstance ()->Storage_Set (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "window.inspector", { {"x", nX}, {"y", nY}, {"width", nWidth}, {"height", nHeight}, {"maximized", bMaximized} });
   }

   static void OnVisibilityChanged (bool bVisible, void* pUserData)
   {
      Impl* pThis = static_cast<Impl*> (pUserData);

      if (!bVisible  &&  pThis->m_pPreview3D)
         pThis->m_pPreview3D->Hide ();
   }

   bool Initialize ()
   {
      SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

      bool bResult = false;
      size_t nPos;

      nlohmann::json jInsp = APPNATIVE::GetInstance ()->Storage_Get (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "window.inspector", nlohmann::json::object ());
      int nWidth  = jInsp.value ("width",  1280);
      int nHeight = jInsp.value ("height", 720);

      if (m_Window.Initialize (PRODUCT_NAME " Inspector", nWidth, nHeight))
      {
         int nX = jInsp.value ("x", -1);
         int nY = jInsp.value ("y", -1);
         if (nX >= 0 && nY >= 0)
            m_Window.SetPosition (nX, nY);

         m_Window.SetGeometryCallback (OnGeometryChanged, this);
         m_Window.SetVisibilityCallback (OnVisibilityChanged, this);
         std::string sRmlStyle (s_sRmlStyle);
         nPos = sRmlStyle.find ("[{FONT-FAMILY}]");
         if (nPos != std::string::npos)
            sRmlStyle.replace (nPos, 15, APPNATIVE::GetInstance ()->sFontFamily ());

         std::string sRmlDocument (s_sRmlDocument);
         nPos = sRmlDocument.find ("[{STYLE}]");
         if (nPos != std::string::npos)
            sRmlDocument.replace (nPos, 9, sRmlStyle);

         if (m_Window.LoadDocument (sRmlDocument))
         {
            bResult = true;

            for (int nTab = 0; nTab < kTAB_COUNT  &&  bResult; nTab++)
            {
               m_apTab[nTab] = new INSPECTOR_TAB (this);

               bResult = m_apTab[nTab]->Initialize (m_Window.Document (), s_afnCreateWidget[nTab]);
            }

            if (bResult)
               m_Window.Document ()->AddEventListener (Rml::EventId::Keydown, this);
         }
      }

      return bResult;
   }

   ~Impl ()
   {
      // Tear the live preview down before the inspector window (m_Window, a
      // member destroyed after this body) so the child render window still has
      // a valid parent while Context_Close winds down its renderer.
      if (m_pPreview3D)
      {
         delete m_pPreview3D;
         m_pPreview3D = nullptr;
      }

      // After the preview: its Context_Close waits on the compositor, which
      // may be waiting for this lock.
      SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

      if (m_Window.Document ())
         m_Window.Document ()->RemoveEventListener (Rml::EventId::Keydown, this);

      // Widgets detach their own RmlUi event listeners in their destructors, so
      // they must run while the document's elements are still alive. The RmlUi
      // document (m_Window member) is destroyed after this body, so deleting the
      // widgets here is correct -- do NOT tear the document down first.
      for (int nTab = 0; nTab < kTAB_COUNT; nTab++)
      {
         if (m_apTab[nTab])
         {
            delete m_apTab[nTab];
            m_apTab[nTab] = nullptr;
         }
      }
   }

   void ProcessEvent (Rml::Event& Event) override
   {
      if (Event.GetId () == Rml::EventId::Click)
      {
         Rml::Element* pRmlElement = Event.GetCurrentElement ();

         for (int nTab = 0; nTab < kTAB_COUNT; nTab++)
         {
            if (m_apTab[nTab] && m_apTab[nTab]->Activate (pRmlElement))
               m_nActiveTab = nTab;
         }
      }
      else if (Event.GetId () == Rml::EventId::Keydown)
      {
         bool bCtrl = Event.GetParameter<bool> ("ctrl_key", false);
         auto nKey  = Event.GetParameter<int> ("key_identifier", 0);

         if (nKey == Rml::Input::KI_F12)
         {
            // F12 never closes the inspector -- it only opens / raises it. The
            // sole close path is the window's own close (X) button, matching the
            // Windows build. When the inspector already has focus this is just a
            // harmless raise. (On Win32 the accelerator consumes F12 before it
            // reaches RmlUi; on SDL platforms App_SDL forwards it here.)
            m_Window.Show ();
         }
         else if (bCtrl && nKey == Rml::Input::KI_F)
         {
            if (m_nActiveTab == kTAB_ELEMENTS)
            {
               auto* pTree = static_cast<IW_ELEMENTS*> (m_apTab[kTAB_ELEMENTS]->Panel ())->Tree ();
               if (pTree->IsSearchVisible ())
                  pTree->HideSearch ();
               else
                  pTree->ShowSearch ();
            }
         }
      }
   }

   IW_NETWORK_FILES* NetworkFiles ()
   {
      IW_NETWORK_FILES* pResult = nullptr;

      if (m_apTab[kTAB_NETWORK] && m_apTab[kTAB_NETWORK]->Panel ())
      {
         auto* pNetwork = static_cast<IW_NETWORK*> (m_apTab[kTAB_NETWORK]->Panel ());
         auto* pBody    = static_cast<IW_NETWORK_BODY*> (pNetwork->Widget (IW_NETWORK::kWIDGET_BODY));
         pResult = pBody->Files ();
      }

      return pResult;
   }

   IW_NETWORK_BODY* NetworkBody ()
   {
      IW_NETWORK_BODY* pResult = nullptr;

      if (m_apTab[kTAB_NETWORK] && m_apTab[kTAB_NETWORK]->Panel ())
      {
         auto* pNetwork = static_cast<IW_NETWORK*> (m_apTab[kTAB_NETWORK]->Panel ());
         pResult = static_cast<IW_NETWORK_BODY*> (pNetwork->Widget (IW_NETWORK::kWIDGET_BODY));
      }

      return pResult;
   }

   // Lazily spin up the preview viewport on first use -- most sessions never
   // preview a glb, so we avoid the cost of a second Halogen device until one
   // is actually selected. Needs the engine (SetEngine) and the inspector
   // window's native handle (available once m_Window.Initialize has run).
   bool EnsurePreview3D ()
   {
      if (!m_pPreview3D  &&  m_pEngine)
      {
         m_pPreview3D = new PREVIEW3D (APPNATIVE::GetInstance ()->Logger ());

         if (!m_pPreview3D->Initialize (m_pEngine, m_Window.ParentNativeHandle ()))
         {
            delete m_pPreview3D;
            m_pPreview3D = nullptr;
         }
      }

      return m_pPreview3D != nullptr;
   }

   // Measure the dock rectangle for the live glb preview. Uses the sized
   // #preview-3d-host block when present, adjusts for scrollable ancestors, and
   // falls back to the preview panel width + authored 360dp height when layout
   // has not caught up yet (common right after un-hiding the detail pane).
   bool PreviewDockRect (Rml::Element* pMeasureEl, Rml::Element* pPanel, Rml::Context* pContext,
                         int& nX, int& nY, int& nW, int& nH)
   {
      bool bResult = false;

      if (pMeasureEl)
      {
         Rml::Vector2f vOffset = pMeasureEl->GetAbsoluteOffset (Rml::BoxArea::Border);
         Rml::Vector2f vSize   = pMeasureEl->GetBox ().GetSize (Rml::BoxArea::Border);

         float dX = vOffset.x;
         float dY = vOffset.y;

         for (Rml::Element* pNode = pMeasureEl->GetParentNode (); pNode; pNode = pNode->GetParentNode ())
         {
            dX -= pNode->GetScrollLeft ();
            dY -= pNode->GetScrollTop  ();
         }

         nX = static_cast<int> (dX + 0.5f);
         nY = static_cast<int> (dY + 0.5f);
         nW = static_cast<int> (vSize.x + 0.5f);
         nH = static_cast<int> (vSize.y + 0.5f);

         if ((nW < 8 || nH < 8) && pPanel)
         {
            Rml::Vector2f vPanelSize = pPanel->GetBox ().GetSize (Rml::BoxArea::Border);

            if (nW < 8 && vPanelSize.x > 0.0f)
               nW = static_cast<int> (vPanelSize.x + 0.5f);

            if (nH < 8 && pContext)
            {
               float dDpi = pContext->GetDensityIndependentPixelRatio ();
               nH = static_cast<int> (360.0f * dDpi + 0.5f);
            }
         }

         bResult = (nW >= 8 && nH >= 8);
      }

      return bResult;
   }

   // Per-frame driver for the live glb preview. Shows + docks the child render
   // window only when the inspector is visible, the Network tab is up, the
   // detail pane is open on its Preview sub-tab, and the selected file is a
   // glb; otherwise it hides the window. Called once per frame from
   // ProcessPendingFiles.
   void UpdatePreview3D ()
   {
      IW_NETWORK_DETAIL_PREVIEW* pPreview = nullptr;
      IW_NETWORK_BODY*           pBody    = NetworkBody ();
      IW_NETWORK_DETAILS*        pDetails = pBody ? pBody->Details () : nullptr;

      if (pDetails)
         pPreview = pDetails->TabPreview ();

      bool bWantShow =
         m_pEngine != nullptr &&
         m_Window.IsVisible () &&
         m_nActiveTab == kTAB_NETWORK &&
         pBody     && pBody->IsDetailsVisible () &&
         pDetails  && pDetails->ActiveTab () == IW_NETWORK_DETAILS::kWIDGET_PREVIEW &&
         pPreview  && pPreview->IsGlb ();

      if (bWantShow  &&  EnsurePreview3D ())
      {
         Rml::ElementDocument* pDocument = m_Window.Document ();
         Rml::Context*         pContext  = pDocument ? pDocument->GetContext () : nullptr;
         Rml::Element*         pHost     = pPreview->PreviewHost ();
         Rml::Element*         pElement  = pHost ? pHost : pPreview->PreviewBody ();

         if (pDetails->ActiveTab () != m_nLastNetworkDetailTab)
         {
            if (pDetails->ActiveTab () == IW_NETWORK_DETAILS::kWIDGET_PREVIEW)
               m_bPreviewNeedsLayout = true;

            m_nLastNetworkDetailTab = pDetails->ActiveTab ();
         }

         if (pElement)
         {
            if (m_nLoadedGlbGen != pPreview->GlbGeneration ())
            {
               const std::vector<uint8_t>& aData = pPreview->GlbData ();
               m_pPreview3D->LoadGlb (aData.data (), aData.size ());
               m_nLoadedGlbGen       = pPreview->GlbGeneration ();
               m_bPreviewNeedsLayout = true;
            }

            if (m_bPreviewNeedsLayout || !m_pPreview3D->IsShown ())
            {
               m_Window.Render ();
               m_bPreviewNeedsLayout = false;
            }

            int nX = 0;
            int nY = 0;
            int nW = 0;
            int nH = 0;

            // Measure under the lock; the PREVIEW3D calls below stay outside it
            // because Show / Hide wait on the compositor.
            {
               SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

               if (!PreviewDockRect (pElement, pPreview->Container (), pContext, nX, nY, nW, nH))
               {
                  m_Window.Render ();
                  PreviewDockRect (pElement, pPreview->Container (), pContext, nX, nY, nW, nH);
               }

               // Clamp to the inspector's client rect so a partly-scrolled pane
               // doesn't let the child window spill past the window edges.
               if (pContext)
               {
                  Rml::Vector2i vDim = pContext->GetDimensions ();

                  if (nX < 0)            { nW += nX; nX = 0; }
                  if (nY < 0)            { nH += nY; nY = 0; }
                  if (nX + nW > vDim.x)  { nW = vDim.x - nX; }
                  if (nY + nH > vDim.y)  { nH = vDim.y - nY; }
               }
            }

            if (nW >= 8  &&  nH >= 8)
            {
               m_pPreview3D->SetGeometry (nX, nY, nW, nH);
               m_pPreview3D->Show ();
               m_pPreview3D->Tick ();
            }
            else
               m_pPreview3D->Hide ();
         }
      }
      else
      {
         m_nLastNetworkDetailTab = pDetails ? pDetails->ActiveTab () : -1;

         if (m_pPreview3D)
            m_pPreview3D->Hide ();
      }
   }

   IW_NETWORK_STATUSBAR* NetworkStatusbar ()
   {
      IW_NETWORK_STATUSBAR* pResult = nullptr;

      if (m_apTab[kTAB_NETWORK] && m_apTab[kTAB_NETWORK]->Panel ())
      {
         auto* pNetwork = static_cast<IW_NETWORK*> (m_apTab[kTAB_NETWORK]->Panel ());
         pResult = static_cast<IW_NETWORK_STATUSBAR*> (pNetwork->Widget (IW_NETWORK::kWIDGET_STATUSBAR));
      }

      return pResult;
   }

   IW_CONSOLE_ENTRIES* ConsoleEntries ()
   {
      IW_CONSOLE_ENTRIES* pResult = nullptr;

      if (m_apTab[kTAB_CONSOLE] && m_apTab[kTAB_CONSOLE]->Panel ())
      {
         auto* pConsole = static_cast<IW_CONSOLE*> (m_apTab[kTAB_CONSOLE]->Panel ());
         auto* pBody = static_cast<IW_CONSOLE_BODY*> (pConsole->Widget (IW_CONSOLE::kWIDGET_BODY));
         pResult = pBody->Entries ();
      }

      return pResult;
   }

   IW_CONSOLE_BODY* ConsoleBody ()
   {
      IW_CONSOLE_BODY* pResult = nullptr;

      if (m_apTab[kTAB_CONSOLE] && m_apTab[kTAB_CONSOLE]->Panel ())
      {
         auto* pConsole = static_cast<IW_CONSOLE*> (m_apTab[kTAB_CONSOLE]->Panel ());
         pResult = static_cast<IW_CONSOLE_BODY*> (pConsole->Widget (IW_CONSOLE::kWIDGET_BODY));
      }

      return pResult;
   }

   IW_ELEMENTS_CONTAINERS* ElementsContainers ()
   {
      IW_ELEMENTS_CONTAINERS* pResult = nullptr;

      if (m_apTab[kTAB_ELEMENTS] && m_apTab[kTAB_ELEMENTS]->Panel ())
      {
         auto* pElements = static_cast<IW_ELEMENTS*> (m_apTab[kTAB_ELEMENTS]->Panel ());
         pResult = pElements->Containers ();
      }

      return pResult;
   }

   IW_ELEMENTS_TREE* ElementsTree ()
   {
      IW_ELEMENTS_TREE* pResult = nullptr;

      if (m_apTab[kTAB_ELEMENTS] && m_apTab[kTAB_ELEMENTS]->Panel ())
      {
         auto* pElements = static_cast<IW_ELEMENTS*> (m_apTab[kTAB_ELEMENTS]->Panel ());
         pResult = pElements->Tree ();
      }

      return pResult;
   }

   IW_STORAGE_CONTAINERS* StorageContainers ()
   {
      IW_STORAGE_CONTAINERS* pResult = nullptr;

      if (m_apTab[kTAB_STORAGE] && m_apTab[kTAB_STORAGE]->Panel ())
      {
         auto* pStorage = static_cast<IW_STORAGE*> (m_apTab[kTAB_STORAGE]->Panel ());
         pResult = pStorage->Containers ();
      }

      return pResult;
   }

   IW_STORAGE_PREVIEW* StoragePreview ()
   {
      IW_STORAGE_PREVIEW* pResult = nullptr;

      if (m_apTab[kTAB_STORAGE] && m_apTab[kTAB_STORAGE]->Panel ())
      {
         auto* pStorage = static_cast<IW_STORAGE*> (m_apTab[kTAB_STORAGE]->Panel ());
         pResult = pStorage->Preview ();
      }

      return pResult;
   }

   IW_COMPOSITOR* Compositor ()
   {
      IW_COMPOSITOR* pResult = nullptr;

      if (m_apTab[kTAB_COMPOSITOR])
         pResult = static_cast<IW_COMPOSITOR*> (m_apTab[kTAB_COMPOSITOR]->Panel ());

      return pResult;
   }

   RMLUI_SDL       m_Window;
   INSPECTOR_TAB*  m_apTab[kTAB_COUNT];
   int             m_nActiveTab;

   IW_NETWORK_TOOLBAR*                 m_pNetwork_Toolbar;

   SNEEZE::CONTEXT*                    m_pContext;
   std::vector<SNEEZE::CACHE*>         m_apCache;
   SNEEZE::SCENE*                      m_pScene;
   SNEEZE::ENGINE*                     m_pEngine;
   PREVIEW3D*                          m_pPreview3D;
   uint64_t                            m_nLoadedGlbGen;
   int                                 m_nElementsTick;
   bool                                m_bElementsWasVisible;
   bool                                m_bPreviewNeedsLayout;
   int                                 m_nLastNetworkDetailTab;
   std::chrono::steady_clock::time_point m_tpCompositor;
   std::mutex                          m_mutex;
   std::vector<FILE_EVENT> m_aFileEvent;
   std::vector<std::shared_ptr<const SNEEZE::ENTRY>> m_aEntryCreated;
   std::vector<std::shared_ptr<const SNEEZE::ENTRY>> m_aEntryDeleted;
   std::vector<SNEEZE::SILO*> m_aSiloCreated;
   std::vector<SNEEZE::SILO*> m_aSiloDeleted;
   std::vector<SNEEZE::SILO*> m_aSiloChanged;
};


/*******************************************************************************************************************************
**                                                 INSPECTOR_RML                                                              **
*******************************************************************************************************************************/

INSPECTOR_RML::INSPECTOR_RML () :
   m_pImpl (new Impl ())
{
}

bool INSPECTOR_RML::Initialize ()
{
   return m_pImpl->Initialize ();
}

INSPECTOR_RML::~INSPECTOR_RML ()
{
   delete m_pImpl;
   m_pImpl = nullptr;
}

bool INSPECTOR_RML::IsVisible  () const { return m_pImpl->m_Window.IsVisible (); }

void INSPECTOR_RML::Render ()            {        m_pImpl->m_Window.Render (); }
// F12 and the ellipsis-menu "Inspector" item open / raise the window but never
// close it -- the only close path is the window's close (X) button. Named
// Toggle for its callers (ToggleInspector), but intentionally show-only.
void INSPECTOR_RML::Toggle ()            {        m_pImpl->m_Window.Show ();        }

void INSPECTOR_RML::SetContext (SNEEZE::CONTEXT* pContext)
{
   SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

   m_pImpl->m_pContext = pContext;

   if (m_pImpl->m_apTab[Impl::kTAB_NETWORK]  &&  m_pImpl->m_apTab[Impl::kTAB_NETWORK]->Panel ())
   {
      auto* pNetworkPanel = static_cast<IW_NETWORK*> (m_pImpl->m_apTab[Impl::kTAB_NETWORK]->Panel ());
      m_pImpl->m_pNetwork_Toolbar = static_cast<IW_NETWORK_TOOLBAR*> (pNetworkPanel->Widget (IW_NETWORK::kWIDGET_TOOLBAR));

      if (m_pImpl->m_pNetwork_Toolbar)
      {
         m_pImpl->m_pNetwork_Toolbar->SetContext (pContext);
      }
   }

   // Storage tab: wire the sidebar to the preview pane, then seed the sidebar
   // with any silos that already exist. Silos created later arrive live via
   // OnStorageSiloCreated. (Silo_Enum may find nothing yet -- WASM containers
   // often instantiate their silos after the context opens.) Silo_Enum covers
   // every tab, and this Inspector is never told when another tab's silo is
   // deleted, so only this context's are listed.
   IW_STORAGE_CONTAINERS* pStorageContainers = m_pImpl->StorageContainers ();
   IW_STORAGE_PREVIEW*    pStoragePreview    = m_pImpl->StoragePreview ();

   if (pStorageContainers && pStoragePreview)
      pStorageContainers->SetPreview (pStoragePreview);

   if (pContext && pContext->Storage () && pStorageContainers)
   {
      struct ENUM_SILO : SNEEZE::IENUM_SILO
      {
         SNEEZE::CONTEXT*       m_pContext;
         IW_STORAGE_CONTAINERS* m_pContainers;

         void OnSilo (SNEEZE::SILO* pSilo) override
         {
            if (pSilo->Container ()->Context () == m_pContext)
               m_pContainers->AddSilo (pSilo);
         }
      };

      ENUM_SILO Enum;
      Enum.m_pContext    = pContext;
      Enum.m_pContainers = pStorageContainers;
      pContext->Storage ()->Silo_Enum (&Enum);
   }
}

void INSPECTOR_RML::SetScene (SNEEZE::SCENE* pScene)
{
   SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

   m_pImpl->m_pScene = pScene;

   if (IW_ELEMENTS_TREE* pTree = m_pImpl->ElementsTree ())
      pTree->SetScene (pScene);
}

void INSPECTOR_RML::SetEngine (SNEEZE::ENGINE* pEngine)
{
   m_pImpl->m_pEngine = pEngine;
}

void INSPECTOR_RML::Reset ()
{
   // Drop queued notifications referencing the old network's FILE/ENTRY objects
   // so ProcessPendingFiles () never touches them after the network is swapped.
   {
      std::lock_guard<std::mutex> Lock (m_pImpl->m_mutex);
      m_pImpl->m_aFileEvent.clear ();
      m_pImpl->m_aEntryCreated.clear ();
      m_pImpl->m_aEntryDeleted.clear ();
      m_pImpl->m_aSiloCreated.clear ();
      m_pImpl->m_aSiloDeleted.clear ();
      m_pImpl->m_aSiloChanged.clear ();
   }

   SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

   // Network panel: detach the pinned detail file, empty the list + origins,
   // and reset the origin filter and status bar.
   if (IW_NETWORK_BODY* pBody = m_pImpl->NetworkBody ())
   {
      pBody->ResetDetails ();

      if (IW_NETWORK_FILES* pFiles = pBody->Files ())
      {
         pFiles->Clear ();
         pFiles->FilterContainer ("");
      }
      if (IW_NETWORK_CONTAINERS* pContainers = pBody->Containers ())
         pContainers->Clear ();
   }

   if (IW_NETWORK_STATUSBAR* pStatusbar = m_pImpl->NetworkStatusbar ())
      pStatusbar->Update (0, 0, 0, false);

   // Console panel: empty entries + origins.
   if (IW_CONSOLE_BODY* pConsoleBody = m_pImpl->ConsoleBody ())
   {
      if (IW_CONSOLE_ENTRIES* pEntries = pConsoleBody->Entries ())
         pEntries->Clear ();
      if (IW_CONSOLE_CONTAINERS* pContainers = pConsoleBody->Containers ())
         pContainers->Clear ();
   }

   // Storage panel: detach + drop the shown silo, empty origins. The silos
   // themselves belong to the (soon-to-be-closed) context; we only drop handles.
   if (IW_STORAGE_PREVIEW* pStoragePreview = m_pImpl->StoragePreview ())
      pStoragePreview->DropSilo ();

   if (IW_STORAGE_CONTAINERS* pStorageContainers = m_pImpl->StorageContainers ())
      pStorageContainers->Clear ();

   // Elements panel: empty origins and the fabric/node tree.
   if (IW_ELEMENTS_CONTAINERS* pElementsContainers = m_pImpl->ElementsContainers ())
      pElementsContainers->Clear ();

   if (IW_ELEMENTS_TREE* pElementsTree = m_pImpl->ElementsTree ())
      pElementsTree->SetScene (nullptr);

   m_pImpl->m_pContext = nullptr;
   m_pImpl->m_pScene   = nullptr;

   m_pImpl->m_Window.Render ();
}

void INSPECTOR_RML::OnNetworkCacheCreated (SNEEZE::CACHE* pCache)
{
   if (pCache)
   {
      auto& apCache = m_pImpl->m_apCache;

      if (std::find (apCache.begin (), apCache.end (), pCache) == apCache.end ())
         apCache.push_back (pCache);
   }
}

void INSPECTOR_RML::OnNetworkCacheDeleted (SNEEZE::CACHE* pCache)
{
   if (pCache)
   {
      auto& apCache = m_pImpl->m_apCache;
      auto  it      = std::find (apCache.begin (), apCache.end (), pCache);

      if (it != apCache.end ())
         apCache.erase (it);
   }
}

/*
File_Enum was moved from NETWORK to CACHE, for which we have no way to call at the moment.
Fortunately, no one calls this function, so it's easiest to just comment it out.

void INSPECTOR_RML::LoadHistory ()
{
   IW_NETWORK_FILES* pFiles = m_pImpl->NetworkFiles ();

   if (pFiles)
   {
      IW_NETWORK_BODY* pBody = m_pImpl->NetworkBody ();
      IW_NETWORK_CONTAINERS* pContainers = pBody ? pBody->Containers () : nullptr;

      IW_ELEMENTS_CONTAINERS* pElementsContainers = m_pImpl->ElementsContainers ();

      struct ENUM_LOAD : SNEEZE::IENUM_FILE
      {
         IW_NETWORK_FILES* m_pFiles;
         IW_NETWORK_CONTAINERS* m_pContainers;
         IW_ELEMENTS_CONTAINERS* m_pElementsContainers;

         void OnAsset (SNEEZE::FILE* pFile) override
         {
            m_pFiles->AddFile (pFile);

            if (m_pContainers)
               m_pContainers->AddContainer (pFile->ContainerName ());
            if (m_pElementsContainers)
               m_pElementsContainers->AddContainer (pFile->ContainerName ());
         }
      };

      ENUM_LOAD Enum;
      Enum.m_pFiles = pFiles;
      Enum.m_pContainers = pContainers;
      Enum.m_pElementsContainers = pElementsContainers;

      // File_Enum lives on CACHE (per-container), not NETWORK, since the
      // network refactor split file handles by container.
      for (SNEEZE::CACHE* pCache : m_pImpl->m_apCache)
         pCache->File_Enum (&Enum);
   }
}
*/

bool INSPECTOR_RML::OnNetworkFileCreated (SNEEZE::FILE* pFile)
{
   std::lock_guard<std::mutex> Lock (m_pImpl->m_mutex);
   m_pImpl->m_aFileEvent.push_back ({ Impl::kFILE_EVENT_CREATED, pFile });

   return (m_pImpl->m_pNetwork_Toolbar == nullptr || m_pImpl->m_pNetwork_Toolbar->IsRecording ());
}

void INSPECTOR_RML::OnNetworkFileChanged (SNEEZE::FILE* pFile)
{
   std::lock_guard<std::mutex> Lock (m_pImpl->m_mutex);
   m_pImpl->m_aFileEvent.push_back ({ Impl::kFILE_EVENT_CHANGED, pFile });
}

void INSPECTOR_RML::OnNetworkFileDeleted (SNEEZE::FILE* pFile)
{
   std::lock_guard<std::mutex> Lock (m_pImpl->m_mutex);
   m_pImpl->m_aFileEvent.push_back ({ Impl::kFILE_EVENT_DELETED, pFile });
}

void INSPECTOR_RML::OnConsoleEntryCreated (std::shared_ptr<const SNEEZE::ENTRY> pEntryPtr)
{
   std::lock_guard<std::mutex> Lock (m_pImpl->m_mutex);
   m_pImpl->m_aEntryCreated.push_back (pEntryPtr);
}

void INSPECTOR_RML::OnConsoleEntryDeleted (std::shared_ptr<const SNEEZE::ENTRY> pEntryPtr)
{
   std::lock_guard<std::mutex> Lock (m_pImpl->m_mutex);
   m_pImpl->m_aEntryDeleted.push_back (pEntryPtr);
}

void INSPECTOR_RML::OnStorageSiloCreated (SNEEZE::SILO* pSilo)
{
   std::lock_guard<std::mutex> Lock (m_pImpl->m_mutex);
   m_pImpl->m_aSiloCreated.push_back (pSilo);
}

void INSPECTOR_RML::OnStorageSiloDeleted (SNEEZE::SILO* pSilo)
{
   std::lock_guard<std::mutex> Lock (m_pImpl->m_mutex);

   // The silo is freed once this returns, so if it has not been listed yet it
   // never is. What is left in m_aSiloCreated came after every deletion, even
   // when a new silo has a deleted one's address.
   auto& aSiloCreated = m_pImpl->m_aSiloCreated;
   aSiloCreated.erase (std::remove (aSiloCreated.begin (), aSiloCreated.end (), pSilo), aSiloCreated.end ());

   m_pImpl->m_aSiloDeleted.push_back (pSilo);
}

void INSPECTOR_RML::OnStorageUnitChanged (SNEEZE::SILO* pSilo, SNEEZE::eSILO_SCOPE /*eScope*/)
{
   std::lock_guard<std::mutex> Lock (m_pImpl->m_mutex);
   m_pImpl->m_aSiloChanged.push_back (pSilo);
}

void INSPECTOR_RML::ProcessPendingFiles ()
{
   ApplyPending ();

   // Drive the live glb preview window (show / dock / hide) once per frame.
   // Outside ApplyPending's lock: PREVIEW3D waits on the compositor.
   m_pImpl->UpdatePreview3D ();
}

void INSPECTOR_RML::ApplyPending ()
{
   std::vector<std::shared_ptr<const SNEEZE::ENTRY>> aEntryCreated;
   std::vector<std::shared_ptr<const SNEEZE::ENTRY>> aEntryDeleted;
   std::vector<SNEEZE::SILO*> aSiloChanged;
   bool bFilesChanged = false;
   bool bSilosChanged = false;

   // Every branch below edits the DOM. The Elements rebuild alone replaces
   // the whole tree every ~30 ticks.
   SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

   {
      // Held while FILEs and SILOs are read: Sneeze frees one once
      // OnNetworkFileDeleted or OnStorageSiloDeleted returns, and that callback
      // waits on this lock. Nothing below may take a Sneeze lock (FILE or SILO
      // Attach / Detach) while it is held.
      std::lock_guard<std::mutex> Lock (m_pImpl->m_mutex);
      aEntryCreated.swap (m_pImpl->m_aEntryCreated);
      aEntryDeleted.swap (m_pImpl->m_aEntryDeleted);
      aSiloChanged.swap (m_pImpl->m_aSiloChanged);

      bSilosChanged = m_pImpl->m_aSiloCreated.empty () == false  ||  m_pImpl->m_aSiloDeleted.empty () == false  ||  aSiloChanged.empty () == false;

      // Deleted first: see OnStorageSiloDeleted.
      if (IW_STORAGE_CONTAINERS* pStorageContainers = m_pImpl->StorageContainers ())
      {
         for (auto* pSilo : m_pImpl->m_aSiloDeleted)
            pStorageContainers->RemoveSilo (pSilo);

         for (auto* pSilo : m_pImpl->m_aSiloCreated)
            pStorageContainers->AddSilo (pSilo);
      }

      m_pImpl->m_aSiloDeleted.clear ();
      m_pImpl->m_aSiloCreated.clear ();

      std::vector<Impl::FILE_EVENT>& aFileEvent = m_pImpl->m_aFileEvent;
      IW_NETWORK_FILES*              pFiles     = m_pImpl->NetworkFiles ();

      if (aFileEvent.empty () == false  &&  pFiles)
      {
         IW_NETWORK_BODY* pBody = m_pImpl->NetworkBody ();
         IW_NETWORK_CONTAINERS* pContainers = pBody ? pBody->Containers () : nullptr;
         IW_ELEMENTS_CONTAINERS* pElementsContainers = m_pImpl->ElementsContainers ();

         // A file deleted later in the queue may already be freed, so its
         // earlier create / change events are skipped.
         std::vector<SNEEZE::FILE*> apDeleted;
         std::vector<bool>          abSkip (aFileEvent.size (), false);

         for (size_t nEvent = aFileEvent.size (); nEvent-- > 0; )
         {
            const Impl::FILE_EVENT& FileEvent = aFileEvent[nEvent];

            if (FileEvent.eEvent == Impl::kFILE_EVENT_DELETED)
               apDeleted.push_back (FileEvent.pFile);
            else abSkip[nEvent] = std::find (apDeleted.begin (), apDeleted.end (), FileEvent.pFile) != apDeleted.end ();
         }

         for (size_t nEvent = 0; nEvent < aFileEvent.size (); nEvent++)
         {
            SNEEZE::FILE* pFile = aFileEvent[nEvent].pFile;

            if (abSkip[nEvent] == false)
            {
               switch (aFileEvent[nEvent].eEvent)
               {
                  case Impl::kFILE_EVENT_CREATED:
                     pFiles->AddFile (pFile);

                     // Surface the file's origin in the Origins sidebar (AddContainer de-dupes).
                     if (pContainers)
                        pContainers->AddContainer (pFile->ContainerName ());
                     if (pElementsContainers)
                        pElementsContainers->AddContainer (pFile->ContainerName ());
                     break;

                  case Impl::kFILE_EVENT_CHANGED:
                     pFiles->UpdateFile (pFile);
                     break;

                  case Impl::kFILE_EVENT_DELETED:
                     if (pBody)
                        pBody->OnFileDeleted (pFile);
                     pFiles->RemoveFile (pFile);
                     break;
               }
            }
         }

         IW_NETWORK_STATUSBAR* pStatusbar = m_pImpl->NetworkStatusbar ();
         if (pStatusbar)
            pStatusbar->Update (pFiles->FileCount (), 0, 0, false);

         bFilesChanged = true;
      }

      aFileEvent.clear ();
   }

   if (bFilesChanged)
      m_pImpl->m_Window.Render ();

   if (aEntryCreated.empty () == false || aEntryDeleted.empty () == false)
   {
      IW_CONSOLE_ENTRIES* pConsoleEntries = m_pImpl->ConsoleEntries ();

      if (pConsoleEntries)
      {
         IW_CONSOLE_BODY* pBody = m_pImpl->ConsoleBody ();
         IW_CONSOLE_CONTAINERS* pContainers = pBody ? pBody->Containers () : nullptr;

         for (std::shared_ptr<const SNEEZE::ENTRY> pEntry : aEntryCreated)
         {
            pConsoleEntries->AddEntry (pEntry);

            // Surface the file's origin in the Origins sidebar (AddContainer de-dupes).
            if (pContainers)
               pContainers->AddContainer (pEntry->Container ()->Identity ()->DisplayName ());
         }

         for (std::shared_ptr<const SNEEZE::ENTRY> pEntry : aEntryDeleted)
         {
            if (pBody)
               pBody->onEntryDeleted (pEntry);
            pConsoleEntries->RemoveEntry (pEntry);
         }

         IW_NETWORK_STATUSBAR* pStatusbar = m_pImpl->NetworkStatusbar ();
         if (pStatusbar)
            pStatusbar->Update (pConsoleEntries->EntryCount (), 0, 0, false);

         m_pImpl->m_Window.Render ();
      }
   }

   if (bSilosChanged)
   {
      IW_STORAGE_PREVIEW* pStoragePreview = m_pImpl->StoragePreview ();

      // A unit-change on the silo currently shown in the preview means its
      // key/value view is stale -- re-render it in place.
      if (pStoragePreview)
      {
         for (auto* pSilo : aSiloChanged)
         {
            if (pSilo == pStoragePreview->CurrentSilo ())
            {
               pStoragePreview->Refresh ();
               break;
            }
         }
      }

      m_pImpl->m_Window.Render ();
   }

   // Refresh the Elements fabric/node tree. The scene is built/mutated on other
   // threads with no change notification, so we poll: rebuild immediately when
   // the inspector becomes visible, then periodically (~every 30 ticks) while it
   // stays open. Throttled so we don't rebuild the DOM every frame.
   bool bVisible = m_pImpl->m_Window.IsVisible ();

   if (m_pImpl->m_pScene  &&  bVisible)
   {
      bool bForce = !m_pImpl->m_bElementsWasVisible;

      if (bForce  ||  ++m_pImpl->m_nElementsTick >= 30)
      {
         m_pImpl->m_nElementsTick = 0;

         if (IW_ELEMENTS_TREE* pTree = m_pImpl->ElementsTree ())
         {
            if (pTree->Rebuild ())
               m_pImpl->m_Window.Render ();
         }
      }
   }

   m_pImpl->m_bElementsWasVisible = bVisible;

   if (m_pImpl->m_pContext  &&  bVisible  &&  m_pImpl->m_nActiveTab == Impl::kTAB_COMPOSITOR)
   {
      auto tpNow = std::chrono::steady_clock::now ();

      if (std::chrono::duration<double> (tpNow - m_pImpl->m_tpCompositor).count () >= 0.2)
      {
         m_pImpl->m_tpCompositor = tpNow;

         SNEEZE::VIEWPORT* pViewport   = m_pImpl->m_pContext->Viewport ();
         IW_COMPOSITOR*    pCompositor = m_pImpl->Compositor ();

         if (pViewport  &&  pCompositor)
         {
            pCompositor->Update (pViewport);
            m_pImpl->m_Window.Render ();
         }
      }
   }
}
