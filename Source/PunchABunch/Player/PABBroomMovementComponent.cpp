// Copyright Punch A Bunch.
#include "Player/PABBroomMovementComponent.h"

#include "Core/PABGameState.h"
#include "Core/PABTuning.h"
#include "GameFramework/Character.h"
#include "Player/PABRider.h"

UPABBroomMovementComponent::UPABBroomMovementComponent()
{
	bWantsAccel = false;
	bWantsModifier = false;

	GravityScale = 0.f;
	bOrientRotationToMovement = false;
	bUseControllerDesiredRotation = false;
	NavAgentProps.bCanFly = true;
	NavAgentProps.bCanJump = false;
	MaxFlySpeed = 4000.f;
	MaxCustomMovementSpeed = 4000.f;
	bRunPhysicsWithNoController = true;
}

void UPABBroomMovementComponent::ResetBroomState()
{
	bWantsAccel = bWantsModifier = false;
	bBoostActive = false;
	ModifierAlpha = 0.f;
	Velocity = FVector::ZeroVector;
}

void UPABBroomMovementComponent::SetDefaultMovementMode()
{
	SetMovementMode(MOVE_Custom, CMOVE_Broom);
}

float UPABBroomMovementComponent::GetMaxSpeed() const
{
	// Generous cap: knockbacks and boosts exceed the cruise max on purpose.
	return 5000.f;
}

void UPABBroomMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	bWantsAccel = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWantsModifier = (Flags & FSavedMove_Character::FLAG_Custom_3) != 0;
}

FNetworkPredictionData_Client* UPABBroomMovementComponent::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		UPABBroomMovementComponent* MutableThis = const_cast<UPABBroomMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_PABBroom(*this);
	}
	return ClientPredictionData;
}

void UPABBroomMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME || !UpdatedComponent || !CharacterOwner)
	{
		return;
	}

	const UPABTuning* T = UPABTuning::Get();
	APABRider* Rider = Cast<APABRider>(CharacterOwner);
	const bool bFrozen = Rider && Rider->IsMovementFrozen();

	// Host's lobby setting scales cruise speed, acceleration and braking alike.
	const APABGameState* GS = GetWorld() ? GetWorld()->GetGameState<APABGameState>() : nullptr;
	const float MatchSpeed = GS ? FMath::Max(0.1f, GS->SpeedMultiplier) : 1.f;
	const float BaseMaxSpeed = T->MaxSpeed * MatchSpeed;
	float Accel = T->Acceleration * MatchSpeed;
	const float Decel = T->Deceleration * MatchSpeed;

	// --- Weapon modifier (lowered lance): its speed/turn effect and boost blend in and out with ModifierAlpha ---
	float SpeedMul = 1.f;
	float TurnMul = 1.f;
	float AccelMul = 1.f;
	bool bModifierBoost = false;
	if (Rider)
	{
		const bool bModifierOn = bWantsModifier && !bFrozen;
		ModifierAlpha = FMath::FInterpTo(ModifierAlpha, bModifierOn ? 1.f : 0.f, DeltaTime, Rider->GetModifierBlendSpeed());
		if (ModifierAlpha > KINDA_SMALL_NUMBER)
		{
			Rider->GetModifierEffect(SpeedMul, TurnMul, bModifierBoost);
		}
	}
	else
	{
		ModifierAlpha = 0.f;
	}
	if (bModifierBoost)
	{
		SpeedMul *= T->BoostSpeedMultiplier;
		AccelMul = T->BoostAccelMultiplier;
	}
	SpeedMul = FMath::Lerp(1.f, SpeedMul, ModifierAlpha);
	TurnMul = FMath::Lerp(1.f, TurnMul, ModifierAlpha);
	Accel *= FMath::Lerp(1.f, AccelMul, ModifierAlpha);
	// Flare and sound follow the held input, like the lance starting to drop.
	bBoostActive = bModifierBoost && bWantsModifier && !bFrozen;

	FRotator Rot = UpdatedComponent->GetComponentRotation();
	Rot.Pitch = 0.f;
	Rot.Roll = 0.f;

	// --- Steering toward the controller yaw (cursor) ---
	const float Speed2D = Velocity.Size2D();
	const float SpeedAlpha = FMath::Clamp(Speed2D / FMath::Max(1.f, BaseMaxSpeed), 0.f, 1.f);
	const float TurnRate = FMath::Lerp(T->TurnRateSlow, T->TurnRateFast, SpeedAlpha) * TurnMul;
	float TargetYaw = Rot.Yaw;
	if (CharacterOwner->GetLocalRole() != ROLE_SimulatedProxy && CharacterOwner->Controller)
	{
		TargetYaw = CharacterOwner->GetControlRotation().Yaw;
	}
	const float DeltaYaw = FMath::FindDeltaAngleDegrees(Rot.Yaw, TargetYaw);
	const float MaxStep = TurnRate * DeltaTime;
	Rot.Yaw = FRotator::NormalizeAxis(Rot.Yaw + FMath::Clamp(DeltaYaw, -MaxStep, MaxStep));
	const FVector Fwd = Rot.Vector();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Fwd);

	// --- Longitudinal speed (throttle) & lateral drift ---
	FVector Vel2D(Velocity.X, Velocity.Y, 0.f);
	float Forward = FVector::DotProduct(Vel2D, Fwd);
	float Lateral = FVector::DotProduct(Vel2D, Right);

	const float MaxS = BaseMaxSpeed * SpeedMul;
	// Only W drives the broom; the weapon modifier just scales max speed, acceleration and turn rate.
	const bool bThrottle = bWantsAccel;
	if (bFrozen)
	{
		Forward = 0.f;
		Lateral = 0.f;
	}
	else
	{
		// Hold W to accelerate; let go and the broom glides to a stop on its own.
		if (Forward < 0.f)
		{
			// Knocked backwards: the backward drift fades out.
			Forward = FMath::FInterpTo(Forward, 0.f, DeltaTime, T->SpeedRecovery);
			if (bThrottle)
			{
				Forward += Accel * DeltaTime;
			}
		}
		else if (Forward > MaxS)
		{
			// Above max (knockback, boost or speed modifier released): bleed off, faster without throttle.
			Forward = FMath::FInterpTo(Forward, MaxS, DeltaTime, 2.5f);
			if (!bThrottle)
			{
				Forward = FMath::Max(0.f, Forward - Decel * DeltaTime);
			}
		}
		else if (bThrottle)
		{
			Forward = FMath::Min(MaxS, Forward + Accel * DeltaTime);
		}
		else
		{
			Forward = FMath::Max(0.f, Forward - Decel * DeltaTime);
		}
		Lateral = FMath::FInterpTo(Lateral, 0.f, DeltaTime, T->Grip);
	}

	Velocity = Fwd * Forward + Right * Lateral;
	Velocity.Z = 0.f;

	// --- Move, keeping a constant hover height ---
	const FVector OldLocation = UpdatedComponent->GetComponentLocation();
	FVector Delta = Velocity * DeltaTime;
	Delta.Z = T->HoverHeight - OldLocation.Z;

	FHitResult Hit(1.f);
	SafeMoveUpdatedComponent(Delta, Rot.Quaternion(), true, Hit);

	if (Hit.IsValidBlockingHit())
	{
		const FVector PreVelocity = Velocity;
		FVector N = Hit.Normal.GetSafeNormal2D();
		if (N.IsNearlyZero())
		{
			N = -Velocity.GetSafeNormal2D();
		}
		const float Into = FVector::DotProduct(Velocity, N);
		if (Into < 0.f)
		{
			const bool bLooseProp = Hit.GetComponent() && Hit.GetComponent()->IsSimulatingPhysics();
			const float Restitution = bLooseProp ? 0.1f : T->BounceRestitution;
			Velocity -= (1.f + Restitution) * Into * N * (bLooseProp ? 0.6f : 1.f);
		}
		if (Rider)
		{
			Rider->OnBroomBump(Hit, PreVelocity);
		}
		SlideAlongSurface(Delta, 1.f - Hit.Time, N, Hit, true);
	}
}

// ---------------------------------------------------------------------------------------------

void FSavedMove_PABBroom::Clear()
{
	Super::Clear();
	bSavedAccel = bSavedModifier = false;
}

uint8 FSavedMove_PABBroom::GetCompressedFlags() const
{
	uint8 Result = Super::GetCompressedFlags();
	if (bSavedAccel) { Result |= FLAG_Custom_0; }
	if (bSavedModifier) { Result |= FLAG_Custom_3; }
	return Result;
}

bool FSavedMove_PABBroom::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const
{
	const FSavedMove_PABBroom* Other = static_cast<const FSavedMove_PABBroom*>(NewMove.Get());
	if (bSavedAccel != Other->bSavedAccel || bSavedModifier != Other->bSavedModifier)
	{
		return false;
	}
	// Steering depends on control rotation; never combine moves that turned.
	if (!FMath::IsNearlyEqual(SavedControlRotation.Yaw, Other->SavedControlRotation.Yaw, 0.5f))
	{
		return false;
	}
	return Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
}

void FSavedMove_PABBroom::SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);
	if (const UPABBroomMovementComponent* Move = Cast<UPABBroomMovementComponent>(C->GetCharacterMovement()))
	{
		bSavedAccel = Move->bWantsAccel;
		bSavedModifier = Move->bWantsModifier;
	}
}

FSavedMovePtr FNetworkPredictionData_Client_PABBroom::AllocateNewMove()
{
	return FSavedMovePtr(new FSavedMove_PABBroom());
}
