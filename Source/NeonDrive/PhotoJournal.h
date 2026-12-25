#pragma once
#include "CoreMinimal.h"

// The collection is independent of region. Each of the four bytes represents
// one time of day, with one bit per scenic stop.
struct FNeonPhotoJournal
{
    bool Active=false,Hidden=false,Landscape=false;
    float Angle=.82f,Height=2.1f,Fov=68.f;
    int32 Finger=INDEX_NONE;
    float LastX=0.f,LastY=0.f;
    FString Notice;
    void Load();
    void Open();
    void Capture(int32 Slot);
    void Update();
    bool Pending()const{return !Filename.IsEmpty();}
    bool Has(int32 Slot)const{return Slot>=0&&Slot<32&&(Collected&(1u<<Slot))!=0;}
    int32 Next()const;
    int32 Count()const;
private:
    uint32 Collected=0;
    int32 PendingSlot=INDEX_NONE;
    FString Filename;
    double Deadline=0.,CheckAt=0.,NoticeUntil=0.;
    void Message(const TCHAR* Text);
    bool Store(uint32 Mask)const;
};
