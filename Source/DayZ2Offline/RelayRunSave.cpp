#include "RelayRunSave.h"

namespace
{
bool InRange(double Value, double Min, double Max)
{
    return FMath::IsFinite(Value) && Value >= Min && Value <= Max;
}

bool ValidLocation(const FVector& Location)
{
    return !Location.ContainsNaN() &&
        FMath::Abs(Location.X) < HALF_WORLD_MAX &&
        FMath::Abs(Location.Y) < HALF_WORLD_MAX &&
        FMath::Abs(Location.Z) < HALF_WORLD_MAX;
}
}

bool URelayRunSave::Validate(FString& Error) const
{
    auto Reject = [&Error](const TCHAR* Reason) {
        Error = Reason;
        return false;
    };
    Error.Reset();
    if (Version != CurrentVersion) return Reject(TEXT("Unsupported checkpoint version"));
    if (!RunId.IsValid() || Sequence < 1) return Reject(TEXT("Invalid run identity"));
    if (State != ERelayCheckpointState::Available && State != ERelayCheckpointState::Claimed &&
        State != ERelayCheckpointState::Dead && State != ERelayCheckpointState::Completed)
        return Reject(TEXT("Invalid checkpoint state"));
    if (MapPath != TEXT("/Game/ThirdPerson/Survival/World/Lvl_SurvivalCoast"))
        return Reject(TEXT("Invalid checkpoint map"));
    if (!PlayerTransform.IsValid() || !ValidLocation(PlayerTransform.GetLocation()) ||
        !PlayerTransform.GetScale3D().Equals(FVector::OneVector, KINDA_SMALL_NUMBER) ||
        ControlRotation.ContainsNaN())
        return Reject(TEXT("Invalid player transform"));
    if (Health < 1 || Health > 100 || Magazine < 0 || Magazine > MagazineCapacity ||
        Reserve < 0 || Reserve > 34 || Water < 0 || Water > CaseCount ||
        Dressings < 0 || Dressings > CaseCount || Food < 0 || Food > CaseCount + 1 ||
        SearchedMask < 0 || SearchedMask >= (1 << CaseCount))
        return Reject(TEXT("Invalid inventory or objective state"));
    int32 SearchedCount = 0;
    for (int32 Index = 0; Index < CaseCount; ++Index)
        if (SearchedMask & (1 << Index)) ++SearchedCount;
    if (Water > SearchedCount || Dressings > SearchedCount ||
        Food > SearchedCount + (FridgeSearched ? 1 : 0) ||
        Magazine + Reserve > 12 + 6 * SearchedCount)
        return Reject(TEXT("Inventory exceeds searched supplies"));
    if (!InRange(Hydration, 0, 100) || !InRange(Fatigue, 0, 100) ||
        !InRange(Nutrition, 0, 100) || !InRange(Wetness, 0, 100) ||
        !InRange(Stamina, 0, 100) || !InRange(WeatherElapsed, 0, 315360000))
        return Reject(TEXT("Invalid survival condition"));
    if (HydrationCause.Len() > 256 || FatigueCause.Len() > 256 || NutritionCause.Len() > 256)
        return Reject(TEXT("Invalid condition description"));
    if (Infected.Num() != InfectedCount) return Reject(TEXT("Invalid infected count"));
    for (const FRelayInfectedSave& Enemy : Infected)
    {
        if (Enemy.Health < 0 || Enemy.Health > 2 || !ValidLocation(Enemy.Location) ||
            Enemy.Rotation.ContainsNaN() || !ValidLocation(Enemy.Target) ||
            !InRange(Enemy.AlertSeconds, 0, 60) ||
            (!Enemy.HasLocation && Enemy.AlertSeconds > 0) ||
            (Enemy.Health == 0 && Enemy.AlertSeconds > 0))
            return Reject(TEXT("Invalid infected state"));
    }
    return true;
}

bool URelayRunSave::CanResume(FString& Error) const
{
    if (!Validate(Error)) return false;
    if (State != ERelayCheckpointState::Available)
    {
        Error = TEXT("Checkpoint is not available");
        return false;
    }
    return true;
}
