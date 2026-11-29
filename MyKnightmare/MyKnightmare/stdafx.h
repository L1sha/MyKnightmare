#pragma once

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <objbase.h> // WIN32_LEAN_AND_MEAN이 COM 헤더를 빼므로 명시적으로 포함
#include <tchar.h>
#include <memory>
#include <vector>
#include <deque>
#include <list>
#include <array>
#include <random>
#include <string>
#include <string_view>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <ctime>

using tstring = std::basic_string<TCHAR>;
namespace fs = std::filesystem;

#include "Singleton.h"
#include "Render.h"
#include "Enum.h"
#include "Pixel.h"
