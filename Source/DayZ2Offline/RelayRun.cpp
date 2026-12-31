#include "RelayRun.h"
#include "RelayCheckpointStore.h"
#include "RelayRunSave.h"
#include "AIController.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NavigationSystem.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"
#include "WorldPartition/WorldPartitionSubsystem.h"

namespace
{
const FVector Station(11880, 2445, 920);
const FVector CoastHousePosition(14400, 4000, 930);
// These local bounds match the refrigerator in make_coast_house.py.
const FVector FridgeTarget = CoastHousePosition + FVector(-300, -245, 115);
const FBox FridgeBounds(CoastHousePosition + FVector(-340, -282, 12),
    CoastHousePosition + FVector(-261, -208, 208));
const FVector Cases[] = {
    {30700,1680,1360}, {50950,135,1621}, {64700,-3300,2156},
    {92700,2020,3302}, {106000,2790,3448}
};
constexpr int CaseCount = UE_ARRAY_COUNT(Cases);
static_assert(CaseCount == URelayRunSave::CaseCount, "Checkpoint case count must match the world");
struct FMenuLayout
{
    float Scale, Left, Width, FirstRow, RowHeight, RowSpacing;

    FMenuLayout(float WidthPixels, float HeightPixels)
    {
        Scale = FMath::Min(WidthPixels / 1280.f, HeightPixels / 720.f);
        Width = 480 * Scale;
        Left = WidthPixels * .5f - Width * .5f;
        FirstRow = HeightPixels * .5f - 6 * Scale;
        RowHeight = 32 * Scale;
        RowSpacing = 42 * Scale;
    }

    int32 Hit(float X, float Y) const
    {
        if (X < Left || X > Left + Width) return INDEX_NONE;
        for (int32 Row = 0; Row < 4; ++Row)
            if (Y >= FirstRow + Row * RowSpacing &&
                Y <= FirstRow + Row * RowSpacing + RowHeight) return Row;
        return INDEX_NONE;
    }

    int32 HitSaveSelector(float X, float Y) const
    {
        const float Top = FirstRow - 30 * Scale;
        if (Y < Top || Y > Top + 24 * Scale) return 0;
        if (X >= Left && X <= Left + 66 * Scale) return -1;
        if (X >= Left + Width - 66 * Scale && X <= Left + Width) return 1;
        return 0;
    }
};

struct FConditions
{
    UObject* Object;
    FNumericProperty *Hydration, *Fatigue, *Nutrition, *Wetness, *Stamina, *SquallStart;
    FStrProperty *HydrationCause, *FatigueCause, *NutritionCause;
    FBoolProperty *Exhausted, *WantsSprint, *Sprinting;

    explicit FConditions(UObject* InObject) : Object(InObject)
    {
        UClass* Class = Object ? Object->GetClass() : nullptr;
        auto Number = [Class](const TCHAR* Name) { return Class ? FindFProperty<FNumericProperty>(Class, Name) : nullptr; };
        auto String = [Class](const TCHAR* Name) { return Class ? FindFProperty<FStrProperty>(Class, Name) : nullptr; };
        auto Bool = [Class](const TCHAR* Name) { return Class ? FindFProperty<FBoolProperty>(Class, Name) : nullptr; };
        Hydration = Number(TEXT("Hydration")); Fatigue = Number(TEXT("Fatigue"));
        Nutrition = Number(TEXT("Nutrition")); Wetness = Number(TEXT("Wetness"));
        Stamina = Number(TEXT("Stamina")); SquallStart = Number(TEXT("SquallStartDelay"));
        HydrationCause = String(TEXT("HydrationCause")); FatigueCause = String(TEXT("FatigueCause"));
        NutritionCause = String(TEXT("NutritionCause")); Exhausted = Bool(TEXT("SprintExhausted"));
        WantsSprint = Bool(TEXT("WantsToSprint")); Sprinting = Bool(TEXT("IsSprinting"));
    }

    bool Valid() const
    {
        return Object && Hydration && Hydration->IsFloatingPoint() && Fatigue && Fatigue->IsFloatingPoint() &&
            Nutrition && Nutrition->IsFloatingPoint() && Wetness && Wetness->IsFloatingPoint() &&
            Stamina && Stamina->IsFloatingPoint() && SquallStart && SquallStart->IsFloatingPoint() &&
            HydrationCause && FatigueCause && NutritionCause && Exhausted && WantsSprint && Sprinting;
    }

    double Get(FNumericProperty* Property) const
    {
        return Property->GetFloatingPointPropertyValue(Property->ContainerPtrToValuePtr<void>(Object));
    }

    void Set(FNumericProperty* Property, double Value) const
    {
        Property->SetFloatingPointPropertyValue(Property->ContainerPtrToValuePtr<void>(Object), Value);
    }
};

// The existing weapon graph remains the sole authority for firing and reloading.
int32& Ammo(ACharacter* Pawn, FName Field)
{
    return *FindFProperty<FIntProperty>(Pawn->GetClass(), Field)->ContainerPtrToValuePtr<int32>(Pawn);
}

UObject* SurvivalState(ACharacter* Pawn)
{
    const auto* Field = FindFProperty<FObjectProperty>(Pawn->GetClass(), "SurvivalConditions");
    return Field ? Field->GetObjectPropertyValue_InContainer(Pawn) : nullptr;
}

bool IsSprinting(ACharacter* Pawn)
{
    const UObject* State = SurvivalState(Pawn);
    const auto* Sprint = State ? FindFProperty<FBoolProperty>(State->GetClass(), "IsSprinting") : nullptr;
    return Sprint && Sprint->GetPropertyValue_InContainer(State);
}

bool Clear(UWorld* World, AActor* From, AActor* To, FVector Start, FVector End)
{
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(From);
    Query.AddIgnoredActor(To);
    return !World->LineTraceTestByChannel(Start, End, ECC_Visibility, Query);
}
}

bool URelayRun::ShouldCreateSubsystem(UObject* Outer) const
{
    const UWorld* World = Cast<UWorld>(Outer);
    return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

TStatId URelayRun::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(URelayRun, STATGROUP_Tickables);
}

void URelayRun::Start()
{
    Controller = CastChecked<APlayerController>(Player->GetController());
    RunId = FGuid::NewGuid();
    ActiveSlot = FRelayCheckpointStore::SlotForRun(RunId);
    SaveSequence = 0;
    WeatherOffset = 0;
    auto* Weather = NewObject<UPostProcessComponent>(Player, TEXT("BreakwaterWeather"));
    Weather->bUnbound = true;
    Weather->BlendWeight = 0;
    Weather->Settings.bOverride_ColorSaturation = true;
    Weather->Settings.ColorSaturation = FVector4(1, 1, 1, .7);
    Weather->Settings.bOverride_AutoExposureBias = true;
    Weather->Settings.AutoExposureBias = -.45f;
    Weather->RegisterComponent();
    // Keep the crosshair clear of the survivor without moving the first-person camera.
    if (auto* Boom = Player->FindComponentByClass<USpringArmComponent>())
        Boom->SocketOffset.Y = 68;
    SetupRiflePresentation();
    Ammo(Player, "MagazineSize") = URelayRunSave::MagazineCapacity;
    LastMagazine = Ammo(Player, "AmmoInMagazine") = 8;
    Ammo(Player, "ReserveAmmo") = 4;
    Controls = NewObject<UInputMappingContext>(this);
    auto* Input = NewObject<UEnhancedInputComponent>(Controller);
    Input->RegisterComponent();
    Controller->PushInputComponent(Input);
    auto Bind = [&](FKey Key, FKey Pad, void (URelayRun::*Handler)()) {
        auto* Action = NewObject<UInputAction>(Controls);
        Action->bTriggerWhenPaused = Handler == &URelayRun::Restart || Handler == &URelayRun::Quit ||
            Handler == &URelayRun::Resume || Handler == &URelayRun::DiscardCheckpoint ||
            Handler == &URelayRun::MenuClick || Handler == &URelayRun::SelectPreviousSave ||
            Handler == &URelayRun::SelectNextSave;
        Action->bConsumeInput = Handler != &URelayRun::Quit && Handler != &URelayRun::Resume &&
            Handler != &URelayRun::DiscardCheckpoint && Handler != &URelayRun::MenuClick &&
            Handler != &URelayRun::SelectPreviousSave && Handler != &URelayRun::SelectNextSave;
        Controls->MapKey(Action, Key);
        if (Pad.IsValid()) Controls->MapKey(Action, Pad);
        Input->BindAction(Action, ETriggerEvent::Started, this, Handler);
    };
    Bind(EKeys::F, EKeys::Gamepad_FaceButton_Top, &URelayRun::Search);
    Bind(EKeys::One, EKeys::Gamepad_LeftShoulder, &URelayRun::Drink);
    Bind(EKeys::Two, EKeys::Gamepad_RightShoulder, &URelayRun::Bandage);
    Bind(EKeys::Three, EKeys::Gamepad_Special_Left, &URelayRun::Eat);
    Bind(EKeys::Enter, EKeys::Gamepad_Special_Right, &URelayRun::Restart);
    Bind(EKeys::Escape, EKeys::Gamepad_FaceButton_Right, &URelayRun::Quit);
    Bind(EKeys::F5, FKey(), &URelayRun::SaveAndExit);
    Bind(EKeys::C, EKeys::Gamepad_FaceButton_Left, &URelayRun::Resume);
    Bind(EKeys::Delete, EKeys::Gamepad_Special_Left, &URelayRun::DiscardCheckpoint);
    Bind(EKeys::LeftMouseButton, FKey(), &URelayRun::MenuClick);
    Bind(EKeys::Q, EKeys::Gamepad_DPad_Left, &URelayRun::SelectPreviousSave);
    Bind(EKeys::E, EKeys::Gamepad_DPad_Right, &URelayRun::SelectNextSave);
    Bind(EKeys::F9, FKey(), &URelayRun::TogglePrototypeHUD);
    Controller->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->AddMappingContext(Controls, 5);
    WeaponControls = NewObject<UInputMappingContext>(this);
    if (UInputAction* FireAction = LoadObject<UInputAction>(nullptr,
        TEXT("/Game/ThirdPerson/Input/Actions/IA_Fire.IA_Fire")))
    {
        WeaponControls->MapKey(FireAction, EKeys::LeftMouseButton);
        WeaponControls->MapKey(FireAction, EKeys::Gamepad_RightTrigger);
    }
    if (UInputAction* ReloadAction = LoadObject<UInputAction>(nullptr,
        TEXT("/Game/ThirdPerson/Input/Actions/IA_Reload.IA_Reload")))
    {
        WeaponControls->MapKey(ReloadAction, EKeys::R);
        WeaponControls->MapKey(ReloadAction, EKeys::Gamepad_FaceButton_Left);
    }
    AHUD::OnHUDPostRender.AddUObject(this, &URelayRun::Draw);

    BodyMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    for (FString Path : {TEXT("Unarmed/MM_Idle"), TEXT("Unarmed/Jog/MF_Unarmed_Jog_Fwd"),
                         TEXT("Unarmed/Attack/MM_Attack_01"), TEXT("Death/MM_Death_Front_01")})
    {
        Clips.Add(LoadObject<UAnimSequence>(nullptr, *(TEXT("/Game/Characters/Mannequins/Anims/") + Path + TEXT(".") + FPaths::GetCleanFilename(Path))));
    }
    auto Sound = [](FString Name) {
        return LoadObject<USoundBase>(nullptr, *(TEXT("/Game/ThirdPerson/Survival/Audio/SW_") + Name + TEXT(".SW_") + Name));
    };
    Shot = Sound("RifleShot01");
    if (!Shot) Shot = Sound("Shot");
    Bite = Sound("Bite");
    Snarl = Sound("Snarl");
    for (const TCHAR* Name : {TEXT("Infected_Moan01"), TEXT("Infected_Moan02"), TEXT("Infected_Moan03")})
        if (USoundBase* Moan = Sound(Name)) InfectedMoans.Add(Moan);
    InfectedVoiceAttenuation = NewObject<USoundAttenuation>(this);
    InfectedVoiceAttenuation->Attenuation.bAttenuate = true;
    InfectedVoiceAttenuation->Attenuation.bSpatialize = true;
    InfectedVoiceAttenuation->Attenuation.AttenuationShapeExtents = FVector(300, 0, 0);
    InfectedVoiceAttenuation->Attenuation.FalloffDistance = 2700;
    Salvage = Sound("Salvage");
    Impact = Sound("Impact");
    Footstep = Sound("Footstep_Gravel");
    if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/ThirdPerson/Survival/Props/WheelieBin/SM_WheelieBin.SM_WheelieBin")))
    {
        if (AStaticMeshActor* Bin = GetWorld()->SpawnActor<AStaticMeshActor>(
            FVector(11800, 3200, 819), FRotator::ZeroRotator))
        {
            Bin->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
            Bin->GetStaticMeshComponent()->SetStaticMesh(Mesh);
        }
    }
    if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/ThirdPerson/Survival/Props/CoastHouse/SM_CoastHouse.SM_CoastHouse")))
    {
        if (AStaticMeshActor* House = GetWorld()->SpawnActor<AStaticMeshActor>(
            CoastHousePosition, FRotator::ZeroRotator))
        {
            House->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
            House->GetStaticMeshComponent()->SetStaticMesh(Mesh);
            UPointLightComponent* Light = NewObject<UPointLightComponent>(House, TEXT("InteriorLight"));
            Light->SetupAttachment(House->GetStaticMeshComponent());
            Light->SetRelativeLocation(FVector(0, 0, 265));
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetIntensityUnits(ELightUnits::Lumens);
            // Temporary level-exposure calibration, not a power simulation.
            Light->SetIntensity(20);
            Light->SetAttenuationRadius(600);
            Light->bUseTemperature = true;
            Light->Temperature = 3000;
            Light->SourceRadius = 8;
            Light->RegisterComponent();
            CoastHouse = House;
        }
    }
    for (FVector2D Home : TArray<FVector2D>{{23700,3100},{31500,1450},{44900,1650},{51500,1200},
        {65100,-3750},{79000,-3000},{92600,1380},{99400,2200},{105000,1750},{106000,3800}})
    {
        Horde.Add(FInfected{Home});
    }
    Notify(TEXT("Scavenge, stay hydrated and avoid infected."));
    const AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
    if (!GameMode || !UGameplayStatics::HasOption(GameMode->OptionsString, TEXT("RelayRestart")))
    {
        Result = EResult::Menu;
        RefreshSavedSlots();
        SetMenuInput(true);
        UGameplayStatics::SetGamePaused(this, true);
    }
    else
        SetMenuInput(false);
    UE_LOG(LogTemp, Display, TEXT("Relay: started at %s"), *Player->GetActorLocation().ToString());
}

void URelayRun::SetupRiflePresentation()
{
    USkeletalMeshComponent* Body = Player->GetMesh();
    UCameraComponent* Camera = FindObjectFast<UCameraComponent>(Player, TEXT("FirstPersonCamera"));
    UClass* Anim = LoadClass<UAnimInstance>(nullptr,
        TEXT("/Game/ThirdPerson/Survival/Weapons/AKM/ABP_AKM.ABP_AKM_C"));
    UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/ThirdPerson/Survival/Weapons/AKM/SM_AKM.SM_AKM"));
    if (!Body || !Body->GetAnimInstance() || !Camera || !Anim || !Mesh ||
        !Body->DoesSocketExist(TEXT("HandGrip_R")))
    {
        UE_LOG(LogTemp, Warning, TEXT("Relay: rifle presentation unavailable"));
        return;
    }

    OriginalAnimationClass = Body->GetAnimInstance()->GetClass();
    WorldRifle = NewObject<UStaticMeshComponent>(Player, TEXT("CoastRifle"));
    WorldRifle->SetStaticMesh(Mesh);
    WorldRifle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WorldRifle->SetupAttachment(Body, TEXT("HandGrip_R"));
    WorldRifle->SetRelativeRotation(FRotator(-8.99, 78.54, 18.17));
    WorldRifle->RegisterComponent();

    RifleCamera = Camera;
    ViewRifle = NewObject<UStaticMeshComponent>(Player, TEXT("CoastRifleView"));
    ViewRifle->SetStaticMesh(Mesh);
    ViewRifle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ViewRifle->SetOnlyOwnerSee(true);
    ViewRifle->SetupAttachment(Camera);
    ViewRifle->SetRelativeLocation(FVector(42, 24, -20));
    ViewRifle->RegisterComponent();

    Body->SetAnimInstanceClass(Anim);
    UpdateRiflePresentation();
    UE_LOG(LogTemp, Display, TEXT("Relay: rifle presentation ready"));
}

void URelayRun::UpdateRiflePresentation(float DeltaTime)
{
    if (!IsValid(RifleCamera) || !IsValid(WorldRifle) || !IsValid(ViewRifle)) return;
    const bool FirstPerson = RifleCamera->IsActive();
    if (WorldRifle->bOwnerNoSee != FirstPerson) WorldRifle->SetOwnerNoSee(FirstPerson);
    if (ViewRifle->IsVisible() != FirstPerson) ViewRifle->SetVisibility(FirstPerson);
    if (Result == EResult::Playing && RifleKick > 0 && DeltaTime > 0)
    {
        RifleKick = FMath::FInterpTo(RifleKick, 0, DeltaTime, 14);
        if (RifleKick < .001f) RifleKick = 0;
        ViewRifle->SetRelativeLocation(FVector(42 - 4 * RifleKick, 24, -20 - RifleKick));
        ViewRifle->SetRelativeRotation(FRotator(3 * RifleKick, 0, 0));
    }
}

void URelayRun::Deinitialize()
{
    AHUD::OnHUDPostRender.RemoveAll(this);
    if (PrototypeHUD.IsValid())
        PrototypeHUD->bShowHUD = OriginalHUDVisible;
    if (IsValid(Player) && OriginalAnimationClass && Player->GetMesh())
        Player->GetMesh()->SetAnimInstanceClass(OriginalAnimationClass);
    if (IsValid(WorldRifle)) WorldRifle->DestroyComponent();
    if (IsValid(ViewRifle)) ViewRifle->DestroyComponent();
    if (Controls && IsValid(Controller) && Controller->GetLocalPlayer())
    {
        if (auto* Keys = Controller->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            Keys->RemoveMappingContext(Controls);
            if (WeaponControls) Keys->RemoveMappingContext(WeaponControls);
        }
    }
    Super::Deinitialize();
}

void URelayRun::Tick(float DeltaTime)
{
    if (!Player)
    {
        if (!GetWorld()->GetMapName().EndsWith(TEXT("Lvl_SurvivalCoast"))) return;
        auto* Pawn = UGameplayStatics::GetPlayerCharacter(this, 0);
        if (!Pawn || !Pawn->IsLocallyControlled() || !Pawn->GetClass()->GetName().Contains(TEXT("BreakwaterSurvivor"))
            || !FindFProperty<FIntProperty>(Pawn->GetClass(), "AmmoInMagazine")
            || !FindFProperty<FIntProperty>(Pawn->GetClass(), "ReserveAmmo")
            || !FindFProperty<FIntProperty>(Pawn->GetClass(), "MagazineSize")) return;
        Player = Pawn;
        Start();
    }
    UpdateRiflePresentation(DeltaTime);
    if (Result != EResult::Playing || !IsValid(Player)) return;
    if (!Controller->IsInputKeyDown(EKeys::Gamepad_Special_Right))
        SavePadReady = true;
    else if (SavePadReady && Controller->GetInputKeyTimeDown(EKeys::Gamepad_Special_Right) >= 1.5f)
    {
        SavePadReady = false;
        SaveAndExit();
        if (Result != EResult::Playing) return;
    }
    const double Now = GetWorld()->GetTimeSeconds();
    const int Magazine = Ammo(Player, "AmmoInMagazine");
    if (Magazine < LastMagazine) Fire();
    LastMagazine = Magazine;
    const auto* Movement = Player->GetCharacterMovement();
    const bool Moving = Player->GetVelocity().SizeSquared2D() > FMath::Square(30.) &&
        Movement->GetCurrentAcceleration().SizeSquared2D() > 1;
    const bool Crouched = Player->IsCrouched();
    const bool Sprinting = IsSprinting(Player);
    if (Footsteps.Step(Now, Movement->IsMovingOnGround(), Moving, Crouched, Sprinting) && Footstep)
    {
        UGameplayStatics::PlaySound2D(this, Footstep, Crouched ? .35f : Sprinting ? .8f : .6f,
            FMath::FRandRange(.96f, 1.04f));
        UE_LOG(LogTemp, Verbose, TEXT("Relay: footstep (%s)"),
            Crouched ? TEXT("crouch") : Sprinting ? TEXT("sprint") : TEXT("walk"));
    }
    if (Now < NextSense) return;
    NextSense = Now + .1;
    SquallActive = false;
    if (auto* Weather = FindObjectFast<UPostProcessComponent>(Player, TEXT("BreakwaterWeather")))
    {
        const UObject* State = SurvivalState(Player);
        const auto* Remaining = State ? FindFProperty<FNumericProperty>(State->GetClass(), "SquallRemaining") : nullptr;
        const auto* Duration = State ? FindFProperty<FNumericProperty>(State->GetClass(), "SquallDuration") : nullptr;
        float Weight = 0;
        if (Remaining && Remaining->IsFloatingPoint() && Duration && Duration->IsFloatingPoint())
        {
            const double Left = Remaining->GetFloatingPointPropertyValue(Remaining->ContainerPtrToValuePtr<void>(State));
            const double Total = Duration->GetFloatingPointPropertyValue(Duration->ContainerPtrToValuePtr<void>(State));
            if (FMath::IsFinite(Left) && FMath::IsFinite(Total) && Left > 0 && Total > 0)
            {
                SquallActive = true;
                const double Fade = FMath::Min(8., Total * .5);
                if (Fade > 0)
                    Weight = FMath::Clamp(FMath::Min((Total - Left) / Fade, Left / Fade), 0., 1.);
            }
        }
        Weather->BlendWeight = Weight;
    }
    const FVector Here = Player->GetActorLocation();
    Nearby = INDEX_NONE;
    for (int i = 0; i < CaseCount; ++i)
    {
        if (!Searched.Contains(i) && FVector::Dist(Here, Cases[i]) < 250)
        {
            FHitResult Hit;
            if (GetWorld()->LineTraceSingleByChannel(Hit, Player->GetPawnViewLocation(), Cases[i], ECC_Visibility,
                FCollisionQueryParams(NAME_None, false, Player)) && Hit.GetActor() &&
                Hit.GetActor()->ActorHasTag(*FString::Printf(TEXT("RelayCache%d"), i))) Nearby = i;
        }
    }
    NearbyFridge = CanSearchFridge();
    for (auto& Enemy : Horde)
    {
        if (!Enemy.Health) continue;
        // Do not leave characters simulating on unloaded World Partition terrain.
        if (Enemy.Body.IsValid() && FVector::Dist2D(Here, Enemy.Body->GetActorLocation()) > 16500)
        {
            Enemy.HasResumeLocation = true;
            Enemy.ResumeLocation = Enemy.Body->GetActorLocation();
            Enemy.ResumeRotation = Enemy.Body->GetActorRotation();
            Enemy.Body->Destroy();
            Enemy.Body.Reset();
        }
        const FVector2D SpawnPoint = Enemy.HasResumeLocation ? FVector2D(Enemy.ResumeLocation) : Enemy.Home;
        if (!Enemy.Body.IsValid() && FVector2D::Distance(SpawnPoint, FVector2D(Here)) < 13000) Spawn(Enemy);
        if (Enemy.Body.IsValid()) Think(Enemy, Now, SquallActive);
        if (!Health) return;
    }
}

void URelayRun::Spawn(FInfected& Enemy)
{
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation Floor;
    const FVector Origin = Enemy.HasResumeLocation ? Enemy.ResumeLocation : FVector(Enemy.Home, 2300);
    if (!Nav || !Nav->ProjectPointToNavigation(Origin, Floor, FVector(350,350,3000))) return;
    const FRotator Rotation = Enemy.HasResumeLocation ? Enemy.ResumeRotation : FRotator(0,180,0);
    auto* Body = GetWorld()->SpawnActor<ACharacter>(Floor.Location + FVector(0,0,100), Rotation);
    if (!Body) return;
    Enemy.Body = Body;
    Enemy.ImpactAt = Enemy.NextMove = 0;
    Enemy.NextIdleVoice = GetWorld()->GetTimeSeconds() + FMath::FRandRange(5.f, 15.f);
    Enemy.HasResumeLocation = false;
    Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    Body->GetCharacterMovement()->MaxWalkSpeed = 435;
    Body->GetCharacterMovement()->bOrientRotationToMovement = true;
    Body->bUseControllerRotationYaw = false;
    Body->GetMesh()->SetSkeletalMeshAsset(BodyMesh);
    Body->GetMesh()->SetVectorParameterValueOnMaterials("Paint Tint", FVector(.38,.045,.018));
    Body->GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-88), FRotator(0,-90,0));
    Body->SpawnDefaultController();
    Animate(Enemy, EPose::Idle);
    UE_LOG(LogTemp, Display, TEXT("Relay: infected at %s"), *Body->GetActorLocation().ToString());
}

void URelayRun::Animate(FInfected& Enemy, EPose Pose)
{
    Enemy.Pose = Pose;
    Enemy.Body->GetMesh()->PlayAnimation(Clips[int(Pose)], Pose == EPose::Idle || Pose == EPose::Chase);
}

void URelayRun::PlayInfectedVoice(FVector Location, float Volume, const TCHAR* Reason)
{
    USoundBase* Voice = InfectedMoans.IsEmpty() ? Snarl : InfectedMoans[FMath::RandHelper(InfectedMoans.Num())];
    if (!Voice) return;
    UGameplayStatics::PlaySoundAtLocation(this, Voice, Location, Volume,
        FMath::FRandRange(.95f, 1.05f), 0.f, InfectedVoiceAttenuation);
    UE_LOG(LogTemp, Verbose, TEXT("Relay: infected voice %s (%s)"), *Voice->GetName(), Reason);
}

void URelayRun::Think(FInfected& Enemy, double Now, bool Squall)
{
    ACharacter* Body = Enemy.Body.Get();
    auto* AI = Cast<AAIController>(Body->GetController());
    if (!AI) return;
    const FVector Here = Body->GetActorLocation();
    const FVector There = Player->GetActorLocation();
    const FVector Offset = There - Here;
    const double Distance = Offset.Size();
    const bool Crouched = Player->IsCrouched();
    const bool Sprinting = IsSprinting(Player);
    const double SightRange = Crouched ? 1800 : 3100;
    const double HearingRange = (Crouched ? 350 : (Sprinting ? 2200 : 1150)) * (Squall ? .7 : 1.);
    const bool Sees = Distance < SightRange && (Distance < 300 ||
        FVector::DotProduct(Body->GetActorForwardVector(), Offset.GetSafeNormal()) > .32) &&
        Clear(GetWorld(), Body, Player, Body->GetPawnViewLocation(), Player->GetPawnViewLocation());
    const auto* Movement = Player->GetCharacterMovement();
    const bool MovingAudibly = Player->GetVelocity().Size2D() > 30 &&
        Movement->GetCurrentAcceleration().SizeSquared2D() > 1 && Movement->IsMovingOnGround();
    const bool Hears = MovingAudibly && Distance < HearingRange &&
        (Distance < HearingRange * .5 ||
         Clear(GetWorld(), Body, Player, Body->GetPawnViewLocation(), Player->GetPawnViewLocation()));
    if (Sees || Hears)
    {
        if (Enemy.AlertUntil < Now)
        {
            PlayInfectedVoice(Here, .8f, TEXT("alert"));
            Enemy.NextIdleVoice = Now + FMath::FRandRange(15.f, 30.f);
            UE_LOG(LogTemp, Display, TEXT("Relay: infected alerted by %s at %.0f m"),
                Sees ? TEXT("sight") : (Crouched ? TEXT("crouch movement") :
                    (Sprinting ? TEXT("running") : TEXT("walking"))), Distance / 100);
        }
        Enemy.AlertUntil = Now + 6;
        Enemy.Target = There;
    }
    if (Now >= Enemy.NextIdleVoice)
    {
        Enemy.NextIdleVoice = Now + FMath::FRandRange(15.f, 30.f);
        if (Enemy.AlertUntil < Now && Enemy.Pose == EPose::Idle && Distance < 3000)
            PlayInfectedVoice(Here, .55f, TEXT("idle"));
    }
    if (Enemy.ImpactAt && Now >= Enemy.ImpactAt)
    {
        Enemy.ImpactAt = 0;
        if (Sees && Distance < 185)
        {
            Health = FMath::Max(0, Health - 25);
            HurtUntil = Now + .45;
            UGameplayStatics::PlaySound2D(this, Bite);
            UE_LOG(LogTemp, Display, TEXT("Relay: health %d"), Health);
            if (!Health) { Finish(); return; }
        }
    }
    if (Enemy.Pose == EPose::Strike && Now < Enemy.NextAttack - .65) return;
    if (Sees && Distance < 150 && Now >= Enemy.NextAttack)
    {
        AI->StopMovement();
        Body->SetActorRotation(FRotator(0,Offset.Rotation().Yaw,0));
        Animate(Enemy, EPose::Strike);
        Enemy.ImpactAt = Now + .32;
        Enemy.NextAttack = Now + 1.55;
    }
    else if (Now < Enemy.AlertUntil && FVector::Dist2D(Here, Enemy.Target) > 95)
    {
        if (Now >= Enemy.NextMove)
        {
            AI->MoveToLocation(Enemy.Target, 45, true, true, true);
            Enemy.NextMove = Now + .35;
        }
        if (Enemy.Pose != EPose::Chase) Animate(Enemy, EPose::Chase);
    }
    else if (Enemy.Pose != EPose::Idle)
    {
        AI->StopMovement();
        Animate(Enemy, EPose::Idle);
    }
}

void URelayRun::Fire()
{
    const double Now = GetWorld()->GetTimeSeconds();
    RifleKick = 1;
    UGameplayStatics::PlaySound2D(this, Shot);
    UE_LOG(LogTemp, Verbose, TEXT("Relay: fired sound %s"), *GetNameSafe(Shot));
    FVector Eye;
    FRotator Aim;
    Controller->GetPlayerViewPoint(Eye, Aim);
    FHitResult Hit;
    GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Aim.Vector()*15000, ECC_Visibility,
        FCollisionQueryParams(NAME_None, false, Player));
    for (auto& Enemy : Horde)
    {
        ACharacter* Body = Enemy.Body.Get();
        if (!Body || !Enemy.Health) continue;
        const double Distance = Body->GetDistanceTo(Player);
        if (Distance < 10000 || Hit.GetActor() == Body)
        {
            if (Enemy.AlertUntil < Now && Distance >= 3100)
                UE_LOG(LogTemp, Display, TEXT("Relay: gunshot heard at %.0f m"), Distance / 100);
            Enemy.Target = Player->GetActorLocation();
            Enemy.AlertUntil = Now + 5 + Distance / 400;
            Enemy.NextMove = 0;
        }
        if (Hit.GetActor() != Body || !Clear(GetWorld(), Player, Body, Player->GetPawnViewLocation(), Hit.ImpactPoint)) continue;
        HitUntil = Now + .25;
        UGameplayStatics::PlaySound2D(this, Impact);
        if (--Enemy.Health == 0)
        {
            Body->GetCharacterMovement()->DisableMovement();
            Body->SetActorEnableCollision(false);
            Animate(Enemy, EPose::Dead);
            Body->SetLifeSpan(8);
            Notify(TEXT("Infected down"));
        }
    }
}

void URelayRun::Notify(const FString& Text)
{
    Message = Text;
    MessageUntil = GetWorld()->GetTimeSeconds() + 4;
    UE_LOG(LogTemp, Display, TEXT("Relay: %s"), *Text);
}

void URelayRun::Search()
{
    if (Result != EResult::Playing) return;
    if (NearbyFridge && CanSearchFridge())
    {
        FridgeSearched = true;
        NearbyFridge = false;
        ++Food;
        Notify(TEXT("Found a ration in the refrigerator"));
        UGameplayStatics::PlaySound2D(this, Salvage);
        return;
    }
    if (Nearby == INDEX_NONE) return;
    Searched.Add(Nearby);
    Ammo(Player, "ReserveAmmo") += 6;
    ++Water;
    ++Dressings;
    ++Food;
    Notify(TEXT("+6 rounds   /   water   /   bandage   /   ration"));
    UGameplayStatics::PlaySound2D(this, Salvage);
    Nearby = INDEX_NONE;
}

bool URelayRun::CanSearchFridge() const
{
    if (FridgeSearched || !CoastHouse.IsValid() || !IsValid(Player) ||
        FVector::DistSquared(Player->GetActorLocation(), FridgeTarget) > FMath::Square(165.))
        return false;
    FHitResult Hit;
    return GetWorld()->LineTraceSingleByChannel(Hit, Player->GetPawnViewLocation(), FridgeTarget,
        ECC_Visibility, FCollisionQueryParams(NAME_None, false, Player)) &&
        Hit.GetActor() == CoastHouse.Get() && FridgeBounds.IsInsideOrOn(Hit.ImpactPoint);
}

void URelayRun::Drink()
{
    if (Result != EResult::Playing || !Water) return;
    UObject* State = SurvivalState(Player);
    if (!State) return;
    auto* Value = FindFProperty<FNumericProperty>(State->GetClass(), "Hydration");
    if (!Value || !Value->IsFloatingPoint()) return;
    void* Address = Value->ContainerPtrToValuePtr<void>(State);
    const double Before = Value->GetFloatingPointPropertyValue(Address);
    if (FMath::RoundToInt(Before) >= 100)
    {
        Notify(TEXT("Hydration is full"));
        return;
    }
    Value->SetFloatingPointPropertyValue(Address, FMath::Min(100., Before + 40));
    if (auto* Cause = FindFProperty<FStrProperty>(State->GetClass(), "HydrationCause"))
        Cause->SetPropertyValue_InContainer(State, TEXT("Drank bottled water"));
    --Water;
    Notify(TEXT("Drank bottled water"));
}

void URelayRun::Bandage()
{
    if (Result != EResult::Playing || !Dressings || Health == 100) return;
    Health = FMath::Min(100, Health + 50);
    --Dressings;
    Notify(TEXT("Wound dressed"));
}

void URelayRun::Eat()
{
    if (Result != EResult::Playing || !Food) return;
    UObject* State = SurvivalState(Player);
    auto* Value = State ? FindFProperty<FNumericProperty>(State->GetClass(), "Nutrition") : nullptr;
    if (!Value || !Value->IsFloatingPoint()) return;
    void* Address = Value->ContainerPtrToValuePtr<void>(State);
    const double Before = Value->GetFloatingPointPropertyValue(Address);
    if (FMath::RoundToInt(Before) >= 100)
    {
        Notify(TEXT("Food energy is full"));
        return;
    }
    Value->SetFloatingPointPropertyValue(Address, FMath::Min(100., Before + 25));
    if (auto* Cause = FindFProperty<FStrProperty>(State->GetClass(), "NutritionCause"))
        Cause->SetPropertyValue_InContainer(State, TEXT("Ate a ration"));
    --Food;
    Notify(TEXT("Ate a ration"));
}

void URelayRun::SaveAndExit()
{
    if (Result != EResult::Playing) return;
    if (FVector::Dist2D(Player->GetActorLocation(), Station) >= 600 ||
        !Player->GetCharacterMovement()->IsMovingOnGround())
    {
        Notify(TEXT("Save at Tide Station while standing on the ground"));
        return;
    }
    if (auto* Partition = GetWorld()->GetSubsystem<UWorldPartitionSubsystem>())
        if (!Partition->IsAllStreamingCompleted())
        {
            Notify(TEXT("Wait for the area to finish loading before saving"));
            return;
        }
    FConditions Conditions(SurvivalState(Player));
    if (!Conditions.Valid() || SaveSequence == MAX_int64)
    {
        Notify(TEXT("Cannot save the current conditions"));
        return;
    }
    URelayRunSave* Save = NewObject<URelayRunSave>();
    Save->RunId = RunId;
    Save->Sequence = SaveSequence + 1;
    Save->PlayerTransform = Player->GetActorTransform();
    Save->ControlRotation = Controller->GetControlRotation();
    Save->Health = Health;
    Save->Magazine = Ammo(Player, "AmmoInMagazine");
    Save->Reserve = Ammo(Player, "ReserveAmmo");
    Save->Water = Water;
    Save->Dressings = Dressings;
    Save->Food = Food;
    for (int32 Index : Searched) Save->SearchedMask |= 1 << Index;
    Save->FridgeSearched = FridgeSearched;
    Save->Hydration = Conditions.Get(Conditions.Hydration);
    Save->Fatigue = Conditions.Get(Conditions.Fatigue);
    Save->Nutrition = Conditions.Get(Conditions.Nutrition);
    Save->Wetness = Conditions.Get(Conditions.Wetness);
    Save->Stamina = Conditions.Get(Conditions.Stamina);
    Save->SprintExhausted = Conditions.Exhausted->GetPropertyValue_InContainer(Conditions.Object);
    Save->HydrationCause = Conditions.HydrationCause->GetPropertyValue_InContainer(Conditions.Object);
    Save->FatigueCause = Conditions.FatigueCause->GetPropertyValue_InContainer(Conditions.Object);
    Save->NutritionCause = Conditions.NutritionCause->GetPropertyValue_InContainer(Conditions.Object);
    const double Now = GetWorld()->GetTimeSeconds();
    Save->WeatherElapsed = Now + WeatherOffset;
    for (const FInfected& Enemy : Horde)
    {
        FRelayInfectedSave Record;
        Record.Health = Enemy.Health;
        if (Enemy.Health > 0 && Enemy.Body.IsValid())
        {
            Record.HasLocation = true;
            Record.Location = Enemy.Body->GetActorLocation();
            Record.Rotation = Enemy.Body->GetActorRotation();
            Record.Target = Enemy.Target;
            Record.AlertSeconds = FMath::Clamp(Enemy.AlertUntil - Now, 0., 60.);
        }
        else if (Enemy.Health > 0 && Enemy.HasResumeLocation)
        {
            Record.HasLocation = true;
            Record.Location = Enemy.ResumeLocation;
            Record.Rotation = Enemy.ResumeRotation;
            Record.Target = Enemy.Target;
            Record.AlertSeconds = FMath::Clamp(Enemy.AlertUntil - Now, 0., 60.);
        }
        Save->Infected.Add(Record);
    }
    FString Error;
    if (!FRelayCheckpointStore::SaveAndExit(ActiveSlot, *Save, Error))
    {
        Notify(FString::Printf(TEXT("Save failed: %s"), *Error));
        return;
    }
    SaveSequence = Save->Sequence;
    Result = EResult::Saved;
    UGameplayStatics::SetGamePaused(this, true);
}

void URelayRun::Resume()
{
    if (Result == EResult::Paused)
    {
        if (!ConfirmDiscard)
        {
            ConfirmDiscard = true;
            MenuStatus = TEXT("Press C / X again to abandon this run");
            return;
        }
        UGameplayStatics::SetGamePaused(this, false);
        UGameplayStatics::OpenLevel(this, "Lvl_SurvivalCoast");
        return;
    }
    if (Result != EResult::Menu) return;
    ConfirmDiscard = false;
    FString Error;
    if (!SavedSlots.IsValidIndex(SelectedSlot))
    {
        MenuStatus = TEXT("No saved run selected");
        return;
    }
    const FString Slot = SavedSlots[SelectedSlot];
    URelayRunSave* Preview = FRelayCheckpointStore::Inspect(Slot, Error);
    if (!Preview)
    {
        MenuStatus = Error;
        return;
    }
    FConditions Conditions(SurvivalState(Player));
    if (!Conditions.Valid() || Horde.Num() != URelayRunSave::InfectedCount ||
        FVector::Dist2D(Preview->PlayerTransform.GetLocation(), Station) >= 600 ||
        FVector::Dist2D(Player->GetActorLocation(), Station) >= 3000)
    {
        MenuStatus = TEXT("Checkpoint cannot be restored at Tide Station");
        return;
    }
    if (auto* Partition = GetWorld()->GetSubsystem<UWorldPartitionSubsystem>())
        if (!Partition->IsAllStreamingCompleted())
        {
            MenuStatus = TEXT("The area is still loading; try again");
            return;
        }
    const FTransform PreviousTransform = Player->GetActorTransform();
    if (!Player->TeleportTo(Preview->PlayerTransform.GetLocation(), Preview->PlayerTransform.Rotator()))
    {
        MenuStatus = TEXT("The saved position is obstructed");
        return;
    }
    URelayRunSave* Save = FRelayCheckpointStore::Claim(Slot, Preview->RunId, Preview->Sequence, Error);
    if (!Save)
    {
        Player->SetActorTransform(PreviousTransform, false, nullptr, ETeleportType::TeleportPhysics);
        MenuStatus = Error;
        return;
    }
    RunId = Save->RunId;
    ActiveSlot = Slot;
    SaveSequence = Save->Sequence;
    Health = Save->Health;
    LastMagazine = Ammo(Player, "AmmoInMagazine") = Save->Magazine;
    Ammo(Player, "ReserveAmmo") = Save->Reserve;
    Water = Save->Water;
    Dressings = Save->Dressings;
    Food = Save->Food;
    FridgeSearched = Save->FridgeSearched;
    Searched.Reset();
    for (int32 Index = 0; Index < CaseCount; ++Index)
        if (Save->SearchedMask & (1 << Index)) Searched.Add(Index);
    Conditions.Set(Conditions.Hydration, Save->Hydration);
    Conditions.Set(Conditions.Fatigue, Save->Fatigue);
    Conditions.Set(Conditions.Nutrition, Save->Nutrition);
    Conditions.Set(Conditions.Wetness, Save->Wetness);
    Conditions.Set(Conditions.Stamina, Save->Stamina);
    Conditions.Exhausted->SetPropertyValue_InContainer(Conditions.Object, Save->SprintExhausted);
    Conditions.WantsSprint->SetPropertyValue_InContainer(Conditions.Object, false);
    Conditions.Sprinting->SetPropertyValue_InContainer(Conditions.Object, false);
    Conditions.HydrationCause->SetPropertyValue_InContainer(Conditions.Object, Save->HydrationCause);
    Conditions.FatigueCause->SetPropertyValue_InContainer(Conditions.Object, Save->FatigueCause);
    Conditions.NutritionCause->SetPropertyValue_InContainer(Conditions.Object, Save->NutritionCause);
    WeatherOffset = Save->WeatherElapsed - GetWorld()->GetTimeSeconds();
    UObject* Defaults = Conditions.Object->GetClass()->GetDefaultObject();
    const double DefaultStart = Conditions.SquallStart->GetFloatingPointPropertyValue(
        Conditions.SquallStart->ContainerPtrToValuePtr<void>(Defaults));
    Conditions.Set(Conditions.SquallStart, DefaultStart - WeatherOffset);
    for (int32 Index = 0; Index < Horde.Num(); ++Index)
    {
        FInfected& Enemy = Horde[Index];
        const FRelayInfectedSave& Record = Save->Infected[Index];
        if (Enemy.Body.IsValid()) Enemy.Body->Destroy();
        Enemy.Body.Reset();
        Enemy.Health = Record.Health;
        Enemy.HasResumeLocation = Record.HasLocation;
        Enemy.ResumeLocation = Record.Location;
        Enemy.ResumeRotation = Record.Rotation;
        Enemy.Target = Record.Target;
        Enemy.Pose = EPose::Idle;
        Enemy.AlertUntil = GetWorld()->GetTimeSeconds() + Record.AlertSeconds;
        Enemy.NextMove = Enemy.NextAttack = Enemy.ImpactAt = 0;
    }
    Controller->SetControlRotation(Save->ControlRotation);
    Player->GetCharacterMovement()->StopMovementImmediately();
    Result = EResult::Playing;
    SetMenuInput(false);
    UGameplayStatics::SetGamePaused(this, false);
    Notify(TEXT("Checkpoint resumed"));
}

void URelayRun::DiscardCheckpoint()
{
    if (Result != EResult::Menu) return;
    if (!SavedSlots.IsValidIndex(SelectedSlot))
    {
        MenuStatus = TEXT("No saved run selected");
        return;
    }
    if (!ConfirmDiscard)
    {
        ConfirmDiscard = true;
        MenuStatus = TEXT("Press DELETE / BACK again to discard the saved run");
        return;
    }
    ConfirmDiscard = false;
    FString Error;
    if (FRelayCheckpointStore::Discard(SavedSlots[SelectedSlot], Error))
    {
        RefreshSavedSlots();
        MenuStatus = TEXT("Saved run discarded");
    }
    else MenuStatus = Error;
}

void URelayRun::RefreshSavedSlots()
{
    FString Error;
    if (!FRelayCheckpointStore::List(SavedSlots, Error))
    {
        SelectedSlot = 0;
        SaveSelectionStatus = Error;
        return;
    }
    SelectedSlot = FMath::Clamp(SelectedSlot, 0, FMath::Max(0, SavedSlots.Num() - 1));
    DescribeSelectedSave();
}

void URelayRun::DescribeSelectedSave()
{
    if (!SavedSlots.IsValidIndex(SelectedSlot))
    {
        SaveSelectionStatus = TEXT("NO SAVED RUNS");
        return;
    }
    FString Error;
    const bool Available = FRelayCheckpointStore::Inspect(SavedSlots[SelectedSlot], Error) != nullptr;
    const FString& Slot = SavedSlots[SelectedSlot];
    const FString Label = Slot == TEXT("BreakwaterRelay_Run_v1") ? TEXT("LEGACY") : Slot.Right(8);
    SaveSelectionStatus = FString::Printf(TEXT("SAVE %d / %d  %s  %s"), SelectedSlot + 1,
        SavedSlots.Num(), *Label, Available ? TEXT("READY") : TEXT("UNAVAILABLE"));
}

void URelayRun::SelectPreviousSave()
{
    if (Result != EResult::Menu || SavedSlots.Num() < 2) return;
    SelectedSlot = (SelectedSlot + SavedSlots.Num() - 1) % SavedSlots.Num();
    ConfirmDiscard = false;
    MenuStatus.Reset();
    DescribeSelectedSave();
}

void URelayRun::SelectNextSave()
{
    if (Result != EResult::Menu || SavedSlots.Num() < 2) return;
    SelectedSlot = (SelectedSlot + 1) % SavedSlots.Num();
    ConfirmDiscard = false;
    MenuStatus.Reset();
    DescribeSelectedSave();
}

void URelayRun::SetMenuInput(bool Enabled)
{
    if (auto* Keys = Controller->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
    {
        if (Enabled) Keys->RemoveMappingContext(WeaponControls);
        else Keys->AddMappingContext(WeaponControls, 4);
    }
    Controller->bShowMouseCursor = Enabled;
    if (Enabled)
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        Controller->SetInputMode(Mode);
    }
    else
    {
        FInputModeGameOnly Mode;
        Controller->SetInputMode(Mode);
    }
}

void URelayRun::MenuClick()
{
    if (Result != EResult::Menu) return;
    float X, Y;
    int32 Width, Height;
    if (!Controller->GetMousePosition(X, Y)) return;
    Controller->GetViewportSize(Width, Height);
    if (Width <= 0 || Height <= 0) return;
    const FMenuLayout Layout(Width, Height);
    const int32 Selector = Layout.HitSaveSelector(X, Y);
    if (Selector < 0) { SelectPreviousSave(); return; }
    if (Selector > 0) { SelectNextSave(); return; }
    switch (Layout.Hit(X, Y))
    {
        case 0: Restart(); break;
        case 1: Resume(); break;
        case 2: DiscardCheckpoint(); break;
        case 3: Quit(); break;
    }
}

void URelayRun::Finish()
{
    if (SaveSequence > 0)
    {
        FString Error;
        if (!FRelayCheckpointStore::Finish(ActiveSlot, RunId, SaveSequence,
            ERelayCheckpointState::Dead, Error))
            UE_LOG(LogTemp, Warning, TEXT("Relay: could not record checkpoint outcome: %s"), *Error);
    }
    Result = EResult::Lost;
    UGameplayStatics::SetGamePaused(this, true);
    UE_LOG(LogTemp, Display, TEXT("Relay: lost"));
}

void URelayRun::Restart()
{
    if (Result == EResult::Menu || Result == EResult::Paused)
    {
        Result = EResult::Playing;
        ConfirmDiscard = false;
        MenuStatus.Reset();
        SavePadReady = false;
        SetMenuInput(false);
        UGameplayStatics::SetGamePaused(this, false);
    }
    else if (Result == EResult::Saved)
        UGameplayStatics::OpenLevel(this, "Lvl_SurvivalCoast");
    else if (Result != EResult::Playing)
        UGameplayStatics::OpenLevel(this, "Lvl_SurvivalCoast", true, TEXT("RelayRestart"));
}

void URelayRun::Quit()
{
    if (Result == EResult::Playing)
    {
        ConfirmDiscard = false;
        MenuStatus.Reset();
        Result = EResult::Paused;
        UGameplayStatics::SetGamePaused(this, true);
    }
    else if (Result == EResult::Paused)
        Restart();
    else if (Result == EResult::Menu || Result == EResult::Saved)
        UKismetSystemLibrary::QuitGame(this, Controller, EQuitPreference::Quit, false);
}

void URelayRun::TogglePrototypeHUD()
{
    if (Result != EResult::Playing || !PrototypeHUD.IsValid()) return;
    ShowPrototypeHUD = !ShowPrototypeHUD;
    PrototypeHUD->bShowHUD = ShowPrototypeHUD;
}

void URelayRun::Draw(AHUD* HUD, UCanvas* Canvas)
{
    if (!IsValid(Player) || HUD != Controller->GetHUD() || !Canvas) return;
    if (PrototypeHUD.Get() != HUD)
    {
        if (PrototypeHUD.IsValid())
            PrototypeHUD->bShowHUD = OriginalHUDVisible;
        PrototypeHUD = HUD;
        OriginalHUDVisible = HUD->bShowHUD;
        ShowPrototypeHUD = false;
        HUD->bShowHUD = false;
    }
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float S = FMath::Min(W/1280.f, H/720.f);
    const double Now = GetWorld()->GetTimeSeconds();
    const FLinearColor Ink(.008f,.019f,.024f,.91f), Gold(1,.62f,.18f), White(.91f,.96f,.92f), Red(1,.17f,.09f);
    auto Text = [&](const FString& Line, float X, float Y, FLinearColor Color, float Size = 1.25f) {
        HUD->DrawText(Line, Color, X, Y, nullptr, Size*S);
    };
    if (Result == EResult::Menu)
    {
        HUD->DrawRect(FLinearColor(.008f,.019f,.024f,1),0,0,W,H);
        const FMenuLayout Layout(W, H);
        const float X = Layout.Left;
        Text(TEXT("OFFLINE SURVIVAL   /   PROTOTYPE"),X,H/2-145*S,Gold);
        Text(TEXT("SURVIVAL"),X,H/2-112*S,White,2.4f);
        Text(TEXT("MAP: BREAKWATER COAST  /  1 AVAILABLE"),X,H/2-60*S,White);
        const float SelectY = Layout.FirstRow - 30*S;
        HUD->DrawRect(FLinearColor(.035f,.09f,.10f,.95f),X,SelectY,Layout.Width,24*S);
        Text(TEXT("< Q / LEFT"),X+6*S,SelectY+4*S,White,.85f);
        Text(SaveSelectionStatus,X+100*S,SelectY+4*S,White,.9f);
        Text(TEXT("E / RIGHT >"),X+Layout.Width-88*S,SelectY+4*S,White,.85f);
        const TCHAR* Labels[] = {
            TEXT("NEW GAME  [ENTER / START]"),
            TEXT("CONTINUE SAVED RUN  [C / X]"),
            TEXT("DISCARD SAVED RUN  [DELETE / BACK]"),
            TEXT("QUIT  [ESC / B]")
        };
        for (int32 Row = 0; Row < UE_ARRAY_COUNT(Labels); ++Row)
        {
            const float Y = Layout.FirstRow + Row * Layout.RowSpacing;
            HUD->DrawRect(FLinearColor(.035f,.09f,.10f,.95f),X,Y,Layout.Width,Layout.RowHeight);
            Text(Labels[Row],X+12*S,Y+7*S,Row == 0 ? Gold : White,1.05f);
        }
        Text(TEXT("Resume consumes the save; a crash loses the run."),X,H/2+168*S,White,1.05f);
        if (!MenuStatus.IsEmpty()) Text(MenuStatus,X,H/2+193*S,Red,1.05f);
        return;
    }
    if (Result == EResult::Saved)
    {
        HUD->DrawRect(Ink,0,0,W,H);
        const float X = W/2-210*S;
        Text(TEXT("CHECKPOINT SAVED"),X,H/2-60*S,Gold,2.4f);
        Text(TEXT("The run can be resumed once from the menu."),X,H/2+5*S,White);
        Text(TEXT("[ENTER / START]   Return to menu"),X,H/2+60*S,White);
        Text(TEXT("[ESC / B]   Quit"),X,H/2+90*S,White);
        return;
    }
    if (Result == EResult::Paused)
    {
        HUD->DrawRect(Ink,0,0,W,H);
        const float X = W/2-210*S;
        Text(TEXT("PAUSED"),X,H/2-75*S,Gold,2.4f);
        Text(TEXT("[ESC / B / ENTER / START]   Resume"),X,H/2-5*S,White);
        Text(TEXT("[C / X]   Abandon run and return to menu"),X,H/2+30*S,White);
        Text(TEXT("Save at Tide Station before leaving."),X,H/2+65*S,White,1.05f);
        if (!MenuStatus.IsEmpty()) Text(MenuStatus,X,H/2+100*S,Red,1.05f);
        return;
    }
    if (Result != EResult::Playing)
    {
        HUD->DrawRect(Ink,0,0,W,H);
        const float X = W/2-210*S;
        Text(TEXT("BREAKWATER   /   TIDE STATION"),X,H/2-95*S,Gold);
        Text(TEXT("YOU DIED"),X,H/2-60*S,Red,2.8f);
        Text(TEXT("Your survival run has ended."),X,H/2+5*S,White);
        Text(TEXT("[ENTER / START]   New run"),X,H/2+70*S,Gold);
        return;
    }
    if (!ShowPrototypeHUD)
    {
        const FConditions Conditions(SurvivalState(Player));
        const float Left = 24*S;
        HUD->DrawRect(Ink,Left,24*S,280*S,198*S);
        HUD->DrawRect(Gold,Left,24*S,4*S,198*S);
        Text(TEXT("CONDITION"),Left+17*S,35*S,Gold);
        if (Conditions.Valid())
        {
            auto Percent = [&](FNumericProperty* Property) {
                const double Value = Conditions.Get(Property);
                return FMath::IsFinite(Value) ? FMath::RoundToInt(FMath::Clamp(Value, 0., 100.)) : 0;
            };
            const int Hydration = Percent(Conditions.Hydration);
            const int Nutrition = Percent(Conditions.Nutrition);
            const int Stamina = Percent(Conditions.Stamina);
            const int Fatigue = Percent(Conditions.Fatigue);
            const int Wetness = Percent(Conditions.Wetness);
            const bool Exhausted = Conditions.Exhausted->GetPropertyValue_InContainer(Conditions.Object);
            Text(FString::Printf(TEXT("Water %d"),Hydration),Left+17*S,64*S,Hydration < 30 ? Red : White,1.1f);
            Text(FString::Printf(TEXT("Food %d"),Nutrition),Left+150*S,64*S,Nutrition < 30 ? Red : White,1.1f);
            Text(FString::Printf(TEXT("Stamina %d"),Stamina),Left+17*S,90*S,Stamina < 20 ? Gold : White,1.1f);
            Text(FString::Printf(TEXT("Fatigue %d"),Fatigue),Left+150*S,90*S,Fatigue >= 70 ? Gold : White,1.1f);
            Text(FString::Printf(TEXT("Wetness %d%s"),Wetness,SquallActive ? TEXT("   /   Squall") : TEXT("")),
                Left+17*S,116*S,White,1.1f);
            Text(TEXT("[SHIFT / L3] Run   /   [F9] Diagnostics"),Left+17*S,141*S,White,.95f);
            if (Exhausted)
                Text(TEXT("Release run to recover"),Left+17*S,165*S,Gold,.95f);
            else if (Hydration < 30 || Nutrition < 30)
                Text(TEXT("Low supplies slow stamina recovery"),Left+17*S,165*S,Gold,.95f);
            if (FVector::Dist2D(Player->GetActorLocation(), Station) < 5000)
                Text(TEXT("[E / UP] Water   /   [T / DOWN] Rest"),Left+17*S,189*S,White,.95f);
        }
        else
            Text(TEXT("Condition unavailable"),Left+17*S,65*S,Red,1.1f);
    }
    const float X = W-360*S;
    HUD->DrawRect(Ink,X,24*S,336*S,226*S);
    HUD->DrawRect(Gold,X,24*S,4*S,226*S);
    Text(TEXT("SURVIVE  /  Breakwater Coast"),X+17*S,35*S,Gold);
    Text(TEXT("Scavenge and avoid infected"),X+17*S,60*S,White);
    Text(FString::Printf(TEXT("HP  %d     Ammo  %d / %d   [R / X]"),Health,LastMagazine,Ammo(Player,"ReserveAmmo")),
        X+17*S,92*S,Health <= 25 ? Red : White);
    Text(FString::Printf(TEXT("[1/LB] Water %d    [2/RB] Bandage %d"),Water,Dressings),X+17*S,119*S,White,1.1f);
    Text(TEXT("Search containers for supplies"),X+17*S,145*S,Gold,1.05f);
    Text(FString::Printf(TEXT("[3 / BACK] Rations %d"),Food),X+17*S,170*S,White,1.05f);
    Text(TEXT("[F5 / HOLD START] Save at Tide Station"),X+17*S,196*S,White,1.05f);
    if (SquallActive) Text(TEXT("Squall muffles footsteps"),X+17*S,220*S,Gold,1.05f);
    if (Now < HurtUntil) HUD->DrawRect(FLinearColor(1,0,0,.18f),0,0,W,H);
    HUD->DrawRect(White,W/2-2,H/2-2,4,4);
    if (Now < HitUntil)
        for (int A : {-1,1}) for (int B : {-1,1})
            HUD->DrawLine(W/2+A*6,H/2+B*6,W/2+A*14,H/2+B*14,Red,3);
    if (NearbyFridge || Nearby != INDEX_NONE || Now < MessageUntil)
    {
        HUD->DrawRect(Ink,W/2-234*S,H*.73,468*S,40*S);
        Text(NearbyFridge ? TEXT("[F / Y]   Search refrigerator") :
            Nearby != INDEX_NONE ? TEXT("[F / Y]   Search and take contents") : Message,
            W/2-216*S,H*.73+9*S,White,1.15f);
    }
}
