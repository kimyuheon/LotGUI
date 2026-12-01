#pragma once

#include "platform/platform_backend.h"

namespace lotui {

// A standalone window driven by a foreign-language host's message loop.
std::unique_ptr<PlatformBackend> createHostedWindowsPlatformBackend();

} // namespace lotui
