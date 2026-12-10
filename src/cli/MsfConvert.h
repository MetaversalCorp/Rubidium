// Copyright 2026 Metaversal Corporation. All rights reserved.
//
// MSF_CONVERT -- rewrites the node trees of an older fabric in the current
// MSF node tree format (SneezeDoc spec/msf-node-tree.md, Appendix A). Driven
// by MSF_CLI's --convert-msf mode; needs no ENGINE.

#ifndef RUBIDIUM_CLI_MSFCONVERT_H
#define RUBIDIUM_CLI_MSFCONVERT_H

namespace RUBIDIUM
{
   class MSF_CONVERT
   {
   public:
      // Converts sInput (fabric JSON, or a signed .msf whose payload is used) into sOutput. Every object with a Head.Self is a node tree and is rewritten; everything else is copied unchanged. Prints a summary and every problem found to stdout. Returns false only when the input is not a fabric.
      static bool Convert (const std::string& sInput, const char* sInPath, std::string& sOutput);
   };
}

#endif // RUBIDIUM_CLI_MSFCONVERT_H
