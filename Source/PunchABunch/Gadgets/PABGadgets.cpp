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

// ============================================================================ Lance

void UPABGadget_Lance::ResetGadget()
{
	Super::ResetGadget();
	CooldownUntil = 0.f;
}

void UPABGadget_Lance::GetModifierEffect(float& OutSpeedMul, float& OutTurnMul, bool& bOutBoost) const
{
	OutTurnMul = UPABTuning::Get()->LanceLoweredTurnMultiplier;
	bOutBoost = true;
}

float UPABGadget_Lance::GetModifierBlendSpeed() const
{
	return UPABTuning::Get()->LanceLowerSpeed;
}

bool UPABGadget_Lance::IsLowered() const
{
	const APABRider* Me = GetRider();
	return Me && Me->IsModifierActive();
}

FVector UPABGadget_Lance::GetTipLocation() const
{
	const APABRider* Me = GetRider();
	return Me->GetActorLocation() + Me->GetActorForwardVector().GetSafeNormal2D() * UPABTuning::Get()->LanceTipDistanceLowered;
}

void UPABGadget_Lance::ServerHandleInput(bool bPrimary, bool bPressed)
{
	const UPABTuning* T = UPABTuning::Get();
	APABRider* Me = GetRider();
	if (!Me || !bPrimary || !bPressed || Now() < CooldownUntil || !IsLowered())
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
	bActiveState = IsLowered();
	if (!Me || Me->IsMovementFrozen() || !bActiveState)
	{
		return; // an upright lance hurts no one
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
			if (OtherLance && OtherLance->IsLowered())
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
	const bool bLowered = IsLowered();
	LowerAlpha = FMath::FInterpTo(LowerAlpha, bLowered ? 1.f : 0.f, DeltaTime, GetModifierBlendSpeed());
	// Upright (90 deg) while carried, level when lowered.
	Me->LancePivot->SetRelativeRotation(FRotator(FMath::Lerp(90.f, 0.f, LowerAlpha), FMath::Lerp(0.f, -6.f, LowerAlpha), 0.f));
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
