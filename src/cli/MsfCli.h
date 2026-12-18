// Copyright 2026 Metaversal Corporation. All rights reserved.
//
// MSF_CLI -- command-line signing / verification / conversion mode for
// Rubidium. Mirrors Sneeze's standalone SignMsf tool: when the executable is
// launched with --sign, --verify or --convert-msf, Rubidium performs the
// operation on an .msf file and exits instead of opening the browser window.
// Built on SNEEZE::MSF and MSF_CONVERT, which require no ENGINE.

#ifndef RUBIDIUM_CLI_MSFCLI_H
#define RUBIDIUM_CLI_MSFCLI_H

namespace RUBIDIUM
{
   class MSF_CLI
   {
   public:
      // True when the command line requests sign / verify / convert mode (--sign, --verify or --convert-msf present) rather than launching the browser GUI.
      static bool IsCommand (int nArgc, char** aArgv);

      // Perform the requested sign / verify / convert operation and return a process exit code (0 = success). Only meaningful when IsCommand() is true.
      static int  Run (int nArgc, char** aArgv);
   };
}

#endif // RUBIDIUM_CLI_MSFCLI_H
