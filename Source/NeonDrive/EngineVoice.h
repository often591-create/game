#pragma once
#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "EngineVoice.generated.h"

class USoundWave;

UCLASS()
class UEngineVoice : public UAudioComponent
{
    GENERATED_BODY()
public:
    UEngineVoice(const FObjectInitializer& ObjectInitializer);
    void UpdateDrive(int32 Index, float Kmh, bool bGas, bool bPreview, bool bSilent, float DeltaSeconds);
private:
    UPROPERTY(Transient) TArray<TObjectPtr<USoundWave>> Banks;
    int32 ActiveCar = -1;
    int32 GearIndex = 0;
    bool bWasPreview = false;
    float Blip = 0;
    float ShiftTime = 0;
    float Ratio = .55f;
};
