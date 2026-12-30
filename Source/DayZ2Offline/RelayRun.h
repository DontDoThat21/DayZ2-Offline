#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RelayRun.generated.h"

class ACharacter;
class AHUD;
class UCanvas;
class UInputMappingContext;
class UAnimSequence;
class USoundBase;

UCLASS()
class URelayRun : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual void Deinitialize() override;

private:
    enum class EPose : uint8 { Idle, Chase, Strike, Dead };
    enum class EResult : uint8 { Playing, Lost, Won };
    struct FInfected
    {
        FVector2D Home;
        TWeakObjectPtr<ACharacter> Body;
        FVector Target = FVector::ZeroVector;
        EPose Pose = EPose::Idle;
        int Health = 2;
        double AlertUntil = 0;
        double NextMove = 0;
        double NextAttack = 0;
        double ImpactAt = 0;
    };
    TArray<FInfected> Horde;
    UPROPERTY() TObjectPtr<APlayerController> Controller;
    UPROPERTY() TObjectPtr<ACharacter> Player;
    UPROPERTY() TObjectPtr<UInputMappingContext> Controls;
    UPROPERTY() TObjectPtr<USkeletalMesh> BodyMesh;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Clips;
    UPROPERTY() TObjectPtr<USoundBase> Shot;
    UPROPERTY() TObjectPtr<USoundBase> Bite;
    UPROPERTY() TObjectPtr<USoundBase> Snarl;
    UPROPERTY() TObjectPtr<USoundBase> Salvage;
    UPROPERTY() TObjectPtr<USoundBase> Impact;

    EResult Result = EResult::Playing;
    int Health = 100;
    int Water = 0;
    int Dressings = 0;
    int LastMagazine = 0;
    int Nearby = INDEX_NONE;
    TSet<int> Searched;
    FString Message;
    double MessageUntil = 0;
    double HurtUntil = 0;
    double HitUntil = 0;
    double NextSense = 0;

    void Start();
    void Spawn(FInfected& Enemy);
    void Think(FInfected& Enemy, double Now);
    void Animate(FInfected& Enemy, EPose Pose);
    void Fire();
    void Search();
    void Drink();
    void Bandage();
    void Restart();
    void Finish(EResult Outcome);
    void Notify(const FString& Text);
    void Draw(AHUD* HUD, UCanvas* Canvas);
};
