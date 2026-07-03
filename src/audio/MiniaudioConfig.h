#pragma once

// Central miniaudio configuration. Every translation unit that touches
// miniaudio types MUST include this header (never miniaudio.h directly):
// the MA_* switches below change struct layouts, so mixing configurations
// across TUs would violate the ODR.

#define MA_ENABLE_ONLY_SPECIFIC_BACKENDS
#define MA_ENABLE_WASAPI
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE

#include "miniaudio/miniaudio.h"
