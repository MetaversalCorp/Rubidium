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

#ifndef RUBIDIUM_LOGGER_H
#define RUBIDIUM_LOGGER_H

class ILOGGER
{
public:
   virtual ~ILOGGER () = default;

   virtual void onMessage (std::string& sLine) = 0;
};

class LOGGER
{
public:
   enum eLOGLEVEL
   {
      kLOGLEVEL_Trace,
      kLOGLEVEL_Info,
      kLOGLEVEL_Warning,
      kLOGLEVEL_Error,
      kLOGLEVEL_Off,

      kLOGLEVEL_COUNT
   };

public:
   LOGGER (ILOGGER* pLogger);
   ~LOGGER ();

   void LogLevel (eLOGLEVEL Level);
   eLOGLEVEL LogLevel () const;

   void Log (eLOGLEVEL Level, std::string sModule, std::string sMessage);

private:
   class Impl;
   Impl* m_pImpl;
};

#endif // RUBIDIUM_LOGGER_H
