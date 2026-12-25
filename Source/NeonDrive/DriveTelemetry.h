#pragma once

#include "Containers/UnrealString.h"

namespace ND
{
    // Call from the HUD on the game thread. Pass false when hidden to reset
    // the CPU interval. The returned string is owned by the sampler.
    const FString& DriveTelemetry(bool bEnabled);
}
