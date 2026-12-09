// Copyright Punch A Bunch.
#include "Gadgets/PABGadgets.h"

#include "Arena/PABBurningBarrel.h"
#include "Components/StaticMeshComponent.h"
#include "Core/PABGameMode.h"
#include "Core/PABTuning.h"
#include "EngineUtils.h"
#include "FX/PABAudio.h"
#include "FX/PABBurstActor.h"
#include "FX/PABParticles.h"
#include "FX/PABVisuals.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "Player/PABRider.h"

// ============================================================================ Base

UPABGadgetComponent::UPABGadgetComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

void UPABGadgetComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UPABGadgetComponent, Meter);
	DOREPLIFETIME(UPABGadgetComponent, bActiveState);
}

APABRider* UPABGadgetComponent::GetRider() const
{
	return Cast<APABRider>(GetOwner());
}

float UPABGadgetComponent::Now() const
{
	return GetWorld()->GetTimeSeconds();
}

void UPABGadgetComponent::GatherTargetsInCone(float Range, float HalfAngleDeg, TArray<APABRider*>& OutTargets) const
{
	const APABRider* Me = GetRider();
	if (!Me)
	{
		return;
	}
	const FVector Origin = Me->GetActorLocation();
	const FVector Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(HalfAngleDeg));
	for (TActorIterator<APABRider> It(GetWorld()); It; ++It)
	{
		APABRider* Other = *It;
		if (Other == Me || Other->IsDead() || Other->IsInvulnerable())
		{
			continue;
		}
		FVector To = Other->GetActorLocation() - Origin;
		To.Z = 0.f;
		const float Dist = To.Size();
		// Generous: allow the capsule radius to count toward range.
		if (Dist > Range + 45.f || Dist < KINDA_SMALL_NUMBER)
		{
			continue;
		}
		if (FVector::DotProduct(To / Dist, Fwd) >= CosHalf || Dist < 110.f)
		{
			OutTargets.Add(Other);
		}
	}
}

void UPABGadgetComponent::HitBarrelsInCone(float Range, float HalfAngleDeg, float Speed, bool bIgnite) const
{
	APABRider* Me = GetRider();
	if (!Me)
	{
		return;
	}
	const FVector Origin = Me->GetActorLocation();
	const FVector Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(HalfAngleDeg));
	for (TActorIterator<APABBurningBarrel> It(GetWorld()); It; ++It)
	{
		if (!It->IsActive())
		{
			continue;
		}
		FVector To = It->GetActorLocation() - Origin;
		To.Z = 0.f;
		const float Dist = To.Size();
		if (Dist <= Range + 60.f && (Dist < 140.f || FVector::DotProduct(To / FMath::Max(Dist, 1.f), Fwd) >= CosHalf))
		{
			const FVector Dir = To.GetSafeNormal();
			It->Shove(Dir * Speed + FVector(0, 0, FMath::Abs(Speed) * 0.15f), It->GetActorLocation() + FVector(0, 0, 35.f));
			if (bIgnite)
			{
				It->Ignite(Me->GetPABPlayerState());
			}
		}
	}
}

void UPABGadgetComponent::BroadcastFX(uint8 Code, float Value)
{
	if (APABRider* Rider = GetRider())
	{
		Rider->MulticastGadgetFX(GetGadgetType(), Code, Value);
	}
}

// ============================================================================ Magnet

void UPABGadget_Magnet::ResetGadget()
{
	Super::ResetGadget();
	Mana = UPABTuning::Get()->MagnetManaMax;
	PulseTimer = 0.f;
}

void UPABGadget_Magnet::ServerHandleInput(bool bPrimary, bool bPressed)
{
	const UPABTuning* T = UPABTuning::Get();
	APABRider* Me = GetRider();
	if (bPrimary || !bPressed || !Me)
	{
		return; // pulling is driven by the movement modifier in ServerTickGadget
	}
	if (Mana < T->MagnetPushCost)
	{
		BroadcastFX(2);
		return;
	}
	Mana -= T->MagnetPushCost;
	TArray<APABRider*> Targets;
	const float Range = T->MagnetRange * 0.75f;
	GatherTargetsInCone(Range, T->MagnetConeHalfAngle + 10.f, Targets);
	for (APABRider* Target : Targets)
	{
		FVector Dir = Target->GetActorLocation() - Me->GetActorLocation();
		Dir.Z = 0.f;
		const float Falloff = FMath::Lerp(1.f, 0.45f, FMath::Clamp(Dir.Size() / Range, 0.f, 1.f));
		Target->ApplyKnockback(Dir.GetSafeNormal() * T->MagnetPushImpulse * Falloff, Me);
		Target->MulticastHitFlash();
	}
	HitBarrelsInCone(Range, T->MagnetConeHalfAngle + 10.f, 900.f, true);
	BroadcastFX(1);
}

void UPABGadget_Magnet::ServerTickGadget(float DeltaTime)
{
	const UPABTuning* T = UPABTuning::Get();
	APABRider* Me = GetRider();
	const bool bPulling = Me && Me->IsModifierActive() && Mana > 0.f;
	bActiveState = bPulling;
	if (bPulling)
	{
		Mana = FMath::Max(0.f, Mana - T->MagnetPullCostPerSec * DeltaTime);
		PulseTimer -= DeltaTime;
		if (PulseTimer <= 0.f)
		{
			PulseTimer = 0.1f;
			TArray<APABRider*> Targets;
			GatherTargetsInCone(T->MagnetRange, T->MagnetConeHalfAngle, Targets);
			HitBarrelsInCone(T->MagnetRange, T->MagnetConeHalfAngle, -60.f, false); // drag barrels toward us
			for (APABRider* Target : Targets)
			{
				FVector Dir = Me->GetActorLocation() - Target->GetActorLocation();
				Dir.Z = 0.f;
				const float Dist = Dir.Size();
				if (Dist < 160.f)
				{
					continue; // already hugging
				}
				const float Falloff = FMath::Lerp(1.f, 0.5f, FMath::Clamp(Dist / T->MagnetRange, 0.f, 1.f));
				Target->ApplyKnockback(Dir.GetSafeNormal() * T->MagnetPullPulse * Falloff, Me);
			}
		}
	}
	else
	{
		Mana = FMath::Min(T->MagnetManaMax, Mana + T->MagnetManaRegen * DeltaTime);
	}
	Meter = Mana / FMath::Max(1.f, T->MagnetManaMax);
}

void UPABGadget_Magnet::VisualTick(float DeltaTime)
{
	APABRider* Me = GetRider();
	if (!Me)
	{
		return;
	}
	Me->MagnetField->bEmitting = bActiveState && Me->IsAlive();
	OrbPulse = FMath::Max(0.f, OrbPulse - DeltaTime * 3.f);
	const float Time = GetWorld()->GetTimeSeconds();
	const float Glow = 3.f + (bActiveState ? 6.f + 3.f * FMath::Sin(Time * 25.f) : 1.5f * FMath::Sin(Time * 3.f)) + OrbPulse * 15.f;
	const FLinearColor Col = FMath::Lerp(FLinearColor(0.15f, 0.25f, 0.6f), FLinearColor(0.3f, 0.6f, 1.f), Meter);
	PABVisuals::SetColor(Me->MagnetOrbMat, Col, Glow);
	Me->MagnetOrb->SetRelativeScale3D(FVector(0.38f + OrbPulse * 0.25f + (bActiveState ? 0.05f : 0.f)));
}

void UPABGadget_Magnet::PlayFX(uint8 Code, float Value)
{
	APABRider* Me = GetRider();
	if (!Me)
	{
		return;
	}
	if (Code == 1)
	{
		PABAudio::Play(this, EPABSfx::Push);
		OrbPulse = 1.f;
		Me->GadgetBurst->SetColor(FLinearColor(0.35f, 0.65f, 1.f), 10.f);
		Me->GadgetBurst->Velocity = FVector(1300, 0, 0);
		Me->GadgetBurst->VelocitySpread = 500.f;
		// Burst velocity is in component space at spawn; rotate by actor.
		Me->GadgetBurst->Burst(40, 300.f);
	}
	else if (Code == 2)
	{
		APABBurstActor::Spawn(GetWorld(), Me->MagnetOrb->GetComponentLocation(), { FLinearColor(0.4f, 0.4f, 0.5f) }, 6, 150.f, 10.f, 0.4f, 0.f);
	}
}

// ============================================================================ Glove

void UPABGadget_Glove::ResetGadget()
{
	Super::ResetGadget();
	CooldownUntil = 0.f;
	ChargeStart = -1.f;
}

void UPABGadget_Glove::Punch(float Range, float Impulse, float Charge)
{
	APABRider* Me = GetRider();
	const UPABTuning* T = UPABTuning::Get();
	TArray<APABRider*> Targets;
	GatherTargetsInCone(Range, T->GloveConeHalfAngle, Targets);
	const FVector Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
	for (APABRider* Target : Targets)
	{
		FVector Dir = (Target->GetActorLocation() - Me->GetActorLocation()).GetSafeNormal2D();
		Dir = (Dir + Fwd).GetSafeNormal2D();
		Target->ApplyKnockback(Dir * Impulse, Me);
		Target->MulticastHitFlash();
	}
	HitBarrelsInCone(Range, T->GloveConeHalfAngle, FMath::Lerp(650.f, 1400.f, Charge), true);
	BroadcastFX(Targets.Num() > 0 ? 1 : 0, Range);
}

void UPABGadget_Glove::ServerHandleInput(bool bPrimary, bool bPressed)
{
	const UPABTuning* T = UPABTuning::Get();
	if (!GetRider())
	{
		return;
	}
	if (bPrimary)
	{
		if (bPressed && Now() >= CooldownUntil && ChargeStart < 0.f)
		{
			CooldownLength = T->GloveJabCooldown;
			CooldownUntil = Now() + CooldownLength;
			Punch(T->GloveJabRange, T->GloveJabImpulse, 0.f);
		}
		return;
	}

	if (bPressed)
	{
		if (Now() >= CooldownUntil)
		{
			ChargeStart = Now();
			bActiveState = true;
		}
	}
	else if (ChargeStart >= 0.f)
	{
		const float Charge = FMath::Clamp((Now() - ChargeStart) / FMath::Max(0.05f, T->GloveMaxChargeTime), 0.f, 1.f);
		ChargeStart = -1.f;
		bActiveState = false;
		CooldownLength = T->GloveHaymakerCooldown;
		CooldownUntil = Now() + CooldownLength;
		const float Range = FMath::Lerp(T->GloveJabRange, T->GloveHaymakerRange, Charge);
		const float Impulse = FMath::Lerp(T->GloveJabImpulse * 1.2f, T->GloveHaymakerImpulse, Charge);
		Punch(Range, Impulse, Charge);
	}
}

void UPABGadget_Glove::ServerTickGadget(float DeltaTime)
{
	const UPABTuning* T = UPABTuning::Get();
	if (ChargeStart >= 0.f)
	{
		Meter = FMath::Clamp((Now() - ChargeStart) / FMath::Max(0.05f, T->GloveMaxChargeTime), 0.f, 1.f);
	}
	else
	{
		Meter = CooldownLength > 0.f ? 1.f - FMath::Clamp((CooldownUntil - Now()) / CooldownLength, 0.f, 1.f) : 1.f;
	}
}

void UPABGadget_Glove::VisualTick(float DeltaTime)
{
	APABRider* Me = GetRider();
	if (!Me)
	{
		return;
	}
	PunchAnimTime += DeltaTime;
	// Extend fast, hold, retract with a springy overshoot.
	float Extend = 0.f;
	if (PunchAnimTime < 0.07f)
	{
		Extend = PunchAnimTime / 0.07f;
	}
	else if (PunchAnimTime < 0.17f)
	{
		Extend = 1.f;
	}
	else if (PunchAnimTime < 0.5f)
	{
		const float A = (PunchAnimTime - 0.17f) / 0.33f;
		Extend = (1.f - A) * FMath::Cos(A * PI * 2.5f);
	}
	const float Reach = FMath::Max(0.f, PunchReach - 80.f) * Extend;
	const float Wobble = bActiveState ? FMath::Sin(GetWorld()->GetTimeSeconds() * 45.f) * 3.f : 0.f;
	const float Compress = bActiveState ? -25.f : 0.f;
	const float SpringLen = FMath::Max(20.f, 50.f + Reach + Compress);
	Me->GloveSpring->SetRelativeLocation(FVector(SpringLen * 0.5f, 0.f, 0.f));
	Me->GloveSpring->SetRelativeScale3D(FVector(0.1f, 0.1f, SpringLen / 100.f));
	Me->GloveFist->SetRelativeLocation(FVector(SpringLen + 25.f, Wobble, 0.f));
	const float FistScale = 1.f + (bActiveState ? 0.25f : 0.f) + Extend * 0.3f;
	Me->GloveFist->SetRelativeScale3D(FVector(0.6f, 0.55f, 0.5f) * FistScale);
	PABVisuals::SetColor(Me->GloveFistMat, FLinearColor(0.95f, 0.08f, 0.1f), bActiveState ? 1.5f + Meter * 4.f : 0.f);
}

void UPABGadget_Glove::PlayFX(uint8 Code, float Value)
{
	APABRider* Me = GetRider();
	if (!Me)
	{
		return;
	}
	PunchAnimTime = 0.f;
	PunchReach = Value;
	PABAudio::Play(this, Value > UPABTuning::Get()->GloveJabRange + 20.f ? EPABSfx::Haymaker : EPABSfx::Jab);
	if (Code == 1)
	{
		const FVector HitLoc = Me->GetActorLocation() + Me->GetActorForwardVector() * FMath::Min(Value, 300.f);
		APABBurstActor::Spawn(GetWorld(), HitLoc, { FLinearColor(1.f, 0.9f, 0.2f), FLinearColor(1.f, 1.f, 1.f) }, 12, 500.f, 18.f, 0.45f, 0.f);
	}
}

// ============================================================================ Lance

void UPABGadget_Lance::ResetGadget()
{
	Super::ResetGadget();
	CooldownUntil = 0.f;
}

FVector UPABGadget_Lance::GetTipLocation() const
{
	const APABRider* Me = GetRider();
	const UPABTuning* T = UPABTuning::Get();
	const float Dist = Me->IsModifierActive() ? T->LanceTipDistanceLowered : T->LanceTipDistance;
	return Me->GetActorLocation() + Me->GetActorForwardVector().GetSafeNormal2D() * Dist;
}

void UPABGadget_Lance::ServerHandleInput(bool bPrimary, bool bPressed)
{
	const UPABTuning* T = UPABTuning::Get();
	APABRider* Me = GetRider();
	if (!Me || !bPrimary || !bPressed || Now() < CooldownUntil)
	{
		return;
	}
	CooldownUntil = Now() + T->LanceThrustCooldown;
	Me->ApplyKnockback(Me->GetActorForwardVector().GetSafeNormal2D() * T->LanceThrustImpulse, nullptr);
	BroadcastFX(0);
}

void UPABGadget_Lance::ServerTickGadget(float DeltaTime)
{
	const UPABTuning* T = UPABTuning::Get();
	APABRider* Me = GetRider();
	Meter = T->LanceThrustCooldown > 0.f ? 1.f - FMath::Clamp((CooldownUntil - Now()) / T->LanceThrustCooldown, 0.f, 1.f) : 1.f;
	bActiveState = Me && Me->IsModifierActive();
	if (!Me || Me->IsMovementFrozen())
	{
		return;
	}

	const FVector MyTip = GetTipLocation();
	const float HitRadius = T->LanceTipRadius;
	for (TActorIterator<APABBurningBarrel> It(GetWorld()); It; ++It)
	{
		if (It->IsActive() && FVector::Dist2D(It->GetActorLocation(), MyTip) <= HitRadius + 65.f)
		{
			It->Shove(Me->GetActorForwardVector().GetSafeNormal2D() * 500.f, MyTip);
			It->Ignite(Me->GetPABPlayerState());
		}
	}
	for (TActorIterator<APABRider> It(GetWorld()); It; ++It)
	{
		APABRider* Other = *It;
		if (Other == Me || Other->IsDead())
		{
			continue;
		}
		FVector ToOther = Other->GetActorLocation() - MyTip;
		ToOther.Z = 0.f;
		const float BodyRadius = 50.f;
		if (ToOther.Size() > HitRadius + BodyRadius)
		{
			continue;
		}

		// Tip-vs-tip clash: both bounce.
		if (Other->GetCurrentGadgetType() == EPABGadget::Lance)
		{
			const UPABGadget_Lance* OtherLance = Cast<UPABGadget_Lance>(Other->GetActiveGadget());
			if (OtherLance)
			{
				FVector Between = OtherLance->GetTipLocation() - MyTip;
				Between.Z = 0.f;
				const FVector ToMe = Me->GetActorLocation() - OtherLance->GetTipLocation();
				const bool bTipsMeet = Between.Size() < HitRadius * 3.f || FVector(ToMe.X, ToMe.Y, 0.f).Size() < HitRadius + BodyRadius;
				if (bTipsMeet)
				{
					if (Now() >= ClashCooldownUntil)
					{
						ClashCooldownUntil = Now() + 0.4f;
						const FVector Dir = (Me->GetActorLocation() - Other->GetActorLocation()).GetSafeNormal2D();
						Me->ApplyKnockback(Dir * T->LanceClashImpulse, Other);
						Other->ApplyKnockback(-Dir * T->LanceClashImpulse, Me);
						BroadcastFX(1);
					}
					continue;
				}
			}
		}

		if (Other->IsInvulnerable())
		{
			continue;
		}
		if (APABGameMode* GM = GetWorld()->GetAuthGameMode<APABGameMode>())
		{
			GM->KillRider(Other, Me->GetPABPlayerState(), EPABDeathCause::Lance);
		}
	}
}

void UPABGadget_Lance::VisualTick(float DeltaTime)
{
	APABRider* Me = GetRider();
	if (!Me)
	{
		return;
	}
	const bool bLowered = Me->IsModifierActive();
	LowerAlpha = FMath::FInterpTo(LowerAlpha, bLowered ? 1.f : 0.f, DeltaTime, 10.f);
	Me->LancePivot->SetRelativeRotation(FRotator(FMath::Lerp(32.f, 0.f, LowerAlpha), FMath::Lerp(0.f, -6.f, LowerAlpha), 0.f));
	const float Time = GetWorld()->GetTimeSeconds();
	PABVisuals::SetColor(Me->LanceTipMat, FLinearColor(1.f, 0.4f, 0.9f), 6.f + LowerAlpha * 10.f + 3.f * FMath::Sin(Time * 8.f));
	Me->LanceTip->SetRelativeScale3D(FVector(0.18f + LowerAlpha * 0.08f));
}

void UPABGadget_Lance::PlayFX(uint8 Code, float Value)
{
	APABRider* Me = GetRider();
	if (!Me)
	{
		return;
	}
	PABAudio::Play(this, Code == 1 ? EPABSfx::Clash : EPABSfx::Thrust);
	if (Code == 1)
	{
		APABBurstActor::Spawn(GetWorld(), Me->LanceTip->GetComponentLocation(), { FLinearColor(1.f, 1.f, 1.f), FLinearColor(1.f, 0.4f, 0.9f) }, 14, 700.f, 16.f, 0.4f, 0.f);
	}
	else
	{
		Me->GadgetBurst->SetColor(FLinearColor(1.f, 0.5f, 0.9f), 8.f);
		Me->GadgetBurst->Velocity = FVector(-500, 0, 0);
		Me->GadgetBurst->VelocitySpread = 200.f;
		Me->GadgetBurst->Burst(16, 150.f);
	}
}
