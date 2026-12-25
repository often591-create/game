#include "PhotoJournal.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Serialization/Archive.h"
#include "UnrealClient.h"

namespace
{
constexpr TCHAR AlbumSlot[]=TEXT("NeonDriveScenicV1");

// Request completion alone does not guarantee that the viewport wrote
// anything. Check both ends of the unique output, including the PNG IEND.
bool CompletedPhoto(const FString& Filename)
{
    IFileManager& Files=IFileManager::Get();
    if(Files.FileSize(*Filename)<67)return false;
    TUniquePtr<FArchive> Reader(Files.CreateFileReader(*Filename));
    if(!Reader||Reader->TotalSize()<67)return false;
    constexpr uint8 Magic[]={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82};
    constexpr uint8 End[]={0,0,0,0,73,69,78,68,174,66,96,130};
    uint8 Header[24]{},Tail[12]{};
    Reader->Serialize(Header,sizeof(Header));
    Reader->Seek(Reader->TotalSize()-sizeof(Tail));
    Reader->Serialize(Tail,sizeof(Tail));
    return !Reader->IsError()&&!FMemory::Memcmp(Header,Magic,sizeof(Magic))
        &&(Header[16]|Header[17]|Header[18]|Header[19])
        &&(Header[20]|Header[21]|Header[22]|Header[23])
        &&!FMemory::Memcmp(Tail,End,sizeof(End));
}
}

void FNeonPhotoJournal::Load()
{
    TArray<uint8> Data;
    Collected=0;
    if(UGameplayStatics::LoadDataFromSlot(Data,AlbumSlot,0)&&Data.Num()==4)
        for(int32 I=0;I<4;++I)Collected|=uint32(Data[I])<<(I*8);
}

bool FNeonPhotoJournal::Store(uint32 Mask)const
{
    TArray<uint8> Data;
    for(int32 I=0;I<4;++I)Data.Add(uint8(Mask>>(I*8)));
    return UGameplayStatics::SaveDataToSlot(Data,AlbumSlot,0);
}

int32 FNeonPhotoJournal::Next()const
{
    for(int32 I=0;I<32;++I)if(!Has(I))return I;
    return INDEX_NONE;
}

int32 FNeonPhotoJournal::Count()const
{
    int32 Found=0;
    for(uint32 Mask=Collected;Mask;Mask&=Mask-1)++Found;
    return Found;
}

void FNeonPhotoJournal::Open()
{
    Active=true;Hidden=false;Landscape=false;Finger=INDEX_NONE;
    Angle=.82f;Height=2.1f;Fov=68.f;Notice.Reset();
}

void FNeonPhotoJournal::Message(const TCHAR* Text)
{
    Notice=Text;NoticeUntil=FPlatformTime::Seconds()+3.;
}

void FNeonPhotoJournal::Capture(int32 Slot)
{
    if(Pending()||FScreenshotRequest::IsScreenshotRequested())return;
    const FString Folder=FPaths::Combine(FPaths::ScreenShotDir(),TEXT("NeonDrive"));
    if(!IFileManager::Get().MakeDirectory(*Folder,true)){
        Message(TEXT("無法建立照片資料夾"));return;
    }
    const FString Name=FString(TEXT("Neon_"))+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".png");
    Filename=FPaths::Combine(Folder,Name);
    PendingSlot=Slot;
    CheckAt=FPlatformTime::Seconds();Deadline=CheckAt+8.;
    FScreenshotRequest::RequestScreenshot(Filename,false,false,false,FIntRect(0,0,0,0),true);
}

void FNeonPhotoJournal::Update()
{
    const double Now=FPlatformTime::Seconds();
    if(!Notice.IsEmpty()&&Now>=NoticeUntil)Notice.Reset();
    if(!Pending()||Now<CheckAt)return;
    CheckAt=Now+.1;
    if(!FScreenshotRequest::IsScreenshotRequested()&&CompletedPhoto(Filename)){
        if(PendingSlot<0||PendingSlot>=32||Has(PendingSlot))Message(TEXT("照片已儲存"));
        else{
            const uint32 WithPhoto=Collected|(1u<<PendingSlot);
            if(Store(WithPhoto)){Collected=WithPhoto;Message(TEXT("照片已儲存，新增一枚景點印記"));}
            else Message(TEXT("照片已儲存，收藏進度寫入失敗"));
        }
    }else if(Now>=Deadline)Message(TEXT("未確認照片寫入，收藏進度維持不變"));
    else return;
    Filename.Reset();PendingSlot=INDEX_NONE;
}
