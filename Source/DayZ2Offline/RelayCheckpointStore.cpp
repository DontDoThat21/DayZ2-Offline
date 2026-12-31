#include "RelayCheckpointStore.h"
#include "RelayRunSave.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "PlatformFeatures.h"
#include "SaveGameSystem.h"

namespace
{
constexpr int32 UserIndex = 0;
const FString LegacySlot(TEXT("BreakwaterRelay_Run_v1"));
const FString SlotPrefix(TEXT("BreakwaterRelay_Run_v1_"));

bool ValidSlot(const FString& Slot)
{
    if (Slot.IsEmpty() || Slot.Len() > 96) return false;
    for (TCHAR Character : Slot)
        if (!((Character >= TEXT('a') && Character <= TEXT('z')) ||
              (Character >= TEXT('A') && Character <= TEXT('Z')) ||
              (Character >= TEXT('0') && Character <= TEXT('9')) ||
              Character == TEXT('_') || Character == TEXT('-')))
            return false;
    return true;
}

class FCheckpointLock
{
public:
    FCheckpointLock()
    {
        Semaphore = FPlatformProcess::NewInterprocessSynchObject(TEXT("DayZ2OfflineCheckpointV1"), true, 1);
        Locked = Semaphore && Semaphore->TryLock(0);
    }

    ~FCheckpointLock()
    {
        if (Locked) Semaphore->Unlock();
        if (Semaphore) FPlatformProcess::DeleteInterprocessSynchObject(Semaphore);
    }

    bool IsLocked() const { return Locked; }

private:
    FPlatformProcess::FSemaphore* Semaphore = nullptr;
    bool Locked = false;
};

URelayRunSave* ReadOwned(const FString& Slot, FString& Error)
{
    USaveGame* Raw = UGameplayStatics::LoadGameFromSlot(Slot, UserIndex);
    URelayRunSave* Save = Cast<URelayRunSave>(Raw);
    if (!Save)
    {
        Error = TEXT("Checkpoint is unreadable or belongs to another system");
        return nullptr;
    }
    return Save->Validate(Error) ? Save : nullptr;
}
}

FString FRelayCheckpointStore::SlotForRun(const FGuid& RunId)
{
    return SlotPrefix + RunId.ToString(EGuidFormats::Digits);
}

bool FRelayCheckpointStore::List(TArray<FString>& Slots, FString& Error)
{
    Slots.Reset();
    Error.Reset();
    FCheckpointLock Lock;
    if (!Lock.IsLocked())
    {
        Error = TEXT("Checkpoint storage is busy");
        return false;
    }
    ISaveGameSystem* System = IPlatformFeaturesModule::Get().GetSaveGameSystem();
    TArray<FString> AllSlots;
    if (!System || !System->GetSaveGameNames(AllSlots, UserIndex))
    {
        Error = TEXT("Could not list saved runs");
        return false;
    }
    for (const FString& Slot : AllSlots)
    {
        if (Slot == LegacySlot)
        {
            Slots.Add(Slot);
            continue;
        }
        FGuid RunId;
        if (Slot.StartsWith(SlotPrefix, ESearchCase::CaseSensitive) &&
            FGuid::ParseExact(Slot.RightChop(SlotPrefix.Len()), EGuidFormats::Digits, RunId) &&
            RunId.IsValid())
            Slots.Add(Slot);
    }
    Slots.Sort();
    return true;
}

bool FRelayCheckpointStore::SaveAndExit(const FString& Slot, URelayRunSave& Snapshot, FString& Error)
{
    Error.Reset();
    FCheckpointLock Lock;
    if (!Lock.IsLocked())
    {
        Error = TEXT("Checkpoint storage is busy");
        return false;
    }
    if (!ValidSlot(Slot) || Snapshot.State != ERelayCheckpointState::Available || !Snapshot.Validate(Error))
    {
        if (Error.IsEmpty()) Error = TEXT("Invalid checkpoint request");
        return false;
    }
    if (UGameplayStatics::DoesSaveGameExist(Slot, UserIndex))
    {
        const URelayRunSave* Previous = ReadOwned(Slot, Error);
        if (!Previous) return false;
        if (Previous->State != ERelayCheckpointState::Claimed || Previous->RunId != Snapshot.RunId ||
            Previous->Sequence == MAX_int64 || Snapshot.Sequence != Previous->Sequence + 1)
        {
            Error = TEXT("Checkpoint slot is already occupied");
            return false;
        }
    }
    else if (Snapshot.Sequence != 1)
    {
        Error = TEXT("Checkpoint history is missing");
        return false;
    }
    if (!UGameplayStatics::SaveGameToSlot(&Snapshot, Slot, UserIndex))
    {
        Error = TEXT("Could not write checkpoint");
        return false;
    }
    return true;
}

URelayRunSave* FRelayCheckpointStore::Inspect(const FString& Slot, FString& Error)
{
    Error.Reset();
    FCheckpointLock Lock;
    if (!Lock.IsLocked())
    {
        Error = TEXT("Checkpoint storage is busy");
        return nullptr;
    }
    if (!ValidSlot(Slot))
    {
        Error = TEXT("Invalid checkpoint slot");
        return nullptr;
    }
    if (!UGameplayStatics::DoesSaveGameExist(Slot, UserIndex))
    {
        Error = TEXT("No checkpoint found");
        return nullptr;
    }
    URelayRunSave* Save = ReadOwned(Slot, Error);
    if (!Save || !Save->CanResume(Error)) return nullptr;
    return Save;
}

URelayRunSave* FRelayCheckpointStore::Claim(const FString& Slot, const FGuid& RunId, int64 Sequence, FString& Error)
{
    Error.Reset();
    FCheckpointLock Lock;
    if (!Lock.IsLocked())
    {
        Error = TEXT("Checkpoint storage is busy");
        return nullptr;
    }
    if (!ValidSlot(Slot))
    {
        Error = TEXT("Invalid checkpoint slot");
        return nullptr;
    }
    if (!UGameplayStatics::DoesSaveGameExist(Slot, UserIndex))
    {
        Error = TEXT("No checkpoint found");
        return nullptr;
    }
    URelayRunSave* Save = ReadOwned(Slot, Error);
    if (!Save || !Save->CanResume(Error)) return nullptr;
    if (Save->RunId != RunId || Save->Sequence != Sequence)
    {
        Error = TEXT("Checkpoint changed before it could be claimed");
        return nullptr;
    }
    Save->State = ERelayCheckpointState::Claimed;
    if (!UGameplayStatics::SaveGameToSlot(Save, Slot, UserIndex))
    {
        Error = TEXT("Could not claim checkpoint");
        return nullptr;
    }
    return Save;
}

bool FRelayCheckpointStore::Finish(const FString& Slot, const FGuid& RunId, int64 Sequence,
    ERelayCheckpointState Outcome, FString& Error)
{
    Error.Reset();
    FCheckpointLock Lock;
    if (!Lock.IsLocked())
    {
        Error = TEXT("Checkpoint storage is busy");
        return false;
    }
    if (Outcome != ERelayCheckpointState::Dead && Outcome != ERelayCheckpointState::Completed)
    {
        Error = TEXT("Invalid run outcome");
        return false;
    }
    if (!ValidSlot(Slot))
    {
        Error = TEXT("Invalid checkpoint slot");
        return false;
    }
    if (!UGameplayStatics::DoesSaveGameExist(Slot, UserIndex))
    {
        Error = TEXT("No checkpoint found");
        return false;
    }
    URelayRunSave* Save = ReadOwned(Slot, Error);
    if (!Save) return false;
    if (Save->State != ERelayCheckpointState::Claimed || Save->RunId != RunId || Save->Sequence != Sequence)
    {
        Error = TEXT("Checkpoint belongs to another run or is not claimed");
        return false;
    }
    Save->State = Outcome;
    if (!UGameplayStatics::SaveGameToSlot(Save, Slot, UserIndex))
    {
        Error = TEXT("Could not record run outcome");
        return false;
    }
    return true;
}

bool FRelayCheckpointStore::Discard(const FString& Slot, FString& Error)
{
    Error.Reset();
    FCheckpointLock Lock;
    if (!Lock.IsLocked())
    {
        Error = TEXT("Checkpoint storage is busy");
        return false;
    }
    if (!ValidSlot(Slot))
    {
        Error = TEXT("Invalid checkpoint slot");
        return false;
    }
    if (!UGameplayStatics::DoesSaveGameExist(Slot, UserIndex))
    {
        Error = TEXT("No checkpoint found");
        return false;
    }
    if (!ReadOwned(Slot, Error)) return false;
    if (!UGameplayStatics::DeleteGameInSlot(Slot, UserIndex))
    {
        Error = TEXT("Could not discard checkpoint");
        return false;
    }
    return true;
}
