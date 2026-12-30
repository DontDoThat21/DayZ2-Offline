#include "RelayRun.h"
#include "AIController.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"

namespace
{
const FVector Station(11880, 2445, 920);
const FVector Cases[] = {
    {30700,1680,1360}, {50950,135,1621}, {64700,-3300,2156},
    {92700,2020,3302}, {106000,2790,3448}
};
constexpr int Relay = UE_ARRAY_COUNT(Cases) - 1;

// The existing weapon graph remains the sole authority for firing and reloading.
int32& Ammo(ACharacter* Pawn, FName Field)
{
    return *FindFProperty<FIntProperty>(Pawn->GetClass(), Field)->ContainerPtrToValuePtr<int32>(Pawn);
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
    // Keep the crosshair clear of the survivor without moving the first-person camera.
    if (auto* Boom = Player->FindComponentByClass<USpringArmComponent>())
        Boom->SocketOffset.Y = 68;
    LastMagazine = Ammo(Player, "AmmoInMagazine") = 8;
    Ammo(Player, "ReserveAmmo") = 4;
    Controls = NewObject<UInputMappingContext>(this);
    auto* Input = NewObject<UEnhancedInputComponent>(Controller);
    Input->RegisterComponent();
    Controller->PushInputComponent(Input);
    auto Bind = [&](FKey Key, FKey Pad, void (URelayRun::*Handler)()) {
        auto* Action = NewObject<UInputAction>(Controls);
        Action->bTriggerWhenPaused = Handler == &URelayRun::Restart;
        Controls->MapKey(Action, Key);
        Controls->MapKey(Action, Pad);
        Input->BindAction(Action, ETriggerEvent::Started, this, Handler);
    };
    Bind(EKeys::F, EKeys::Gamepad_FaceButton_Top, &URelayRun::Search);
    Bind(EKeys::One, EKeys::Gamepad_LeftShoulder, &URelayRun::Drink);
    Bind(EKeys::Two, EKeys::Gamepad_RightShoulder, &URelayRun::Bandage);
    Bind(EKeys::Enter, EKeys::Gamepad_Special_Right, &URelayRun::Restart);
    Controller->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->AddMappingContext(Controls, 5);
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
    Shot = Sound("Shot");
    Bite = Sound("Bite");
    Snarl = Sound("Snarl");
    Salvage = Sound("Salvage");
    Impact = Sound("Impact");
    for (FVector2D Home : TArray<FVector2D>{{23700,3100},{31500,1450},{44900,1650},{51500,1200},
        {65100,-3750},{79000,-3000},{92600,1380},{99400,2200},{105000,1750},{106000,3800}})
    {
        Horde.Add(FInfected{Home});
    }
    Notify(TEXT("Follow the gravel road inland. Gunfire carries 100 m."));
    UE_LOG(LogTemp, Display, TEXT("Relay: started at %s"), *Player->GetActorLocation().ToString());
}

void URelayRun::Deinitialize()
{
    AHUD::OnHUDPostRender.RemoveAll(this);
    if (Controls && IsValid(Controller) && Controller->GetLocalPlayer())
    {
        if (auto* Keys = Controller->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
            Keys->RemoveMappingContext(Controls);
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
            || !FindFProperty<FIntProperty>(Pawn->GetClass(), "ReserveAmmo")) return;
        Player = Pawn;
        Start();
    }
    if (Result != EResult::Playing || !IsValid(Player)) return;
    const double Now = GetWorld()->GetTimeSeconds();
    const int Magazine = Ammo(Player, "AmmoInMagazine");
    if (Magazine < LastMagazine) Fire();
    LastMagazine = Magazine;
    if (Now < NextSense) return;
    NextSense = Now + .1;
    const FVector Here = Player->GetActorLocation();
    Nearby = INDEX_NONE;
    for (int i = 0; i <= Relay; ++i)
    {
        if (!Searched.Contains(i) && FVector::Dist(Here, Cases[i]) < 250)
        {
            FHitResult Hit;
            if (GetWorld()->LineTraceSingleByChannel(Hit, Player->GetPawnViewLocation(), Cases[i], ECC_Visibility,
                FCollisionQueryParams(NAME_None, false, Player)) && Hit.GetActor() &&
                Hit.GetActor()->ActorHasTag(*FString::Printf(TEXT("RelayCache%d"), i))) Nearby = i;
        }
    }
    for (auto& Enemy : Horde)
    {
        if (!Enemy.Health) continue;
        // Do not leave characters simulating on unloaded World Partition terrain.
        if (Enemy.Body.IsValid() && FVector::Dist2D(Here, Enemy.Body->GetActorLocation()) > 16500)
        {
            Enemy.Body->Destroy();
            Enemy.Body.Reset();
        }
        if (!Enemy.Body.IsValid() && FVector2D::Distance(Enemy.Home, FVector2D(Here)) < 13000) Spawn(Enemy);
        if (Enemy.Body.IsValid()) Think(Enemy, Now);
        if (!Health) return;
    }
    if (Searched.Contains(Relay) && FVector::Dist(Here, Station) < 600) Finish(EResult::Won);
}

void URelayRun::Spawn(FInfected& Enemy)
{
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation Floor;
    if (!Nav || !Nav->ProjectPointToNavigation(FVector(Enemy.Home, 2300), Floor, FVector(350,350,3000))) return;
    auto* Body = GetWorld()->SpawnActor<ACharacter>(Floor.Location + FVector(0,0,100), FRotator(0,180,0));
    if (!Body) return;
    Enemy.Body = Body;
    Enemy.AlertUntil = Enemy.ImpactAt = Enemy.NextMove = 0;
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

void URelayRun::Think(FInfected& Enemy, double Now)
{
    ACharacter* Body = Enemy.Body.Get();
    auto* AI = Cast<AAIController>(Body->GetController());
    if (!AI) return;
    const FVector Here = Body->GetActorLocation();
    const FVector There = Player->GetActorLocation();
    const FVector Offset = There - Here;
    const double Distance = Offset.Size();
    const bool Sees = Distance < 3100 && (Distance < 300 ||
        FVector::DotProduct(Body->GetActorForwardVector(), Offset.GetSafeNormal()) > .32) &&
        Clear(GetWorld(), Body, Player, Body->GetPawnViewLocation(), Player->GetPawnViewLocation());
    if (Sees || (Distance < 1150 && Player->GetVelocity().Size2D() > 300))
    {
        if (Enemy.AlertUntil < Now) UGameplayStatics::PlaySoundAtLocation(this, Snarl, Here, .55f);
        Enemy.AlertUntil = Now + 6;
        Enemy.Target = There;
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
            if (!Health) { Finish(EResult::Lost); return; }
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
    UGameplayStatics::PlaySound2D(this, Shot);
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
    if (Result != EResult::Playing || Nearby == INDEX_NONE) return;
    Searched.Add(Nearby);
    Ammo(Player, "ReserveAmmo") += 6;
    ++Water;
    ++Dressings;
    Notify(Nearby == Relay ? TEXT("Radio part recovered   /   Return to Tide Station") :
        TEXT("+6 rounds   /   +1 water   /   +1 bandage"));
    UGameplayStatics::PlaySound2D(this, Salvage);
    Nearby = INDEX_NONE;
}

void URelayRun::Drink()
{
    if (Result != EResult::Playing || !Water) return;
    auto* Field = FindFProperty<FObjectProperty>(Player->GetClass(), "SurvivalConditions");
    UObject* State = Field ? Field->GetObjectPropertyValue_InContainer(Player) : nullptr;
    if (!State) return;
    auto* Value = FindFProperty<FNumericProperty>(State->GetClass(), "Hydration");
    if (!Value || !Value->IsFloatingPoint()) return;
    void* Address = Value->ContainerPtrToValuePtr<void>(State);
    const double Before = Value->GetFloatingPointPropertyValue(Address);
    if (Before >= 100) return;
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

void URelayRun::Finish(EResult Outcome)
{
    Result = Outcome;
    UGameplayStatics::SetGamePaused(this, true);
    UE_LOG(LogTemp, Display, TEXT("Relay: %s"), Outcome == EResult::Won ? TEXT("won") : TEXT("lost"));
}

void URelayRun::Restart()
{
    if (Result != EResult::Playing) UGameplayStatics::OpenLevel(this, "Lvl_SurvivalCoast");
}

void URelayRun::Draw(AHUD* HUD, UCanvas* Canvas)
{
    if (!IsValid(Player) || HUD != Controller->GetHUD() || !Canvas) return;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float S = FMath::Min(W/1280.f, H/720.f);
    const double Now = GetWorld()->GetTimeSeconds();
    const FLinearColor Ink(.008f,.019f,.024f,.91f), Gold(1,.62f,.18f), White(.91f,.96f,.92f), Red(1,.17f,.09f);
    auto Text = [&](const FString& Line, float X, float Y, FLinearColor Color, float Size = 1.25f) {
        HUD->DrawText(Line, Color, X, Y, nullptr, Size*S);
    };
    if (Result != EResult::Playing)
    {
        HUD->DrawRect(Ink,0,0,W,H);
        const float X = W/2-210*S;
        const bool Won = Result == EResult::Won;
        Text(TEXT("BREAKWATER   /   TIDE STATION"),X,H/2-95*S,Gold);
        Text(Won ? TEXT("SIGNAL RESTORED") : TEXT("YOU DIED"),X,H/2-60*S,Won ? White : Red,2.8f);
        Text(Won ? TEXT("Radio part delivered. You made it home.") : TEXT("The station is still silent."),X,H/2+5*S,White);
        Text(TEXT("[ENTER / START]   New run"),X,H/2+70*S,Gold);
        return;
    }
    const FVector Here = Player->GetActorLocation();
    const bool Home = Searched.Contains(Relay);
    const FVector Goal = Home ? Station : Cases[Relay];
    const double Bearing = FRotator::NormalizeAxis((Goal-Here).Rotation().Yaw - Controller->GetControlRotation().Yaw);
    const float X = W-360*S;
    HUD->DrawRect(Ink,X,24*S,336*S,151*S);
    HUD->DrawRect(Gold,X,24*S,4*S,151*S);
    Text(Home ? TEXT("RETURN  /  Tide Station") : TEXT("RECOVER  /  Relay radio part"),X+17*S,35*S,Gold);
    Text(FString::Printf(TEXT("%s   %d m"), FMath::Abs(Bearing)<12 ? TEXT("AHEAD") :
        (Bearing>0 ? TEXT("TURN RIGHT") : TEXT("TURN LEFT")), int(FVector::Dist(Here,Goal)/100)),X+17*S,60*S,White);
    Text(FString::Printf(TEXT("HP  %d     Ammo  %d / %d   [R]"),Health,LastMagazine,Ammo(Player,"ReserveAmmo")),
        X+17*S,92*S,Health <= 25 ? Red : White);
    Text(FString::Printf(TEXT("[1/LB] Water %d    [2/RB] Bandage %d"),Water,Dressings),X+17*S,119*S,White,1.1f);
    Text(Home ? TEXT("Radio part   /   packed") : TEXT("Search orange cases along the road"),X+17*S,145*S,Gold,1.05f);
    if (Now < HurtUntil) HUD->DrawRect(FLinearColor(1,0,0,.18f),0,0,W,H);
    HUD->DrawRect(White,W/2-2,H/2-2,4,4);
    if (Now < HitUntil)
        for (int A : {-1,1}) for (int B : {-1,1})
            HUD->DrawLine(W/2+A*6,H/2+B*6,W/2+A*14,H/2+B*14,Red,3);
    for (int i=0; i<=Relay; ++i)
    {
        if (Searched.Contains(i) || FVector::Dist(Here,Cases[i]) > 4000) continue;
        FVector2D Screen;
        if (Controller->ProjectWorldLocationToScreen(Cases[i]+FVector(0,0,100),Screen,true))
            Text(i==Relay ? TEXT("RADIO") : TEXT("SUPPLY"),Screen.X-25*S,Screen.Y,Gold);
    }
    if (Nearby != INDEX_NONE || Now < MessageUntil)
    {
        HUD->DrawRect(Ink,W/2-234*S,H*.73,468*S,40*S);
        Text(Nearby != INDEX_NONE ? TEXT("[F / Y]   Search and take contents") : Message,W/2-216*S,H*.73+9*S,White,1.15f);
    }
}
