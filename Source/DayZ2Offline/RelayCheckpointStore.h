#pragma once

#include "CoreMinimal.h"

class URelayRunSave;
enum class ERelayCheckpointState : uint8;

class FRelayCheckpointStore
{
public:
    static FString SlotForRun(const FGuid& RunId);
    static bool List(TArray<FString>& Slots, FString& Error);
    static bool SaveAndExit(const FString& Slot, URelayRunSave& Snapshot, FString& Error);
    static URelayRunSave* Inspect(const FString& Slot, FString& Error);
    static URelayRunSave* Claim(const FString& Slot, const FGuid& RunId, int64 Sequence, FString& Error);
    static bool Finish(const FString& Slot, const FGuid& RunId, int64 Sequence,
        ERelayCheckpointState Outcome, FString& Error);
    static bool Discard(const FString& Slot, FString& Error);
};
