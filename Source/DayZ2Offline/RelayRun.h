#pragma once

#include "CoreMinimal.h"
#include "RelayFootsteps.h"
#include "Subsystems/WorldSubsystem.h"
#include "RelayRun.generated.h"

class ACharacter;
class AHUD;
class AStaticMeshActor;
class UCameraComponent;
class UCanvas;
class UInputMappingContext;
class UAnimSequence;
class UStaticMeshComponent;
class USoundBase;
class USoundAttenuation;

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
    enum class EResult : uint8 { Menu, Playing, Paused, Lost, Saved };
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
        double NextIdleVoice = 0;
        bool HasResumeLocation = false;
        FVector ResumeLocation = FVector::ZeroVector;
        FRotator ResumeRotation = FRotator::ZeroRotator;
    };
    TArray<FInfected> Horde;
    UPROPERTY() TObjectPtr<APlayerController> Controller;
    UPROPERTY() TObjectPtr<ACharacter> Player;
    UPROPERTY() TObjectPtr<UInputMappingContext> Controls;
    UPROPERTY() TObjectPtr<UInputMappingContext> WeaponControls;
    UPROPERTY() TObjectPtr<USkeletalMesh> BodyMesh;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Clips;
    UPROPERTY() TObjectPtr<USoundBase> Shot;
    UPROPERTY() TObjectPtr<USoundBase> Bite;
    UPROPERTY() TObjectPtr<USoundBase> Snarl;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> InfectedMoans;
    UPROPERTY() TObjectPtr<USoundAttenuation> InfectedVoiceAttenuation;
    UPROPERTY() TObjectPtr<USoundBase> Salvage;
    UPROPERTY() TObjectPtr<USoundBase> Impact;
    UPROPERTY() TObjectPtr<USoundBase> Footstep;
    UPROPERTY() TObjectPtr<UCameraComponent> RifleCamera;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> WorldRifle;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ViewRifle;
    UPROPERTY() TObjectPtr<UClass> OriginalAnimationClass;
    TWeakObjectPtr<AHUD> PrototypeHUD;
    TWeakObjectPtr<AStaticMeshActor> CoastHouse;

    EResult Result = EResult::Playing;
    FRelayFootsteps Footsteps;
    int Health = 100;
    int Water = 0;
    int Dressings = 0;
    int Food = 0;
    int LastMagazine = 0;
    float RifleKick = 0;
    int Nearby = INDEX_NONE;
    TSet<int> Searched;
    FString Message;
    double MessageUntil = 0;
    double HurtUntil = 0;
    double HitUntil = 0;
    double NextSense = 0;
    FGuid RunId;
    FString ActiveSlot;
    TArray<FString> SavedSlots;
    int32 SelectedSlot = 0;
    FString SaveSelectionStatus;
    int64 SaveSequence = 0;
    double WeatherOffset = 0;
    FString MenuStatus;
    bool ConfirmDiscard = false;
    bool SavePadReady = false;
    bool SquallActive = false;
    bool OriginalHUDVisible = false;
    bool ShowPrototypeHUD = false;
    bool FridgeSearched = false;
    bool NearbyFridge = false;

    void Start();
    void SetupRiflePresentation();
    void UpdateRiflePresentation(float DeltaTime = 0);
    void Spawn(FInfected& Enemy);
    void Think(FInfected& Enemy, double Now, bool Squall);
    void Animate(FInfected& Enemy, EPose Pose);
    void PlayInfectedVoice(FVector Location, float Volume, const TCHAR* Reason);
    void Fire();
    void Search();
    bool CanSearchFridge() const;
    void Drink();
    void Bandage();
    void Eat();
    void SaveAndExit();
    void Resume();
    void DiscardCheckpoint();
    void RefreshSavedSlots();
    void SelectPreviousSave();
    void SelectNextSave();
    void DescribeSelectedSave();
    void SetMenuInput(bool Enabled);
    void MenuClick();
    void Restart();
    void Quit();
    void TogglePrototypeHUD();
    void Finish();
    void Notify(const FString& Text);
    void Draw(AHUD* HUD, UCanvas* Canvas);
};
