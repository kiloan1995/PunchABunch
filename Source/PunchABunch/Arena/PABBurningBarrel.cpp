// Copyright Punch A Bunch.
#include "Arena/PABBurningBarrel.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/PABGameMode.h"
#include "Core/PABPlayerState.h"
#include "Core/PABTuning.h"
#include "EngineUtils.h"
#include "FX/PABAudio.h"
#include "FX/PABBurstActor.h"
#include "FX/PABParticles.h"
#include "FX/PABVisuals.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "Player/PABRider.h"

namespace
{
	const FLinearColor WoodColor(0.75f, 0.22f, 0.08f);
	const FLinearColor BandColor(0.18f, 0.16f, 0.2f);
	const FLinearColor FireColor(1.f, 0.45f, 0.05f);
	const int32 RingBeads = 28;
	/** Barrel body: engine cylinder (100 x 100) scaled to ~115 wide, 130 tall. */
	const FVector BodyScale(1.15f, 1.15f, 1.3f);
	const float HalfHeight = 65.f;
	/** Below this Z the barrel has fallen off the island. */
	const float LostZ = -1500.f;
}

APABBurningBarrel::APABBurningBarrel()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	PABVisuals::SetupPart(Body, EPABShape::Cylinder, FVector::ZeroVector, FRotator::ZeroRotator, BodyScale);
	Body->SetCollisionProfileName(TEXT("PhysicsActor"));
	Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Body->SetSimulatePhysics(true);
	Body->SetMassOverrideInKg(NAME_None, 45.f, true);
	Body->SetLinearDamping(0.35f);
	Body->SetAngularDamping(0.8f);
	Body->SetCastShadow(true);
	Body->SetNotifyRigidBodyCollision(false);
	RootComponent = Body;

	VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
	VisualRoot->SetupAttachment(Body);
	VisualRoot->SetUsingAbsoluteScale(true);

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Body);
	Trigger->SetUsingAbsoluteScale(true);
	Trigger->InitSphereRadius(110.f);
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);

	WarningRing = CreateDefaultSubobject<USceneComponent>(TEXT("WarningRing"));
	WarningRing->SetupAttachment(Body);
	WarningRing->SetUsingAbsoluteLocation(true);
	WarningRing->SetUsingAbsoluteRotation(true);
	WarningRing->SetUsingAbsoluteScale(true);
}

void APABBurningBarrel::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APABBurningBarrel, BurnEndTime);
	DOREPLIFETIME(APABBurningBarrel, BurnDuration);
	DOREPLIFETIME(APABBurningBarrel, bGone);
}

float APABBurningBarrel::ServerNow() const
{
	const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	return GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

void APABBurningBarrel::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		PABVisuals::ClearGenerated(this);
		BuildVisuals();
	}
}

void APABBurningBarrel::BeginPlay()
{
	Super::BeginPlay();
	PABVisuals::ClearGenerated(this);
	BuildVisuals();
	HomeTransform = GetActorTransform();
	// Stand upright on the floor regardless of how it was placed.
	FVector Home = HomeTransform.GetLocation();
	Home.Z = HalfHeight + 2.f;
	HomeTransform = FTransform(FRotator(0.f, HomeTransform.Rotator().Yaw, 0.f), Home);
	if (!HasAuthority())
	{
		// Clients follow the server's replicated physics state.
		Body->SetSimulatePhysics(false);
	}
	else
	{
		SetActorTransform(HomeTransform, false, nullptr, ETeleportType::ResetPhysics);
	}
	OnRep_State();
}

void APABBurningBarrel::BuildVisuals()
{
	BodyMat = PABVisuals::MakeToon(this, WoodColor);
	Body->SetMaterial(0, BodyMat);
	UMaterialInterface* Band = PABVisuals::MakeToon(this, BandColor);

	// Chubby rounded barrel: bulging belly, metal bands and a lid (parts roll with the body).
	PABVisuals::AddPart(this, VisualRoot, EPABShape::Sphere, FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.25f, 1.25f, 1.35f), BodyMat);
	for (const float Z : { -43.f, 43.f })
	{
		PABVisuals::AddPart(this, VisualRoot, EPABShape::Cylinder, FVector(0, 0, Z), FRotator::ZeroRotator, FVector(1.22f, 1.22f, 0.1f), Band);
	}
	PABVisuals::AddPart(this, VisualRoot, EPABShape::Cylinder, FVector(0, 0, 66), FRotator::ZeroRotator, FVector(0.95f, 0.95f, 0.06f), Band);
	PABVisuals::AddPart(this, VisualRoot, EPABShape::Cylinder, FVector(0, 0, -66), FRotator::ZeroRotator, FVector(0.95f, 0.95f, 0.06f), Band);
	UMaterialInterface* Rune = PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.75f, 0.2f), 3.f);
	PABVisuals::AddPart(this, VisualRoot, EPABShape::Cone, FVector(0, 63, 5), FRotator::ZeroRotator, FVector(0.22f, 0.06f, 0.32f), Rune);
	PABVisuals::AddPart(this, VisualRoot, EPABShape::Cone, FVector(0, -63, 5), FRotator::ZeroRotator, FVector(0.22f, 0.06f, 0.32f), Rune);

	// Blast-radius ring (only visible while burning).
	RingMat = PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.15f, 0.05f), 6.f);
	const float Radius = UPABTuning::Get()->BarrelBlastRadius;
	for (int32 i = 0; i < RingBeads; ++i)
	{
		const float A = 2.f * PI * i / RingBeads;
		PABVisuals::AddPart(this, WarningRing, EPABShape::Sphere, FVector(FMath::Cos(A) * Radius, FMath::Sin(A) * Radius, 0.f), FRotator::ZeroRotator, FVector(0.2f, 0.2f, 0.08f), RingMat);
	}
	WarningRing->SetWorldLocationAndRotation(FVector(GetActorLocation().X, GetActorLocation().Y, 8.f), FRotator::ZeroRotator);
	WarningRing->SetVisibility(false, true);

	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		auto MakeFire = [this](const FLinearColor& Color, float Strength, FVector Vel, float Spread, float Life, float Rate, float Size, float EndScale)
		{
			UPABParticles* P = NewObject<UPABParticles>(this);
			P->ComponentTags.Add(PABVisuals::GeneratedTag);
			P->Color = Color;
			P->GlowStrength = Strength;
			P->Velocity = Vel;
			P->VelocitySpread = Spread;
			P->Extent = FVector(38, 38, 6);
			P->Lifetime = Life;
			P->SpawnRate = Rate;
			P->MaxParticles = 60;
			P->Size = Size;
			P->EndSizeScale = EndScale;
			P->bEmitting = false;
			P->bWorldSpace = true; // flames rise straight up even while the barrel rolls
			P->SetupAttachment(Body);
			P->SetUsingAbsoluteRotation(true);
			P->SetUsingAbsoluteScale(true);
			P->SetRelativeLocation(FVector(0, 0, 55));
			P->RegisterComponent();
			return P;
		};
		Flames = MakeFire(FireColor, 14.f, FVector(0, 0, 220), 45.f, 0.6f, 45.f, 34.f, 0.f);
		Embers = MakeFire(FLinearColor(1.f, 0.85f, 0.25f), 8.f, FVector(0, 0, 320), 120.f, 1.2f, 14.f, 8.f, 0.2f);

		FireLight = NewObject<UPointLightComponent>(this);
		FireLight->ComponentTags.Add(PABVisuals::GeneratedTag);
		FireLight->SetIntensityUnits(ELightUnits::Candelas);
		FireLight->SetIntensity(0.f);
		FireLight->SetLightColor(FireColor);
		FireLight->SetAttenuationRadius(UPABTuning::Get()->BarrelShoveRadius);
		FireLight->SetCastShadows(false);
		FireLight->SetupAttachment(Body);
		FireLight->SetUsingAbsoluteRotation(true);
		FireLight->SetUsingAbsoluteScale(true);
		FireLight->SetRelativeLocation(FVector(0, 0, 100));
		FireLight->RegisterComponent();
	}
}

// ------------------------------------------------------------------------------------- Gameplay

void APABBurningBarrel::Shove(const FVector& VelocityChange, const FVector& AtLocation)
{
	if (!HasAuthority() || bGone || !Body->IsSimulatingPhysics())
	{
		return;
	}
	if (AtLocation.IsZero())
	{
		Body->AddImpulse(VelocityChange, NAME_None, true);
	}
	else
	{
		// Off-center hits make it tip over and spin.
		Body->AddImpulseAtLocation(VelocityChange * Body->GetMass(), AtLocation);
	}
}

void APABBurningBarrel::Ignite(APABPlayerState* By, float FuseOverride)
{
	if (!HasAuthority() || !CanIgnite())
	{
		return;
	}
	const UPABTuning* T = UPABTuning::Get();
	Igniter = By;
	BurnDuration = FuseOverride >= 0.f ? FuseOverride : FMath::FRandRange(T->BarrelFuseMin, FMath::Max(T->BarrelFuseMin, T->BarrelFuseMax));
	BurnEndTime = ServerNow() + BurnDuration;
	OnRep_State();
	MulticastIgnite();
}

void APABBurningBarrel::MulticastIgnite_Implementation()
{
	PABAudio::Play(this, EPABSfx::Ignite);
	APABBurstActor::Spawn(GetWorld(), GetActorLocation() + FVector(0, 0, 40), { FireColor, FLinearColor(1.f, 0.85f, 0.2f) }, 10, 300.f, 20.f, 0.5f, 200.f);
}

void APABBurningBarrel::Vanish()
{
	const UPABTuning* T = UPABTuning::Get();
	bGone = true;
	BurnEndTime = 0.f;
	RespawnAt = T->BarrelRespawnTime > 0.f ? GetWorld()->GetTimeSeconds() + T->BarrelRespawnTime : 0.f;
	Body->SetSimulatePhysics(false);
	OnRep_State();
}

void APABBurningBarrel::Explode()
{
	if (!HasAuthority() || bGone)
	{
		return;
	}
	const UPABTuning* T = UPABTuning::Get();
	const FVector Center = GetActorLocation();
	APABPlayerState* LitBy = Igniter.Get();
	Vanish();
	MulticastExplode();
	UE_LOG(LogTemp, Log, TEXT("PAB Barrel %s exploded"), *GetName());

	APABGameMode* GM = GetWorld()->GetAuthGameMode<APABGameMode>();
	TArray<APABRider*> Riders;
	for (TActorIterator<APABRider> It(GetWorld()); It; ++It)
	{
		Riders.Add(*It);
	}
	for (APABRider* Rider : Riders)
	{
		if (!Rider || Rider->IsDead())
		{
			continue;
		}
		const float Dist = FVector::Dist2D(Rider->GetActorLocation(), Center);
		if (Dist <= T->BarrelBlastRadius + 45.f)
		{
			// Whoever shoved the victim in gets credit first, otherwise the wizard who lit the barrel.
			APABPlayerState* Killer = Rider->GetRecentAttacker();
			if (!Killer && LitBy != Rider->GetPABPlayerState())
			{
				Killer = LitBy;
			}
			if (GM)
			{
				GM->KillRider(Rider, Killer, EPABDeathCause::Barrel);
			}
		}
		else if (Dist <= T->BarrelShoveRadius)
		{
			const float Falloff = 1.f - (Dist - T->BarrelBlastRadius) / FMath::Max(1.f, T->BarrelShoveRadius - T->BarrelBlastRadius);
			FVector Dir = Rider->GetActorLocation() - Center;
			Dir.Z = 0.f;
			Rider->ApplyKnockback(Dir.GetSafeNormal() * T->BarrelShoveImpulse * FMath::Clamp(Falloff, 0.25f, 1.f), nullptr);
			Rider->MulticastHitFlash();
		}
	}

	// Nearby barrels get thrown and lit: chain reaction.
	for (TActorIterator<APABBurningBarrel> It(GetWorld()); It; ++It)
	{
		APABBurningBarrel* Other = *It;
		if (Other == this || !Other->IsActive())
		{
			continue;
		}
		FVector Dir = Other->GetActorLocation() - Center;
		const float Dist = Dir.Size2D();
		if (Dist <= T->BarrelShoveRadius)
		{
			Dir.Z = 0.f;
			Other->Shove(Dir.GetSafeNormal() * 1100.f + FVector(0, 0, 450.f));
			Other->Ignite(LitBy, T->BarrelChainFuse);
		}
	}
}

void APABBurningBarrel::MulticastExplode_Implementation()
{
	FlashTime = 0.f;
	PABAudio::Play(this, EPABSfx::Explosion, 1.f, 0.05f);
	const FVector Loc = GetActorLocation();
	APABBurstActor::Spawn(GetWorld(), Loc, { FireColor, FLinearColor(1.f, 0.85f, 0.2f), FLinearColor(1.f, 0.2f, 0.05f) }, 26, 1100.f, 46.f, 0.8f, -200.f);
	APABBurstActor::Spawn(GetWorld(), Loc + FVector(0, 0, 60), { FLinearColor(0.25f, 0.2f, 0.3f), FLinearColor(0.5f, 0.3f, 0.6f) }, 14, 450.f, 60.f, 1.4f, 150.f);
	const float Radius = UPABTuning::Get()->BarrelBlastRadius;
	for (int32 i = 0; i < 12; ++i)
	{
		const float A = 2.f * PI * i / 12;
		APABBurstActor::Spawn(GetWorld(), FVector(Loc.X + FMath::Cos(A) * Radius, Loc.Y + FMath::Sin(A) * Radius, 30.f), { FLinearColor(1.f, 0.5f, 0.1f) }, 4, 200.f, 26.f, 0.5f, 300.f);
	}
}

void APABBurningBarrel::ResetBarrel()
{
	if (!HasAuthority())
	{
		return;
	}
	bGone = false;
	BurnEndTime = 0.f;
	BurnDuration = 0.f;
	RespawnAt = 0.f;
	Igniter.Reset();
	TouchCooldowns.Reset();
	Body->SetSimulatePhysics(false);
	SetActorTransform(HomeTransform, false, nullptr, ETeleportType::ResetPhysics);
	Body->SetSimulatePhysics(true);
	Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
	Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	OnRep_State();
}

void APABBurningBarrel::OnRep_State()
{
	const bool bBurning = IsBurning();
	VisualRoot->SetVisibility(!bGone, true);
	Body->SetVisibility(!bGone, false);
	WarningRing->SetVisibility(bBurning, true);
	Body->SetCollisionEnabled(bGone ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	Trigger->SetCollisionEnabled(bGone ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
	if (Flames) { Flames->bEmitting = bBurning; }
	if (Embers) { Embers->bEmitting = bBurning; }
	if (!bBurning && BodyMat)
	{
		PABVisuals::SetColor(BodyMat, WoodColor, 0.f);
	}
	if (!bBurning && !bGone && FireLight)
	{
		FireLight->SetIntensity(0.f);
	}
}

void APABBurningBarrel::ServerTickTouches()
{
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
		Until = Now + 0.25f;
		// Riders brushing past nudge it along and light it.
		FVector Push = Rider->GetVelocity();
		Push.Z = 0.f;
		if (Push.Size() > 50.f)
		{
			Shove(Push * 0.35f, GetActorLocation() + FVector(0, 0, 30.f));
		}
		if (CanIgnite())
		{
			Ignite(Rider->GetPABPlayerState());
		}
	}
}

void APABBurningBarrel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Time = GetWorld()->GetTimeSeconds();

	if (HasAuthority())
	{
		if (!bGone)
		{
			ServerTickTouches();
			if (GetActorLocation().Z < LostZ)
			{
				// Rolled off the island: gone without a bang.
				UE_LOG(LogTemp, Log, TEXT("PAB Barrel %s fell off"), *GetName());
				Vanish();
			}
			else if (IsBurning() && ServerNow() >= BurnEndTime)
			{
				Explode();
			}
		}
		else if (RespawnAt > 0.f && Time >= RespawnAt)
		{
			ResetBarrel();
			UE_LOG(LogTemp, Log, TEXT("PAB Barrel %s is back"), *GetName());
			APABBurstActor::Spawn(GetWorld(), GetActorLocation(), { FLinearColor(0.9f, 0.8f, 1.f) }, 10, 250.f, 18.f, 0.6f, 0.f);
		}
	}

	// The ring stays flat on the floor under the barrel, wherever it rolls.
	const FVector Loc = GetActorLocation();
	WarningRing->SetWorldLocation(FVector(Loc.X, Loc.Y, 8.f));

	FlashTime += DeltaSeconds;
	if (FireLight && bGone)
	{
		FireLight->SetIntensity(FlashTime < 0.5f ? 6000.f * (1.f - FlashTime / 0.5f) : 0.f);
	}

	if (!IsBurning())
	{
		VisualRoot->SetRelativeScale3D(FVector(1.f));
		return;
	}

	// 0 at ignition -> 1 right before the blast: everything gets more frantic.
	const float Left = FMath::Max(0.f, BurnEndTime - ServerNow());
	const float Urgency = BurnDuration > 0.f ? FMath::Clamp(1.f - Left / BurnDuration, 0.f, 1.f) : 1.f;
	const float PulseRate = FMath::Lerp(3.f, 18.f, Urgency * Urgency);
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Time * PulseRate);

	const float Swell = 1.f + 0.05f * Urgency + 0.04f * Urgency * Pulse;
	VisualRoot->SetRelativeScale3D(FVector(Swell, Swell, 1.f + 0.03f * Urgency));
	if (BodyMat)
	{
		PABVisuals::SetColor(BodyMat, FMath::Lerp(WoodColor, FLinearColor(1.f, 0.35f, 0.05f), Urgency), Urgency * (0.5f + 2.5f * Pulse));
	}
	if (RingMat)
	{
		PABVisuals::SetColor(RingMat, FLinearColor(1.f, 0.15f, 0.05f), 2.f + 10.f * Pulse * (0.4f + Urgency));
	}
	WarningRing->SetWorldRotation(FRotator(0.f, Time * 25.f, 0.f));
	if (FireLight)
	{
		FireLight->SetIntensity((60.f + 140.f * Urgency) * (0.8f + 0.2f * FMath::Sin(Time * 17.f)));
	}
	if (Flames)
	{
		Flames->SetIntensity(1.f + Urgency);
	}

	// Crackle, faster as it gets closer to the blast.
	SizzleTimer -= DeltaSeconds;
	if (SizzleTimer <= 0.f)
	{
		SizzleTimer = FMath::Lerp(1.1f, 0.25f, Urgency);
		PABAudio::Play(this, EPABSfx::Sizzle, 0.5f + 0.5f * Urgency, 0.15f);
	}
}
