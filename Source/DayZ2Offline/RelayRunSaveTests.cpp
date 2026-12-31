#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "RelayCheckpointStore.h"
#include "RelayFootsteps.h"
#include "RelayRunSave.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRelayFootstepsTest, "DayZ2Offline.Relay.Footsteps",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRelayFootstepsTest::RunTest(const FString& Parameters)
{
    FRelayFootsteps Steps;
    TestFalse(TEXT("Standing is silent"), Steps.Step(0, true, false, false, false));
    TestFalse(TEXT("Airborne movement is silent"), Steps.Step(1, false, true, false, true));
    TestTrue(TEXT("Walking begins with a step"), Steps.Step(2, true, true, false, false));
    TestFalse(TEXT("Walking respects cadence"), Steps.Step(2.44, true, true, false, false));
    TestTrue(TEXT("Walking repeats"), Steps.Step(2.46, true, true, false, false));
    TestFalse(TEXT("Stopping is silent"), Steps.Step(3, true, false, false, false));
    TestTrue(TEXT("Sprinting starts after stopping"), Steps.Step(3.1, true, true, false, true));
    TestFalse(TEXT("Sprint cadence is bounded"), Steps.Step(3.4, true, true, false, true));
    TestTrue(TEXT("Sprint cadence repeats"), Steps.Step(3.43, true, true, false, true));
    TestFalse(TEXT("Stopping resets cadence"), Steps.Step(4, true, false, true, false));
    TestTrue(TEXT("Crouching starts after stopping"), Steps.Step(4.1, true, true, true, false));
    TestFalse(TEXT("Crouched cadence is slower"), Steps.Step(4.7, true, true, true, false));
    TestTrue(TEXT("Crouched cadence repeats"), Steps.Step(4.76, true, true, true, false));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRelayRunSaveTest, "DayZ2Offline.Relay.CheckpointSchema",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRelayRunSaveTest::RunTest(const FString& Parameters)
{
    URelayRunSave* Save = NewObject<URelayRunSave>();
    Save->RunId = FGuid::NewGuid();
    Save->Infected.SetNum(URelayRunSave::InfectedCount);
    Save->PlayerTransform.SetLocation(FVector(31000, 2800, 1400));
    Save->SearchedMask = 3;
    Save->Water = 1;
    Save->Food = 2;
    Save->Nutrition = 67.25;
    Save->NutritionCause = TEXT("Ate a ration");
    Save->WeatherElapsed = 35;
    Save->Infected[0].Health = 1;
    Save->Infected[0].HasLocation = true;
    Save->Infected[0].Location = FVector(31500, 1450, 1400);
    Save->Infected[0].Target = FVector(31000, 2800, 1400);
    Save->Infected[0].AlertSeconds = 4;

    FString Error;
    TestTrue(TEXT("Valid checkpoint can resume"), Save->CanResume(Error));
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Checkpoint serializes"), UGameplayStatics::SaveGameToMemory(Save, Bytes)))
        return false;
    URelayRunSave* Loaded = Cast<URelayRunSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Checkpoint deserializes as its own class"), Loaded))
        return false;
    TestTrue(TEXT("Round-trip checkpoint can resume"), Loaded->CanResume(Error));
    TestEqual(TEXT("Run identity survives"), Loaded->RunId, Save->RunId);
    TestEqual(TEXT("Objective survives"), Loaded->SearchedMask, 3);
    TestEqual(TEXT("Food survives"), Loaded->Food, 2);
    TestFalse(TEXT("Unsearched refrigerator survives"), Loaded->FridgeSearched);
    TestEqual(TEXT("Nutrition survives"), Loaded->Nutrition, 67.25);
    TestEqual(TEXT("Nutrition cause survives"), Loaded->NutritionCause, Save->NutritionCause);
    TestEqual(TEXT("Weather clock survives"), Loaded->WeatherElapsed, 35.0);
    TestEqual(TEXT("Infected state survives"), Loaded->Infected[0].Health, 1);
    TestEqual(TEXT("Infected alert survives"), Loaded->Infected[0].AlertSeconds, 4.0);
    TestTrue(TEXT("Infected position survives"), Loaded->Infected[0].Location.Equals(Save->Infected[0].Location));

    Loaded->SearchedMask = 0;
    Loaded->Water = 0;
    Loaded->Food = 1;
    TestFalse(TEXT("Refrigerator food requires the refrigerator to be searched"), Loaded->CanResume(Error));
    Loaded->FridgeSearched = true;
    TestTrue(TEXT("A searched refrigerator permits one ration"), Loaded->CanResume(Error));
    TArray<uint8> FridgeBytes;
    if (!TestTrue(TEXT("Searched refrigerator checkpoint serializes"),
        UGameplayStatics::SaveGameToMemory(Loaded, FridgeBytes)))
        return false;
    URelayRunSave* FridgeLoaded = Cast<URelayRunSave>(UGameplayStatics::LoadGameFromMemory(FridgeBytes));
    if (!TestNotNull(TEXT("Searched refrigerator checkpoint deserializes"), FridgeLoaded))
        return false;
    TestTrue(TEXT("Refrigerator search state survives"), FridgeLoaded->FridgeSearched);
    TestTrue(TEXT("Refrigerator ration remains valid after loading"), FridgeLoaded->CanResume(Error));
    Loaded->Food = 2;
    TestFalse(TEXT("One refrigerator cannot supply multiple rations"), Loaded->CanResume(Error));
    Loaded->SearchedMask = (1 << URelayRunSave::CaseCount) - 1;
    Loaded->Food = URelayRunSave::CaseCount + 1;
    TestTrue(TEXT("All cases and the refrigerator allow six rations"), Loaded->CanResume(Error));
    Loaded->FridgeSearched = false;
    TestFalse(TEXT("Six rations require the refrigerator"), Loaded->CanResume(Error));
    Loaded->SearchedMask = 3;
    Loaded->Water = 1;
    Loaded->Food = 2;

    Loaded->Magazine = 12;
    Loaded->Reserve = 0;
    TestTrue(TEXT("Reloaded starting ammunition can be saved"), Loaded->CanResume(Error));
    Loaded->SearchedMask = 7;
    Loaded->Magazine = 30;
    TestTrue(TEXT("A full magazine from searched supplies can be saved"), Loaded->CanResume(Error));
    Loaded->SearchedMask = 15;
    Loaded->Magazine = 31;
    TestFalse(TEXT("Magazine capacity is enforced"), Loaded->CanResume(Error));
    Loaded->Magazine = 30;
    Loaded->Reserve = 1;
    Loaded->SearchedMask = 3;
    TestFalse(TEXT("Ammunition cannot exceed searched supplies"), Loaded->CanResume(Error));
    Loaded->Magazine = Save->Magazine;
    Loaded->Reserve = Save->Reserve;

    for (ERelayCheckpointState State : {ERelayCheckpointState::Claimed,
        ERelayCheckpointState::Dead, ERelayCheckpointState::Completed})
    {
        Loaded->State = State;
        TestFalse(TEXT("Claimed and terminal checkpoints cannot resume"), Loaded->CanResume(Error));
    }
    Loaded->State = ERelayCheckpointState::Available;
    Loaded->Version = URelayRunSave::CurrentVersion + 1;
    TestFalse(TEXT("Unknown schema is rejected"), Loaded->CanResume(Error));
    Loaded->Version = URelayRunSave::CurrentVersion;
    Loaded->MapPath = TEXT("/Game/OtherMap");
    TestFalse(TEXT("Wrong map is rejected"), Loaded->CanResume(Error));
    Loaded->MapPath = Save->MapPath;
    Loaded->SearchedMask = 1 << URelayRunSave::CaseCount;
    TestFalse(TEXT("Unknown case bit is rejected"), Loaded->CanResume(Error));
    Loaded->SearchedMask = 3;
    Loaded->Water = 3;
    TestFalse(TEXT("Inventory without enough searched cases is rejected"), Loaded->CanResume(Error));
    Loaded->Water = 1;
    Loaded->Hydration = std::numeric_limits<double>::infinity();
    TestFalse(TEXT("Non-finite condition is rejected"), Loaded->CanResume(Error));
    Loaded->Hydration = 65;
    Loaded->Infected.Pop();
    TestFalse(TEXT("Missing infected record is rejected"), Loaded->CanResume(Error));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRelayCheckpointStoreTest, "DayZ2Offline.Relay.CheckpointStore",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRelayCheckpointStoreTest::RunTest(const FString& Parameters)
{
    const FGuid RunId = FGuid::NewGuid();
    const FGuid OtherRunId = FGuid::NewGuid();
    const FString Slot = FRelayCheckpointStore::SlotForRun(RunId);
    const FString OtherSlot = FRelayCheckpointStore::SlotForRun(OtherRunId);
    const FString DecoySlot = OtherSlot + TEXT("_other");
    if (!TestFalse(TEXT("Temporary slot does not already exist"),
        UGameplayStatics::DoesSaveGameExist(Slot, 0)) ||
        !TestFalse(TEXT("Second temporary slot does not already exist"),
        UGameplayStatics::DoesSaveGameExist(OtherSlot, 0)) ||
        !TestFalse(TEXT("Decoy slot does not already exist"),
        UGameplayStatics::DoesSaveGameExist(DecoySlot, 0)))
        return false;
    ON_SCOPE_EXIT {
        UGameplayStatics::DeleteGameInSlot(Slot, 0);
        UGameplayStatics::DeleteGameInSlot(OtherSlot, 0);
        UGameplayStatics::DeleteGameInSlot(DecoySlot, 0);
    };

    URelayRunSave* Save = NewObject<URelayRunSave>();
    Save->RunId = RunId;
    Save->Infected.SetNum(URelayRunSave::InfectedCount);
    FString Error;
    TestNull(TEXT("Unsafe slot names are rejected"), FRelayCheckpointStore::Inspect(TEXT("..\\other"), Error));
    TestEqual(TEXT("Unsafe slot is rejected before loading"), Error, FString(TEXT("Invalid checkpoint slot")));
    if (!TestTrue(TEXT("First save succeeds"), FRelayCheckpointStore::SaveAndExit(Slot, *Save, Error)))
        return false;
    URelayRunSave* Other = NewObject<URelayRunSave>();
    Other->RunId = OtherRunId;
    Other->Infected.SetNum(URelayRunSave::InfectedCount);
    if (!TestTrue(TEXT("A separate run can save independently"),
        FRelayCheckpointStore::SaveAndExit(OtherSlot, *Other, Error)) ||
        !TestTrue(TEXT("A similarly named unrelated slot can exist"),
        UGameplayStatics::SaveGameToSlot(Other, DecoySlot, 0)))
        return false;
    TArray<FString> Slots;
    TestTrue(TEXT("Saved runs can be listed"), FRelayCheckpointStore::List(Slots, Error));
    TestTrue(TEXT("Listing contains first run"), Slots.Contains(Slot));
    TestTrue(TEXT("Listing contains second run"), Slots.Contains(OtherSlot));
    TestFalse(TEXT("Listing excludes unrelated slot"), Slots.Contains(DecoySlot));
    TestFalse(TEXT("Available checkpoint cannot be overwritten"),
        FRelayCheckpointStore::SaveAndExit(Slot, *Save, Error));

    FPlatformProcess::FSemaphore* Semaphore =
        FPlatformProcess::NewInterprocessSynchObject(TEXT("DayZ2OfflineCheckpointV1"), true, 1);
    if (!TestNotNull(TEXT("Checkpoint lock exists"), Semaphore)) return false;
    const bool Locked = Semaphore->TryLock(0);
    if (TestTrue(TEXT("Checkpoint lock can be held"), Locked))
    {
        TestNull(TEXT("Busy checkpoint cannot be inspected"), FRelayCheckpointStore::Inspect(Slot, Error));
        Semaphore->Unlock();
    }
    FPlatformProcess::DeleteInterprocessSynchObject(Semaphore);

    URelayRunSave* Preview = FRelayCheckpointStore::Inspect(Slot, Error);
    if (!TestNotNull(TEXT("Available checkpoint can be inspected"), Preview)) return false;
    TestNull(TEXT("A changed checkpoint cannot be claimed"),
        FRelayCheckpointStore::Claim(Slot, FGuid::NewGuid(), Preview->Sequence, Error));
    URelayRunSave* Claimed = FRelayCheckpointStore::Claim(Slot, Preview->RunId, Preview->Sequence, Error);
    if (!TestNotNull(TEXT("Checkpoint can be claimed once"), Claimed)) return false;
    TestNotNull(TEXT("Claiming one run leaves the other available"),
        FRelayCheckpointStore::Inspect(OtherSlot, Error));
    TestEqual(TEXT("Claim is persisted"), Claimed->State, ERelayCheckpointState::Claimed);
    TestNull(TEXT("Claimed checkpoint cannot be replayed"),
        FRelayCheckpointStore::Claim(Slot, Claimed->RunId, Claimed->Sequence, Error));
    Save->RunId = FGuid::NewGuid();
    Save->Sequence = 2;
    TestFalse(TEXT("Another run cannot replace a claimed checkpoint"),
        FRelayCheckpointStore::SaveAndExit(Slot, *Save, Error));
    Save->RunId = Claimed->RunId;
    if (!TestTrue(TEXT("Same run can save its next checkpoint"),
        FRelayCheckpointStore::SaveAndExit(Slot, *Save, Error)))
        return false;
    Claimed = FRelayCheckpointStore::Claim(Slot, Save->RunId, Save->Sequence, Error);
    if (!TestNotNull(TEXT("Next checkpoint can be claimed"), Claimed)) return false;
    TestFalse(TEXT("Wrong run cannot record a death"),
        FRelayCheckpointStore::Finish(Slot, FGuid::NewGuid(), 2, ERelayCheckpointState::Dead, Error));
    TestTrue(TEXT("Owned death can be recorded"),
        FRelayCheckpointStore::Finish(Slot, Save->RunId, 2, ERelayCheckpointState::Dead, Error));
    TestNull(TEXT("Dead run cannot resume"), FRelayCheckpointStore::Claim(Slot, Save->RunId, Save->Sequence, Error));
    TestFalse(TEXT("Terminal checkpoint cannot be overwritten"),
        FRelayCheckpointStore::SaveAndExit(Slot, *Save, Error));

    TestTrue(TEXT("Owned checkpoint can be discarded"), FRelayCheckpointStore::Discard(Slot, Error));
    TestFalse(TEXT("Discard removes the owned checkpoint"), UGameplayStatics::DoesSaveGameExist(Slot, 0));
    URelayRunSave* Unsupported = NewObject<URelayRunSave>();
    Unsupported->Version = URelayRunSave::CurrentVersion + 1;
    if (!TestTrue(TEXT("Unsupported save can be written to test slot"),
        UGameplayStatics::SaveGameToSlot(Unsupported, Slot, 0)))
        return false;
    TestFalse(TEXT("Unsupported save cannot be overwritten"),
        FRelayCheckpointStore::SaveAndExit(Slot, *Save, Error));
    TestFalse(TEXT("Unsupported save cannot be discarded"),
        FRelayCheckpointStore::Discard(Slot, Error));
    URelayRunSave* LoadedUnsupported = Cast<URelayRunSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
    if (TestNotNull(TEXT("Unsupported save remains readable"), LoadedUnsupported))
        TestEqual(TEXT("Unsupported save remains intact"), LoadedUnsupported->Version, Unsupported->Version);
    return true;
}

#endif
