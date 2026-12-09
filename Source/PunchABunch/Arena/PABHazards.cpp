// Copyright Punch A Bunch.
#include "Arena/PABHazards.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/PABGameMode.h"
#include "Core/PABTuning.h"
#include "FX/PABAudio.h"
#include "FX/PABBurstActor.h"
#include "FX/PABParticles.h"
#include "FX/PABVisuals.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/PABRider.h"

// ============================================================================ Base

APABHazardBase::APABHazardBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	Core = CreateDefaultSubobject<USphereComponent>(TEXT("Core"));
	Core->InitSphereRadius(120.f);
	Core->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Core->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Core->SetCanEverAffectNavigation(false);
	RootComponent = Core;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(165.f);
	Trigger->SetupAttachment(Core);
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);
}

void APABHazardBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		PABVisuals::ClearGenerated(this);
		BuildVisuals();
	}
}

void APABHazardBase::BeginPlay()
{
	Super::BeginPlay();
	PABVisuals::ClearGenerated(this);
	BuildVisuals();
	bBuilt = true;
}

FVector APABHazardBase::AwayFrom(const AActor* Other) const
{
	FVector Dir = Other->GetActorLocation() - GetActorLocation();
	Dir.Z = 0.f;
	return Dir.IsNearlyZero() ? Other->GetActorForwardVector() * -1.f : Dir.GetSafeNormal();
}

void APABHazardBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FXTime += DeltaSeconds;
	if (!HasAuthority())
	{
		return;
	}
	TArray<AActor*> Overlapping;
	Trigger->GetOverlappingActors(Overlapping, APABRider::StaticClass());
	const float Now = GetWorld()->GetTimeSeconds();
	for (AActor* A : Overlapping)
	{
		APABRider* Rider = Cast<APABRider>(A);
		if (!Rider || Rider->IsDead())
		{
			continue;
		}
		float& Until = TouchCooldowns.FindOrAdd(Rider);
		if (Now < Until)
		{
			continue;
		}
		Until = Now + GetTouchCooldown();
		OnRiderTouch(Rider);
	}
}

// ============================================================================ Bramble

APABBramble::APABBramble()
{
	Core->SetSphereRadius(140.f);
	Trigger->SetSphereRadius(185.f);
}

void APABBramble::BuildVisuals()
{
	FRandomStream Rng(GetUniqueID() + 3);
	Wobble = NewObject<USceneComponent>(this);
	Wobble->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Wobble->ComponentTags.Add(PABVisuals::GeneratedTag);
	Wobble->SetupAttachment(RootComponent);
	Wobble->RegisterComponent();
	AddInstanceComponent(Wobble);

	UMaterialInterface* Leaf = PABVisuals::MakeToon(this, FLinearColor(0.05f, 0.32f, 0.12f));
	UMaterialInterface* Leaf2 = PABVisuals::MakeToon(this, FLinearColor(0.1f, 0.42f, 0.1f));
	UMaterialInterface* Thorn = PABVisuals::MakeToon(this, FLinearColor(0.95f, 0.85f, 0.6f));
	BerryMat = PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.1f, 0.35f), 4.f);
	// Bush sits on the floor: actor is at hover height, so shift down.
	const FVector Base(0, 0, -130.f);
	for (int32 i = 0; i < 7; ++i)
	{
		const FVector Off = i == 0 ? FVector(0, 0, 90) : FVector(Rng.FRandRange(-70.f, 70.f), Rng.FRandRange(-70.f, 70.f), Rng.FRandRange(50.f, 150.f));
		PABVisuals::AddPart(this, Wobble, EPABShape::Sphere, Base + Off, FRotator::ZeroRotator, FVector(Rng.FRandRange(1.5f, 2.1f)), i % 2 ? Leaf : Leaf2);
	}
	for (int32 i = 0; i < 18; ++i)
	{
		FVector Dir = Rng.GetUnitVector();
		Dir.Z = FMath::Abs(Dir.Z) * 0.6f;
		Dir.Normalize();
		const FVector Loc = Base + FVector(0, 0, 100) + Dir * 140.f;
		// Cone tip is +Z; orient along Dir.
		const FRotator Rot = FRotationMatrix::MakeFromZ(Dir).Rotator();
		PABVisuals::AddPart(this, Wobble, EPABShape::Cone, Loc, Rot, FVector(0.16f, 0.16f, 0.5f), Thorn);
	}
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector Dir = Rng.GetUnitVector() * FVector(1, 1, 0.5f);
		PABVisuals::AddPart(this, Wobble, EPABShape::Sphere, Base + FVector(0, 0, 110) + Dir.GetSafeNormal() * 125.f, FRotator::ZeroRotator, FVector(0.18f), BerryMat);
	}
}

void APABBramble::OnRiderTouch(APABRider* Rider)
{
	const UPABTuning* T = UPABTuning::Get();
	Rider->ApplyKnockback(AwayFrom(Rider) * T->BrambleImpulse, nullptr);
	if (Rider->IsInvulnerable())
	{
		return;
	}
	const int32 Count = Rider->AddThornHit();
	MulticastPrick(Rider->GetActorLocation(), Count);
	Rider->MulticastHitFlash();
	if (Count >= T->BrambleHitsToKill)
	{
		if (APABGameMode* GM = GetWorld()->GetAuthGameMode<APABGameMode>())
		{
			GM->KillRider(Rider, nullptr, EPABDeathCause::Bramble);
		}
	}
}

void APABBramble::MulticastPrick_Implementation(FVector_NetQuantize Where, int32 Count)
{
	FXTime = 0.f;
	PABAudio::Play(this, EPABSfx::Prick, 0.9f, 0.1f);
	APABBurstActor::Spawn(GetWorld(), Where, { FLinearColor(0.4f, 1.f, 0.2f), FLinearColor(1.f, 0.2f, 0.4f) }, 8, 400.f, 14.f, 0.5f, -300.f);
}

void APABBramble::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Wobble)
	{
		const float Shake = FXTime < 0.4f ? FMath::Sin(FXTime * 60.f) * (0.4f - FXTime) * 0.2f : 0.f;
		Wobble->SetRelativeScale3D(FVector(1.f + Shake, 1.f - Shake, 1.f + Shake * 0.5f));
	}
	if (BerryMat)
	{
		const float Anger = FXTime < 1.f ? (1.f - FXTime) : 0.f;
		PABVisuals::SetColor(BerryMat, FLinearColor(1.f, 0.1f, 0.35f), 3.f + 2.f * FMath::Sin(GetWorld()->GetTimeSeconds() * 2.f) + Anger * 25.f);
	}
}

// ============================================================================ Toadstool

APABToadstool::APABToadstool()
{
	Core->SetSphereRadius(110.f);
	Trigger->SetSphereRadius(160.f);
}

void APABToadstool::BuildVisuals()
{
	FRandomStream Rng(GetUniqueID() + 9);
	const FVector Base(0, 0, -130.f);
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Base + FVector(0, 0, 90), FRotator::ZeroRotator, FVector(1.1f, 1.1f, 1.8f), PABVisuals::MakeToon(this, FLinearColor(0.98f, 0.92f, 0.8f)));
	Cap = NewObject<USceneComponent>(this);
	Cap->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Cap->ComponentTags.Add(PABVisuals::GeneratedTag);
	Cap->SetupAttachment(RootComponent);
	Cap->SetRelativeLocation(Base + FVector(0, 0, 200));
	Cap->RegisterComponent();
	AddInstanceComponent(Cap);
	PABVisuals::AddPart(this, Cap, EPABShape::Sphere, FVector::ZeroVector, FRotator::ZeroRotator, FVector(3.2f, 3.2f, 1.6f), PABVisuals::MakeToon(this, FLinearColor(0.95f, 0.08f, 0.1f)));
	UMaterialInterface* Dot = PABVisuals::MakeToon(this, FLinearColor::White, 0.3f);
	for (int32 i = 0; i < 9; ++i)
	{
		const float A = Rng.FRandRange(0.f, 2.f * PI);
		const float R = Rng.FRandRange(0.2f, 0.85f);
		const float X = FMath::Cos(A) * R * 150.f;
		const float Y = FMath::Sin(A) * R * 150.f;
		const float Z = FMath::Sqrt(FMath::Max(0.f, 1.f - R * R)) * 78.f;
		PABVisuals::AddPart(this, Cap, EPABShape::Sphere, FVector(X, Y, Z), FRotator::ZeroRotator, FVector(0.45f, 0.45f, 0.18f), Dot);
	}
}

void APABToadstool::OnRiderTouch(APABRider* Rider)
{
	Rider->ApplyKnockback(AwayFrom(Rider) * UPABTuning::Get()->ToadstoolImpulse, nullptr);
	MulticastBoing();
}

void APABToadstool::MulticastBoing_Implementation()
{
	FXTime = 0.f;
	PABAudio::Play(this, EPABSfx::Boing, 1.f, 0.1f);
}

void APABToadstool::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Cap)
	{
		const float S = FXTime < 0.6f ? FMath::Sin(FXTime * 30.f) * (0.6f - FXTime) * 0.5f : 0.f;
		Cap->SetRelativeScale3D(FVector(1.f + S, 1.f + S, 1.f - S));
	}
}

// ============================================================================ Portal

APABPortal::APABPortal()
{
	Core->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Core->SetSphereRadius(40.f);
	Trigger->SetSphereRadius(115.f);
}

void APABPortal::BuildVisuals()
{
	const FVector Base(0, 0, -128.f);
	DiscMat = PABVisuals::MakeGlow(this, PortalColor, 4.f);
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Base + FVector(0, 0, 4), FRotator::ZeroRotator, FVector(2.6f, 2.6f, 0.05f), DiscMat);
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Base, FRotator::ZeroRotator, FVector(3.0f, 3.0f, 0.06f), PABVisuals::MakeToon(this, FLinearColor(0.15f, 0.1f, 0.2f)));

	Spinner = NewObject<USceneComponent>(this);
	Spinner->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Spinner->ComponentTags.Add(PABVisuals::GeneratedTag);
	Spinner->SetupAttachment(RootComponent);
	Spinner->SetRelativeLocation(Base + FVector(0, 0, 30));
	Spinner->RegisterComponent();
	AddInstanceComponent(Spinner);
	UMaterialInterface* Bead = PABVisuals::MakeGlow(this, PortalColor, 10.f);
	for (int32 i = 0; i < 10; ++i)
	{
		const float A = 2.f * PI * i / 10;
		PABVisuals::AddPart(this, Spinner, EPABShape::Sphere, FVector(FMath::Cos(A) * 140.f, FMath::Sin(A) * 140.f, (i % 2) * 20.f), FRotator::ZeroRotator, FVector(0.22f), Bead);
	}
	// Exit arrow (shows where you'll come out) and a hint of the destination's color.
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cone, Base + FVector(190, 0, 10), FRotator(-90, 0, 0), FVector(0.4f, 0.4f, 0.5f), Bead);
	if (Destination)
	{
		PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Base + FVector(0, 0, 70), FRotator::ZeroRotator, FVector(0.35f), PABVisuals::MakeGlow(this, Destination->PortalColor, 12.f));
	}

	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		UPABParticles* Swirl = NewObject<UPABParticles>(this);
		Swirl->ComponentTags.Add(PABVisuals::GeneratedTag);
		Swirl->Color = PortalColor;
		Swirl->GlowStrength = 10.f;
		Swirl->Velocity = FVector(0, 0, 180);
		Swirl->VelocitySpread = 30.f;
		Swirl->Extent = FVector(110, 110, 5);
		Swirl->Lifetime = 1.f;
		Swirl->SpawnRate = 22.f;
		Swirl->Size = 10.f;
		Swirl->SetupAttachment(RootComponent);
		Swirl->SetRelativeLocation(Base + FVector(0, 0, 10));
		Swirl->RegisterComponent();
	}
}

FVector APABPortal::GetExitLocation() const
{
	return GetActorLocation() + GetActorForwardVector().GetSafeNormal2D() * 200.f;
}

void APABPortal::OnRiderTouch(APABRider* Rider)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Destination || Now < Rider->PortalImmuneUntil)
	{
		return;
	}
	MulticastWhoosh();
	Destination->MulticastWhoosh();
	Rider->PortalTeleport(Destination->GetExitLocation(), Destination->GetActorRotation());
}

void APABPortal::MulticastWhoosh_Implementation()
{
	FXTime = 0.f;
	PABAudio::Play(this, EPABSfx::Portal, 0.6f);
	APABBurstActor::Spawn(GetWorld(), GetActorLocation(), { PortalColor, FLinearColor::White }, 14, 450.f, 16.f, 0.6f, 0.f);
}

void APABPortal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Time = GetWorld()->GetTimeSeconds();
	if (Spinner)
	{
		Spinner->SetRelativeRotation(FRotator(0.f, Time * 90.f, 0.f));
		const float Pop = FXTime < 0.4f ? (0.4f - FXTime) * 1.2f : 0.f;
		Spinner->SetRelativeScale3D(FVector(1.f + Pop));
	}
	if (DiscMat)
	{
		PABVisuals::SetColor(DiscMat, PortalColor, 3.f + 1.5f * FMath::Sin(Time * 3.f) + (FXTime < 0.5f ? 20.f * (0.5f - FXTime) : 0.f));
	}
}
