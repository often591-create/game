#include "EngineVoice.h"
#include "Sound/SoundWave.h"

UEngineVoice::UEngineVoice(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    bAutoActivate=false;
    bAllowSpatialization=false;
    bStopWhenOwnerDestroyed=true;
}

void UEngineVoice::UpdateDrive(int32 Index,float Kmh,bool bGas,bool bPreview,bool bSilent,float DeltaSeconds)
{
    if(Index<12||Index>15||(bSilent&&!bPreview)){
        if(IsPlaying())Stop();
        ActiveCar=-1;
        return;
    }
    static constexpr float Top[4]={219,250,296,310};
    static constexpr float BasePitch[4]={.88f,1.18f,.93f,.91f};
    static constexpr int32 Steps[4]={6,8,7,7};
    static constexpr float Changes[4][8]={
        {.256f,.449f,.651f,.805f,.94f,1.12f},
        {.248f,.392f,.61f,.754f,.919f,1.04f,1.28f,1.62f},
        {.268f,.451f,.564f,.694f,.819f,.93f,1.018f},
        {.278f,.41f,.541f,.685f,.817f,.936f,1.027f}
    };
    const int32 Slot=Index-12;
    const float Speed=FMath::Abs(Kmh)/Top[Slot];
    if(Banks.IsEmpty())Banks.SetNum(4);
    if(Index!=ActiveCar||bWasPreview!=bPreview){
        Stop();
        if(!Banks[Slot]){
            const FString Name=FString::Printf(TEXT("/Game/Drive/motor%d.motor%d"),Slot+4,Slot+4);
            Banks[Slot]=LoadObject<USoundWave>(nullptr,*Name);
            if(Banks[Slot])Banks[Slot]->bLooping=true;
        }
        ActiveCar=Index;
        bWasPreview=bPreview;
        SetSound(Banks[Slot].Get());
        GearIndex=0;
        while(GearIndex+1<Steps[Slot]&&Speed>Changes[Slot][GearIndex])++GearIndex;
        Blip=0;
        ShiftTime=0;
        Ratio=.55f;
    }
    if(!Banks[Slot])return;
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,.1f);
    ShiftTime=FMath::Max(0.f,ShiftTime-Dt);
    if(!bPreview&&ShiftTime==0){
        const int32 Previous=GearIndex;
        if(GearIndex+1<Steps[Slot]&&Speed>Changes[Slot][GearIndex]*(bGas?.965f:.78f))++GearIndex;
        else if(GearIndex>0&&Speed<Changes[Slot][GearIndex-1]*(bGas?.76f:.62f))--GearIndex;
        if(Previous!=GearIndex)ShiftTime=.285f;
    }
    Blip+=Dt;
    const float Load=bPreview?FMath::Min(1.f,Blip/.32f)*FMath::Clamp(1.f-(Blip-.32f)/1.1f,0.f,1.f)
        :FMath::Min(1.f,Speed/Changes[Slot][GearIndex]+(bGas?.04f:0.f));
    const float Target=FMath::Clamp((.55f+1.3f*Load)*BasePitch[Slot],.5f,2.f);
    Ratio=FMath::FInterpTo(Ratio,Target,Dt,12.f);
    SetPitchMultiplier(Ratio);
    SetVolumeMultiplier((.13f+.28f*Load+(bGas?.19f:0.f))*(ShiftTime>.175f?.54f:1.f));
    if(!IsPlaying())Play();
}
