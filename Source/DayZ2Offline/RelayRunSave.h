#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "RelayRunSave.generated.h"

UENUM()
enum class ERelayCheckpointState : uint8
{
    Available,
    Claimed,
    Dead,
    Completed
};

USTRUCT()
struct FRelayInfectedSave
{
    GENERATED_BODY()

    UPROPERTY(SaveGame) int32 Health = 2;
    UPROPERTY(SaveGame) bool HasLocation = false;
    UPROPERTY(SaveGame) FVector Location = FVector::ZeroVector;
    UPROPERTY(SaveGame) FRotator Rotation = FRotator::ZeroRotator;
    UPROPERTY(SaveGame) FVector Target = FVector::ZeroVector;
    UPROPERTY(SaveGame) double AlertSeconds = 0;
};

UCLASS()
class DAYZ2OFFLINE_API URelayRunSave : public USaveGame
{
    GENERATED_BODY()

public:
    static constexpr int32 CurrentVersion = 1;
    static constexpr int32 InfectedCount = 10;
    static constexpr int32 CaseCount = 5;
    static constexpr int32 MagazineCapacity = 30;

    UPROPERTY(SaveGame) int32 Version = CurrentVersion;
    UPROPERTY(SaveGame) FGuid RunId;
    UPROPERTY(SaveGame) int64 Sequence = 1;
    UPROPERTY(SaveGame) ERelayCheckpointState State = ERelayCheckpointState::Available;
    UPROPERTY(SaveGame) FString MapPath = TEXT("/Game/ThirdPerson/Survival/World/Lvl_SurvivalCoast");
    UPROPERTY(SaveGame) FTransform PlayerTransform = FTransform::Identity;
    UPROPERTY(SaveGame) FRotator ControlRotation = FRotator::ZeroRotator;
    UPROPERTY(SaveGame) int32 Health = 100;
    UPROPERTY(SaveGame) int32 Magazine = 8;
    UPROPERTY(SaveGame) int32 Reserve = 4;
    UPROPERTY(SaveGame) int32 Water = 0;
    UPROPERTY(SaveGame) int32 Dressings = 0;
    UPROPERTY(SaveGame) int32 Food = 0;
    UPROPERTY(SaveGame) int32 SearchedMask = 0;
    UPROPERTY(SaveGame) bool FridgeSearched = false;
    UPROPERTY(SaveGame) double Hydration = 65;
    UPROPERTY(SaveGame) double Fatigue = 41;
    UPROPERTY(SaveGame) double Nutrition = 85;
    UPROPERTY(SaveGame) double Wetness = 0;
    UPROPERTY(SaveGame) double Stamina = 100;
    UPROPERTY(SaveGame) bool SprintExhausted = false;
    UPROPERTY(SaveGame) FString HydrationCause;
    UPROPERTY(SaveGame) FString FatigueCause;
    UPROPERTY(SaveGame) FString NutritionCause;
    UPROPERTY(SaveGame) double WeatherElapsed = 0;
    UPROPERTY(SaveGame) TArray<FRelayInfectedSave> Infected;

    bool Validate(FString& Error) const;
    bool CanResume(FString& Error) const;
};
