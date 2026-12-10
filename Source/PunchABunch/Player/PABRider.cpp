// Copyright Punch A Bunch.
#include "Player/PABRider.h"

#include "Arena/PABBurningBarrel.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/PABGameMode.h"
#include "Core/PABGameState.h"
#include "Core/PABPlayerState.h"
#include "Core/PABTuning.h"
#include "Engine/World.h"
#include "FX/PABAudio.h"
#include "FX/PABBurstActor.h"
#include "FX/PABParticles.h"
#include "FX/PABVisuals.h"
#include "Gadgets/PABGadgets.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "Player/PABBroomMovementComponent.h"

namespace
{
	const FLinearColor SkinColor(1.0f, 0.72f, 0.55f);
	const FLinearColor WoodColor(0.45f, 0.22f, 0.07f);
	const FLinearColor StrawColor(1.0f, 0.78f, 0.25f);
	const FLinearColor EyeColor(0.02f, 0.02f, 0.05f);
	const FLinearColor PearlColor(0.95f, 0.92f, 1.0f);
}

APABRider::APABRider(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UPABBroomMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	SetReplicates(true);
	SetReplicatingMovement(true);

	GetCapsuleComponent()->InitCapsuleSize(48.f, 62.f);
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	if (GetMesh())
	{
		GetMesh()->SetVisibility(false);
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// --- Camera: angled top-down, fixed world orientation so mouse steering stays readable ---
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->SetRelativeRotation(FRotator(-58.f, -90.f, 0.f));
	CameraBoom->TargetArmLength = 2640.f;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 5.f;
	CameraBoom->bInheritPitch = CameraBoom->bInheritYaw = CameraBoom->bInheritRoll = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->SetFieldOfView(55.f);
	Camera->bOverrideAspectRatioAxisConstraint = true;
	Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV);
	Camera->SetConstraintAspectRatio(false);
	Camera->SetAspectRatio(16.0f / 9.0f);

	// --- Cute rounded wizard built from basic shapes ---
	VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
	VisualRoot->SetupAttachment(RootComponent);

	auto MakePart = [this](const TCHAR* Name, USceneComponent* Parent, EPABShape Shape, FVector Loc, FRotator Rot, FVector Scale)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Parent);
		PABVisuals::SetupPart(C, Shape, Loc, Rot, Scale);
		return C;
	};

	BroomStick = MakePart(TEXT("BroomStick"), VisualRoot, EPABShape::Cylinder, FVector(10, 0, -38), FRotator(90, 0, 0), FVector(0.09f, 0.09f, 1.9f));
	BroomBristles = MakePart(TEXT("BroomBristles"), VisualRoot, EPABShape::Cone, FVector(-100, 0, -38), FRotator(-90, 0, 0), FVector(0.55f, 0.55f, 0.65f));
	Body = MakePart(TEXT("Body"), VisualRoot, EPABShape::Sphere, FVector(-5, 0, -5), FRotator::ZeroRotator, FVector(0.8f, 0.78f, 0.85f));
	Head = MakePart(TEXT("Head"), VisualRoot, EPABShape::Sphere, FVector(5, 0, 50), FRotator::ZeroRotator, FVector(0.56f));
	EyeL = MakePart(TEXT("EyeL"), Head, EPABShape::Sphere, FVector(44, -15, 8), FRotator::ZeroRotator, FVector(0.16f, 0.16f, 0.24f));
	EyeR = MakePart(TEXT("EyeR"), Head, EPABShape::Sphere, FVector(44, 15, 8), FRotator::ZeroRotator, FVector(0.16f, 0.16f, 0.24f));
	HatBrim = MakePart(TEXT("HatBrim"), VisualRoot, EPABShape::Cylinder, FVector(2, 0, 74), FRotator::ZeroRotator, FVector(0.95f, 0.95f, 0.05f));
	HatCone = MakePart(TEXT("HatCone"), VisualRoot, EPABShape::Cone, FVector(-8, 0, 118), FRotator(-14, 0, 0), FVector(0.55f, 0.55f, 0.9f));
	HatStar = MakePart(TEXT("HatStar"), HatCone, EPABShape::Sphere, FVector(0, 0, 52), FRotator::ZeroRotator, FVector(0.3f));

	// Gadget: Lodestone charm (wand + glowing orb)
	GadgetMagnetRoot = CreateDefaultSubobject<USceneComponent>(TEXT("GadgetMagnetRoot"));
	GadgetMagnetRoot->SetupAttachment(VisualRoot);
	GadgetMagnetRoot->SetRelativeLocation(FVector(30, 42, 10));
	MagnetWand = MakePart(TEXT("MagnetWand"), GadgetMagnetRoot, EPABShape::Cylinder, FVector(30, 0, 0), FRotator(90, 0, 0), FVector(0.06f, 0.06f, 0.7f));
	MagnetOrb = MakePart(TEXT("MagnetOrb"), GadgetMagnetRoot, EPABShape::Sphere, FVector(72, 0, 0), FRotator::ZeroRotator, FVector(0.38f));
	MagnetField = CreateDefaultSubobject<UPABParticles>(TEXT("MagnetField"));
	MagnetField->SetupAttachment(GadgetMagnetRoot);
	MagnetField->SetRelativeLocation(FVector(650, 0, 0));
	MagnetField->Color = FLinearColor(0.3f, 0.6f, 1.f);
	MagnetField->Velocity = FVector(-1100, 0, 0);
	MagnetField->VelocitySpread = 60.f;
	MagnetField->Extent = FVector(80, 280, 30);
	MagnetField->Lifetime = 0.55f;
	MagnetField->SpawnRate = 90.f;
	MagnetField->MaxParticles = 80;
	MagnetField->Size = 12.f;
	MagnetField->EndSizeScale = 0.3f;
	MagnetField->bEmitting = false;

	GadgetBurst = CreateDefaultSubobject<UPABParticles>(TEXT("GadgetBurst"));
	GadgetBurst->SetupAttachment(VisualRoot);
	GadgetBurst->SetRelativeLocation(FVector(100, 30, 10));
	GadgetBurst->bEmitting = false;
	GadgetBurst->bWorldSpace = true;
	GadgetBurst->Velocity = FVector(900, 0, 0);
	GadgetBurst->VelocitySpread = 350.f;
	GadgetBurst->Lifetime = 0.5f;
	GadgetBurst->Size = 16.f;
	GadgetBurst->MaxParticles = 60;
	GadgetBurst->Extent = FVector(10.f);

	// Gadget: Bonk glove on a spring
	GadgetGloveRoot = CreateDefaultSubobject<USceneComponent>(TEXT("GadgetGloveRoot"));
	GadgetGloveRoot->SetupAttachment(VisualRoot);
	GadgetGloveRoot->SetRelativeLocation(FVector(40, 40, 8));
	GloveSpring = MakePart(TEXT("GloveSpring"), GadgetGloveRoot, EPABShape::Cylinder, FVector(30, 0, 0), FRotator(90, 0, 0), FVector(0.1f, 0.1f, 0.6f));
	GloveFist = MakePart(TEXT("GloveFist"), GadgetGloveRoot, EPABShape::Sphere, FVector(75, 0, 0), FRotator::ZeroRotator, FVector(0.6f, 0.55f, 0.5f));

	// Gadget: Unicorn lance
	GadgetLanceRoot = CreateDefaultSubobject<USceneComponent>(TEXT("GadgetLanceRoot"));
	GadgetLanceRoot->SetupAttachment(VisualRoot);
	GadgetLanceRoot->SetRelativeLocation(FVector(25, 40, 5));
	LancePivot = CreateDefaultSubobject<USceneComponent>(TEXT("LancePivot"));
	LancePivot->SetupAttachment(GadgetLanceRoot);
	LanceShaft = MakePart(TEXT("LanceShaft"), LancePivot, EPABShape::Cone, FVector(155, 0, 0), FRotator(-90, 0, 0), FVector(0.3f, 0.3f, 2.9f));
	LanceGuard = MakePart(TEXT("LanceGuard"), LancePivot, EPABShape::Cylinder, FVector(15, 0, 0), FRotator(90, 0, 0), FVector(0.55f, 0.55f, 0.08f));
	LanceTip = MakePart(TEXT("LanceTip"), LancePivot, EPABShape::Sphere, FVector(300, 0, 0), FRotator::ZeroRotator, FVector(0.18f));

	// Spark trail from the broom bristles – the "rocket"
	SparkTrail = CreateDefaultSubobject<UPABParticles>(TEXT("SparkTrail"));
	SparkTrail->SetupAttachment(VisualRoot);
	SparkTrail->SetRelativeLocation(FVector(-135, 0, -38));
	SparkTrail->bWorldSpace = true;
	SparkTrail->Velocity = FVector(-220, 0, 30);
	SparkTrail->VelocitySpread = 70.f;
	SparkTrail->Acceleration = FVector(0, 0, -150);
	SparkTrail->Extent = FVector(8.f);
	SparkTrail->Lifetime = 0.6f;
	SparkTrail->SpawnRate = 45.f;
	SparkTrail->MaxParticles = 60;
	SparkTrail->Size = 11.f;
	SparkTrail->Color = FLinearColor(1.f, 0.6f, 0.15f);

	BoostFlare = CreateDefaultSubobject<UPABParticles>(TEXT("BoostFlare"));
	BoostFlare->SetupAttachment(VisualRoot);
	BoostFlare->SetRelativeLocation(FVector(-135, 0, -38));
	BoostFlare->bWorldSpace = true;
	BoostFlare->bEmitting = false;
	BoostFlare->Velocity = FVector(-600, 0, 0);
	BoostFlare->VelocitySpread = 160.f;
	BoostFlare->Lifetime = 0.45f;
	BoostFlare->SpawnRate = 140.f;
	BoostFlare->MaxParticles = 80;
	BoostFlare->Size = 20.f;
	BoostFlare->Color = FLinearColor(0.4f, 0.8f, 1.f);

	MagnetGadget = CreateDefaultSubobject<UPABGadget_Magnet>(TEXT("MagnetGadget"));
	GloveGadget = CreateDefaultSubobject<UPABGadget_Glove>(TEXT("GloveGadget"));
	LanceGadget = CreateDefaultSubobject<UPABGadget_Lance>(TEXT("LanceGadget"));

	for (UStaticMeshComponent* C : { HatCone.Get(), Body.Get(), Head.Get(), BroomBristles.Get() })
	{
		C->SetCastShadow(true);
	}
}

void APABRider::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	BroomMovement = Cast<UPABBroomMovementComponent>(GetCharacterMovement());
}

void APABRider::BeginPlay()
{
	Super::BeginPlay();
	BuildMaterials();
	LastYaw = GetActorRotation().Yaw;
}

void APABRider::BuildMaterials()
{
	RobeMat = PABVisuals::MakeToon(this, FLinearColor::Gray);
	HatMat = PABVisuals::MakeToon(this, FLinearColor::Gray);
	StarMat = PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.85f, 0.3f), 8.f);
	Body->SetMaterial(0, RobeMat);
	HatBrim->SetMaterial(0, HatMat);
	HatCone->SetMaterial(0, HatMat);
	HatStar->SetMaterial(0, StarMat);
	Head->SetMaterial(0, PABVisuals::MakeToon(this, SkinColor));
	UMaterialInstanceDynamic* Eye = PABVisuals::MakeToon(this, EyeColor);
	EyeL->SetMaterial(0, Eye);
	EyeR->SetMaterial(0, Eye);
	BroomStick->SetMaterial(0, PABVisuals::MakeToon(this, WoodColor));
	MagnetWand->SetMaterial(0, PABVisuals::MakeToon(this, WoodColor));
	BroomBristles->SetMaterial(0, PABVisuals::MakeToon(this, StrawColor));

	MagnetOrbMat = PABVisuals::MakeGlow(this, FLinearColor(0.3f, 0.55f, 1.f), 5.f);
	MagnetOrb->SetMaterial(0, MagnetOrbMat);
	GloveSpring->SetMaterial(0, PABVisuals::MakeToon(this, FLinearColor(0.75f, 0.75f, 0.8f)));
	GloveFistMat = PABVisuals::MakeToon(this, FLinearColor(0.95f, 0.08f, 0.1f));
	GloveFist->SetMaterial(0, GloveFistMat);
	LanceShaft->SetMaterial(0, PABVisuals::MakeToon(this, PearlColor, 0.3f));
	LanceGuard->SetMaterial(0, HatMat);
	LanceTipMat = PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.4f, 0.9f), 10.f);
	LanceTip->SetMaterial(0, LanceTipMat);
	AppliedColorIndex = -1;
}

void APABRider::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APABRider, bDead);
	DOREPLIFETIME(APABRider, InvulnerableUntil);
	DOREPLIFETIME(APABRider, OOBAlpha);
	DOREPLIFETIME(APABRider, bModifierActiveRep);
	DOREPLIFETIME(APABRider, ThornHits);
}

// ------------------------------------------------------------------ Queries

APABPlayerState* APABRider::GetPABPlayerState() const
{
	return GetPlayerState<APABPlayerState>();
}

FLinearColor APABRider::GetHouseColor() const
{
	const APABPlayerState* PS = GetPABPlayerState();
	return PAB::GetHouseColor(PS ? PS->ColorIndex : 0);
}

float APABRider::GetServerTime() const
{
	const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	return GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

EPABGadget APABRider::GetCurrentGadgetType() const
{
	const APABGameState* GS = GetWorld() ? GetWorld()->GetGameState<APABGameState>() : nullptr;
	return GS ? GS->CurrentGadget : EPABGadget::Glove;
}

UPABGadgetComponent* APABRider::GetGadget(EPABGadget Type) const
{
	switch (Type)
	{
	case EPABGadget::Magnet: return MagnetGadget;
	case EPABGadget::Glove:  return GloveGadget;
	case EPABGadget::Lance:  return LanceGadget;
	default:                 return nullptr;
	}
}

bool APABRider::IsInvulnerable() const
{
	return GetServerTime() < InvulnerableUntil;
}

bool APABRider::IsMovementFrozen() const
{
	if (bDead)
	{
		return true;
	}
	const APABGameState* GS = GetWorld() ? GetWorld()->GetGameState<APABGameState>() : nullptr;
	return GS && (GS->Phase == EPABPhase::Countdown || GS->Phase == EPABPhase::MatchEnd);
}

bool APABRider::IsModifierActive() const
{
	if (HasAuthority() || IsLocallyControlled())
	{
		return BroomMovement && BroomMovement->bWantsModifier;
	}
	return bModifierActiveRep;
}

void APABRider::GetModifierMultipliers(float& OutSpeedMul, float& OutTurnMul) const
{
	const UPABTuning* T = UPABTuning::Get();
	OutSpeedMul = 1.f;
	OutTurnMul = 1.f;
	switch (GetCurrentGadgetType())
	{
	case EPABGadget::Lance:
		OutSpeedMul = T->LanceLoweredSpeedMultiplier;
		OutTurnMul = T->LanceLoweredTurnMultiplier;
		break;
	case EPABGadget::Glove:
		OutSpeedMul = T->GloveChargeSpeedMultiplier;
		OutTurnMul = 0.9f;
		break;
	case EPABGadget::Magnet:
		OutSpeedMul = T->MagnetPullSpeedMultiplier;
		break;
	default:
		break;
	}
}

// ------------------------------------------------------------------ Input

void APABRider::SetThrottle(bool bAccel)
{
	if (BroomMovement)
	{
		BroomMovement->bWantsAccel = bAccel;
	}
}

void APABRider::SetBoost(bool bBoost)
{
	if (BroomMovement)
	{
		BroomMovement->bWantsBoost = bBoost;
	}
}

void APABRider::GadgetInput(bool bPrimary, bool bPressed)
{
	if (UPABGadgetComponent* Gadget = GetActiveGadget())
	{
		if (Gadget->IsModifierInput(bPrimary) && BroomMovement)
		{
			BroomMovement->bWantsModifier = bPressed && !bDead;
		}
	}
	if (HasAuthority())
	{
		HandleGadgetInput(bPrimary, bPressed);
	}
	else
	{
		ServerGadgetInput(bPrimary, bPressed);
	}
}

void APABRider::ServerGadgetInput_Implementation(bool bPrimary, bool bPressed)
{
	HandleGadgetInput(bPrimary, bPressed);
}

void APABRider::HandleGadgetInput(bool bPrimary, bool bPressed)
{
	if (bDead || IsMovementFrozen())
	{
		return;
	}
	if (UPABGadgetComponent* Gadget = GetActiveGadget())
	{
		Gadget->ServerHandleInput(bPrimary, bPressed);
	}
}

// ------------------------------------------------------------------ Server gameplay

void APABRider::ApplyKnockback(FVector Impulse, APABRider* InstigatorRider)
{
	if (!HasAuthority() || bDead || !BroomMovement)
	{
		return;
	}
	Impulse.Z = 0.f;
	if (InstigatorRider && InstigatorRider != this)
	{
		LastAttacker = InstigatorRider->GetPABPlayerState();
		LastAttackTime = GetWorld()->GetTimeSeconds();
		if (APABPlayerState* PS = InstigatorRider->GetPABPlayerState())
		{
			PS->Bonks++;
		}
	}
	BroomMovement->AddImpulse(Impulse, true);
	if (!IsLocallyControlled())
	{
		ClientKnockback(Impulse);
	}
}

void APABRider::ClientKnockback_Implementation(FVector Impulse)
{
	if (BroomMovement)
	{
		BroomMovement->AddImpulse(Impulse, true);
	}
}

APABPlayerState* APABRider::GetRecentAttacker() const
{
	if (LastAttacker.IsValid() && GetWorld()->GetTimeSeconds() - LastAttackTime <= UPABTuning::Get()->KillCreditTime)
	{
		return LastAttacker.Get();
	}
	return nullptr;
}

void APABRider::SetDead(bool bNewDead)
{
	if (!HasAuthority())
	{
		return;
	}
	bDead = bNewDead;
	OOBTime = 0.f;
	OOBAlpha = 0.f;
	if (bDead && BroomMovement)
	{
		BroomMovement->ResetBroomState();
	}
	OnRep_Dead();
}

void APABRider::OnRep_Dead()
{
	VisualRoot->SetVisibility(!bDead, true);
	GetCapsuleComponent()->SetCollisionEnabled(bDead ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	if (bDead)
	{
		MagnetField->bEmitting = false;
		BoostFlare->bEmitting = false;
	}
	// Re-apply visibility of the right gadget when coming back.
	ShownGadget = EPABGadget::MAX;
}

void APABRider::Respawn(const FTransform& SpawnTransform)
{
	if (!HasAuthority())
	{
		return;
	}
	const FRotator Rot(0.f, SpawnTransform.Rotator().Yaw, 0.f);
	FVector Loc = SpawnTransform.GetLocation();
	Loc.Z = UPABTuning::Get()->HoverHeight;
	TeleportTo(Loc, Rot, false, true);
	if (BroomMovement)
	{
		BroomMovement->ResetBroomState();
	}
	if (Controller)
	{
		Controller->SetControlRotation(Rot);
	}
	ThornHits = 0;
	LastAttacker.Reset();
	InvulnerableUntil = GetServerTime() + UPABTuning::Get()->SpawnInvulnerability;
	SetDead(false);
	if (UPABGadgetComponent* G = GetActiveGadget())
	{
		G->ResetGadget();
	}
	if (!IsLocallyControlled())
	{
		ClientRespawned(Loc, Rot);
	}
}

void APABRider::ClientRespawned_Implementation(FVector Location, FRotator Rotation)
{
	SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
	if (BroomMovement)
	{
		const bool bAccel = BroomMovement->bWantsAccel;
		BroomMovement->ResetBroomState();
		BroomMovement->bWantsAccel = bAccel;
	}
	if (Controller)
	{
		Controller->SetControlRotation(Rotation);
	}
}

void APABRider::PortalTeleport(const FVector& Location, const FRotator& Rotation)
{
	if (!HasAuthority() || !BroomMovement)
	{
		return;
	}
	// Keep your speed through the portal, but always pop out at least a little.
	const float Speed = FMath::Max(BroomMovement->Velocity.Size2D(), 350.f);
	const FRotator Rot(0.f, Rotation.Yaw, 0.f);
	FVector Loc = Location;
	Loc.Z = UPABTuning::Get()->HoverHeight;
	TeleportTo(Loc, Rot, false, true);
	BroomMovement->Velocity = Rot.Vector() * Speed;
	if (Controller)
	{
		Controller->SetControlRotation(Rot);
	}
	PortalImmuneUntil = GetWorld()->GetTimeSeconds() + UPABTuning::Get()->PortalCooldown;
	if (!IsLocallyControlled())
	{
		ClientTeleported(Loc, Rot, BroomMovement->Velocity);
	}
}

void APABRider::ClientTeleported_Implementation(FVector Location, FRotator Rotation, FVector NewVelocity)
{
	SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
	if (BroomMovement)
	{
		BroomMovement->Velocity = NewVelocity;
	}
	if (Controller)
	{
		Controller->SetControlRotation(Rotation);
	}
}

int32 APABRider::AddThornHit()
{
	ThornHits++;
	return ThornHits;
}

void APABRider::OnBroomBump(const FHitResult& Hit, const FVector& PreVelocity)
{
	if (!HasAuthority())
	{
		return;
	}
	if (APABBurningBarrel* Barrel = Cast<APABBurningBarrel>(Hit.GetActor()))
	{
		// Fly into a barrel: it gets bowled along and lit.
		FVector Push = PreVelocity;
		Push.Z = 0.f;
		Barrel->Shove(Push * 0.8f + (-Hit.Normal.GetSafeNormal2D()) * 150.f, Hit.ImpactPoint + FVector(0, 0, 20.f));
		if (Barrel->CanIgnite())
		{
			Barrel->Ignite(GetPABPlayerState());
		}
		return;
	}
	APABRider* Other = Cast<APABRider>(Hit.GetActor());
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Other || Other->IsDead() || Now < BumpCooldownUntil)
	{
		return;
	}
	BumpCooldownUntil = Now + 0.25f;
	const FVector Dir = (-Hit.Normal).GetSafeNormal2D();
	const float Closing = FMath::Max(0.f, FVector::DotProduct(PreVelocity, Dir));
	const float Strength = UPABTuning::Get()->BumpImpulse + Closing * 0.6f;
	Other->ApplyKnockback(Dir * Strength, this);
	Other->MulticastHitFlash();
}

void APABRider::ServerTickOutOfBounds(float DeltaSeconds)
{
	const APABGameState* GS = GetWorld()->GetGameState<APABGameState>();
	const bool bCanDie = GS && (GS->Phase == EPABPhase::Playing || GS->Phase == EPABPhase::Lobby || GS->Phase == EPABPhase::RoundEnd);
	if (bDead || !bCanDie)
	{
		OOBTime = 0.f;
		OOBAlpha = 0.f;
		return;
	}

	FHitResult FloorHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PABFloor), false, this);
	const FVector Start = GetActorLocation();
	const bool bOverFloor = GetWorld()->LineTraceSingleByChannel(FloorHit, Start, Start - FVector(0, 0, 5000.f), ECC_ArenaFloor, Params);

	if (bOverFloor != (OOBTime <= 0.f))
	{
		UE_LOG(LogTemp, Verbose, TEXT("PAB OOB %s: overFloor=%d at %s hit=%s"), *GetName(), bOverFloor ? 1 : 0,
			*Start.ToCompactString(), FloorHit.GetComponent() ? *FloorHit.GetComponent()->GetName() : TEXT("none"));
	}
	OOBTime = bOverFloor ? 0.f : OOBTime + DeltaSeconds;
	const float Grace = UPABTuning::Get()->OutOfBoundsGrace;
	OOBAlpha = FMath::Clamp(OOBTime / Grace, 0.f, 1.f);
	if (OOBTime >= Grace)
	{
		if (APABGameMode* GM = GetWorld()->GetAuthGameMode<APABGameMode>())
		{
			GM->KillRider(this, GetRecentAttacker(), EPABDeathCause::OutOfBounds);
		}
	}
}

// ------------------------------------------------------------------ Cosmetics

void APABRider::MulticastGadgetFX_Implementation(EPABGadget Gadget, uint8 Code, float Value)
{
	if (UPABGadgetComponent* G = GetGadget(Gadget))
	{
		G->PlayFX(Code, Value);
	}
}

void APABRider::MulticastPoof_Implementation(FVector_NetQuantize Location)
{
	PABAudio::Play(this, EPABSfx::Poof);
	const FLinearColor House = GetHouseColor();
	APABBurstActor::Spawn(GetWorld(), Location, { House, FLinearColor(1.f, 0.9f, 0.4f), FLinearColor(0.9f, 0.9f, 1.f), FLinearColor(1.f, 0.4f, 0.8f) }, 14, 600.f, 22.f, 0.9f, -500.f);
}

void APABRider::MulticastHitFlash_Implementation()
{
	HitFlashTime = 0.25f;
	PABAudio::Play(this, EPABSfx::Hit, IsLocallyControlled() ? 1.f : 0.7f, 0.12f);
}

void APABRider::ApplyHouseColor()
{
	const APABPlayerState* PS = GetPABPlayerState();
	const int32 Index = PS ? PS->ColorIndex : 0;
	if (Index == AppliedColorIndex || !RobeMat)
	{
		return;
	}
	AppliedColorIndex = Index;
	const FLinearColor House = PAB::GetHouseColor(Index);
	PABVisuals::SetColor(RobeMat, House, 0.f);
	PABVisuals::SetColor(HatMat, House * 0.55f, 0.f);
}

void APABRider::UpdateVisuals(float DeltaSeconds)
{
	ApplyHouseColor();

	const float Time = GetWorld()->GetTimeSeconds();
	const EPABGadget Current = GetCurrentGadgetType();
	if (Current != ShownGadget && !bDead)
	{
		ShownGadget = Current;
		GadgetMagnetRoot->SetVisibility(Current == EPABGadget::Magnet, true);
		GadgetGloveRoot->SetVisibility(Current == EPABGadget::Glove, true);
		GadgetLanceRoot->SetVisibility(Current == EPABGadget::Lance, true);
		MagnetField->SetVisibility(true, true);
		GadgetBurst->SetVisibility(true, true);
	}

	// Bank into turns, bob gently, sink & sputter when out of the arena.
	const float Yaw = GetActorRotation().Yaw;
	const float YawRate = FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / FMath::Max(DeltaSeconds, 0.001f);
	LastYaw = Yaw;
	VisualYawRate = FMath::FInterpTo(VisualYawRate, YawRate, DeltaSeconds, 6.f);
	const float Bank = FMath::Clamp(VisualYawRate * 0.12f, -25.f, 25.f);
	const float Speed = GetVelocity().Size2D();
	const float Bob = FMath::Sin(Time * 3.2f + GetUniqueID()) * 6.f;
	const float Sink = -OOBAlpha * 70.f + FMath::Sin(Time * 40.f) * OOBAlpha * 6.f;
	const float Pitch = BroomMovement && BroomMovement->IsBoosting() ? -8.f : -FMath::Clamp(Speed / 1000.f, 0.f, 1.f) * 4.f;
	VisualRoot->SetRelativeLocationAndRotation(FVector(0, 0, Bob + Sink), FRotator(Pitch, 0.f, Bank));

	// Hit squash
	if (HitFlashTime > 0.f)
	{
		HitFlashTime -= DeltaSeconds;
		const float S = 1.f + FMath::Sin(HitFlashTime * 40.f) * 0.12f;
		VisualRoot->SetRelativeScale3D(FVector(1.f / S, 1.f / S, S));
	}
	else
	{
		VisualRoot->SetRelativeScale3D(FVector(1.f));
	}

	// Out-of-bounds timer: the wizard itself pulses red, faster and stronger the closer the grace time is to running out.
	if (RobeMat && HatMat)
	{
		if (OOBAlpha > 0.f && !bDead)
		{
			const FLinearColor Red(1.f, 0.02f, 0.01f);
			const float OOBPulse = 0.5f + 0.5f * FMath::Sin(Time * FMath::Lerp(5.f, 22.f, OOBAlpha * OOBAlpha));
			const float Mix = FMath::Clamp(OOBAlpha * 0.6f + 0.4f * OOBPulse, 0.f, 1.f);
			const FLinearColor House = PAB::GetHouseColor(AppliedColorIndex);
			PABVisuals::SetColor(RobeMat, FMath::Lerp(House, Red, Mix), (0.5f + 3.f * OOBAlpha) * OOBPulse);
			PABVisuals::SetColor(HatMat, FMath::Lerp(House * 0.55f, Red, Mix), (0.5f + 3.f * OOBAlpha) * OOBPulse);
			bOOBTinted = true;
		}
		else if (bOOBTinted)
		{
			bOOBTinted = false;
			AppliedColorIndex = -1;
			ApplyHouseColor();
		}
	}

	// Blink while invulnerable
	if (!bDead)
	{
		const bool bBlinkHidden = IsInvulnerable() && FMath::Fmod(Time, 0.2f) < 0.08f;
		Body->SetVisibility(!bBlinkHidden);
		HatCone->SetVisibility(!bBlinkHidden, true);
	}

	// Sparks: brighter with speed, fizzle out of bounds
	const float SpeedAlpha = FMath::Clamp(Speed / 1000.f, 0.f, 1.f);
	SparkTrail->SetIntensity(bDead ? 0.f : FMath::Lerp(0.4f, 1.3f, SpeedAlpha) * (1.f - 0.85f * OOBAlpha));
	const bool bBoostingNow = !bDead && BroomMovement && BroomMovement->IsBoosting();
	if (bBoostingNow && !bWasBoosting)
	{
		PABAudio::Play(this, EPABSfx::Boost, IsLocallyControlled() ? 0.9f : 0.45f);
	}
	bWasBoosting = bBoostingNow;
	BoostFlare->bEmitting = bBoostingNow;
	if (StarMat)
	{
		PABVisuals::SetColor(StarMat, FLinearColor(1.f, 0.85f, 0.3f), 6.f + 4.f * FMath::Sin(Time * 4.f));
	}

	if (UPABGadgetComponent* G = GetActiveGadget())
	{
		G->VisualTick(DeltaSeconds);
	}
}

void APABRider::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority())
	{
		bModifierActiveRep = BroomMovement && BroomMovement->bWantsModifier;
		ServerTickOutOfBounds(DeltaSeconds);
		if (!bDead)
		{
			if (UPABGadgetComponent* G = GetActiveGadget())
			{
				G->ServerTickGadget(DeltaSeconds);
			}
		}
	}

	if (GetNetMode() != NM_DedicatedServer)
	{
		UpdateVisuals(DeltaSeconds);
	}
}
