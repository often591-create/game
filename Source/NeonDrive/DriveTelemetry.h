#pragma once

#include "Containers/UnrealString.h"

namespace ND
{
    void ReportFrames(double Now, int32 Mode, int32 Width, int32 Height, int32 RaySupport);
    // Call from the HUD on the game thread. Pass false when hidden to reset
    // the CPU interval. The returned string is owned by the sampler.
    const FString& DriveTelemetry(bool bEnabled);
}
