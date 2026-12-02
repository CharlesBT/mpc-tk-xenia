#pragma once

#include <cstdint>

namespace dsp56k
{
	// Xenia processes 128 host frames at a time. The XT hardware path splits larger
	// requests into at most 1024 frames, and extra device latency uses at most half the ring.
	inline constexpr uint32_t g_audioRingSize = 4096;
}
