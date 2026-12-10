// Compile against actual WioWindow (not a graphics core dependency).
#include "WioGraphicsWindowAdapter.h"
#include <type_traits>
static_assert(std::is_same_v<decltype(&WioGraphics::WindowAdapter::Register), WioGraphics::Native::Code(*)(WioGraphics::Native::Id, WioGraphics::Native::Id&)>);
