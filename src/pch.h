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

#ifndef RUBIDIUM_PCH_H
#define RUBIDIUM_PCH_H

#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <mutex>
#include <thread>
#include <queue>
#include <functional>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <cstring>
#include <sstream>

#include <nlohmann/json.hpp>

#include <SDL3/SDL.h>
#include <RmlUi/Core.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/EventListener.h>
#include <RmlUi/Core/ElementUtilities.h>

#include <Sneeze.h>

#include "logger/Logger.h"
#include "shell/App.h"
#ifndef RUBIDIUM_PLATFORM_WINDOWS
#include "shell/App_SDL.h"
#endif
#include "canvas/Canvas.h"
#include "Native.h"
#include "Utils.h"

#ifdef _WIN32
#undef GetNextSibling    // Needed for RmlUi/Core.h
#undef GetFirstChild     // Needed for RmlUi/Core.h
#endif

#endif // RUBIDIUM_PCH_H
