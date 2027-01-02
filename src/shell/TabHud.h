// Copyright 2026 Metaversal Corporation. All rights reserved.
//
// TABHUD -- what the browser itself puts in a tab's HUD, and what it does when
// the user clicks there: the drawer, the browser's settings, the view settings
// of the fabric the tab is on, help, the profile, and the time. It owns the HUD
// and is the same for every platform's tab.
//
// Everything is called on the UI thread except Primary_Opened.

#ifndef RUBIDIUM_SHELL_TABHUD_H
#define RUBIDIUM_SHELL_TABHUD_H

namespace RUBIDIUM
{
   // What it needs of its tab.
   class ITABHUD
   {
   public:
      virtual ~ITABHUD () = default;

      // Any thread. There is something for Tick.
      virtual void TabHud_Wake   () = 0;

      // Called at the end of Tick, since both replace the tab's context.
      virtual void TabHud_Go     (const std::string& sUrl) = 0;
      virtual void TabHud_Reload () = 0;
   };

   class TABHUD
   {
   public:
      TABHUD (ITABHUD* pTab, SNEEZE::ENGINE* pEngine);

      // Once the tab's context has closed and nothing draws the HUD.
      ~TABHUD ();

      SNEEZE::HUD* Hud () const;

      // --- The tab's context ---
      //
      // Opening comes before ENGINE::Context_Open, which can report the primary
      // fabric before it returns. Closing comes before ENGINE::Context_Close,
      // while the files being fetched can still be closed.

      void Context_Opening (const std::string& sUrl, SNEEZE::CONTEXT::eSESSION eSession);
      void Context_Opened  (SNEEZE::CONTEXT* pContext);
      void Context_Closing ();
      void Context_Closed  ();

      // ICONTEXT::OnPrimaryOpened, on a network thread.
      void Primary_Opened  (SNEEZE::FABRIC* pFabric, const std::string& sUrl, SNEEZE::USER_DEFAULT& User);

      // Each time around the tab's loop, whether or not it is in front. It can
      // replace the tab's context before it returns.
      void Tick ();

      // --- What the tab is called ---

      const std::string& Name  () const;
      const std::string& Image () const;      // the icon's pathname, or empty
      const std::string& Logo  () const;      // its logo's, which is shown in place of the icon and the name

      // True once after any of them changes.
      bool Changed_Take ();

      // --- Opening what is in it, whether or not the HUD is on ---

      void Settings_Open ();
      void Address_Open  ();

      // The HUD's main menu, when the HUD is on.
      void Menu_Toggle   ();

      // What the user typed, as a URL. Empty when there was nothing.
      static std::string Url_Typed (const std::string& sText);

   private:
      class Impl;
      Impl* m_pImpl;
   };
}

#endif // RUBIDIUM_SHELL_TABHUD_H
