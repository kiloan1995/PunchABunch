// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/PABTypes.h"
#include "PABRider.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPABBroomMovementComponent;
class UPABGadgetComponent;
class UPABGadget_Magnet;
class UPABGadget_Glove;
class UPABGadget_Lance;
class UPABParticles;
class APABPlayerState;

/** A chubby wizard on a sparking broom. */
UCLASS()
class PUNCHABUNCH_API APABRider : public ACharacter
{
	GENERATED_BODY()

public:
	APABRider(const FObjectInitializer& ObjectInitializer);

	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPABBroomMovementComponent* GetBroomMovement() const { return BroomMovement; }

	// ---------------- Input (called by the local player controller) ----------------
	void SetThrottle(bool bAccel);
	void SetBoost(bool bBoost);
	void GadgetInput(bool bPrimary, bool bPressed);

	// ---------------- State queries ----------------
	EPABGadget GetCurrentGadgetType() const;
	UPABGadgetComponent* GetGadget(EPABGadget Type) const;
	UPABGadgetComponent* GetActiveGadget() const { return GetGadget(GetCurrentGadgetType()); }
	bool IsDead() const { return bDead; }
	bool IsAlive() const { return !bDead; }
	bool IsInvulnerable() const;
	bool IsMovementFrozen() const;
	bool IsModifierActive() const;
	float GetOutOfBoundsAlpha() const { return OOBAlpha; }
	int32 GetThornHits() const { return ThornHits; }
	APABPlayerState* GetPABPlayerState() const;
	FLinearColor GetHouseColor() const;
	void GetModifierMultipliers(float& OutSpeedMul, float& OutTurnMul) const;

	// ---------------- Server gameplay ----------------
	/** Server: push this rider. Instigator gets kill credit for a while. */
	void ApplyKnockback(FVector Impulse, APABRider* InstigatorRider);
	APABPlayerState* GetRecentAttacker() const;
	void SetDead(bool bNewDead);
	void Respawn(const FTransform& SpawnTransform);
	/** Server: count a bramble touch; returns the new count. */
	int32 AddThornHit();
	void OnBroomBump(const FHitResult& Hit, const FVector& PreVelocity);
	/** Server: teleport keeping speed, used by portals. */
	void PortalTeleport(const FVector& Location, const FRotator& Rotation);
	float PortalImmuneUntil = 0.f;

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastGadgetFX(EPABGadget Gadget, uint8 Code, float Value);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPoof(FVector_NetQuantize Location);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastHitFlash();

	// Visual parts (public so gadgets can animate them).
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<USceneComponent> VisualRoot;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<USceneComponent> GadgetMagnetRoot;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<USceneComponent> GadgetGloveRoot;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<USceneComponent> GadgetLanceRoot;

	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> MagnetOrb;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UPABParticles> MagnetField;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UPABParticles> GadgetBurst;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> GloveSpring;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> GloveFist;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<USceneComponent> LancePivot;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> LanceTip;

	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> MagnetOrbMat;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> GloveFistMat;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LanceTipMat;

protected:
	UFUNCTION(Server, Reliable)
	void ServerGadgetInput(bool bPrimary, bool bPressed);

	UFUNCTION(Client, Reliable)
	void ClientKnockback(FVector Impulse);

	UFUNCTION(Client, Reliable)
	void ClientRespawned(FVector Location, FRotator Rotation);

	UFUNCTION(Client, Reliable)
	void ClientTeleported(FVector Location, FRotator Rotation, FVector NewVelocity);

	UFUNCTION()
	void OnRep_Dead();

	void HandleGadgetInput(bool bPrimary, bool bPressed);
	void ServerTickOutOfBounds(float DeltaSeconds);
	void UpdateVisuals(float DeltaSeconds);
	void ApplyHouseColor();
	void BuildMaterials();
	float GetServerTime() const;

	UPROPERTY(VisibleAnywhere, Category = "Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, Category = "Camera") TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> EyeL;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> EyeR;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> HatBrim;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> HatCone;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> HatStar;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> BroomStick;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> BroomBristles;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> MagnetWand;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> LanceShaft;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UStaticMeshComponent> LanceGuard;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UPABParticles> SparkTrail;
	UPROPERTY(VisibleAnywhere, Category = "Visual") TObjectPtr<UPABParticles> BoostFlare;

	UPROPERTY(VisibleAnywhere, Category = "Gadgets") TObjectPtr<UPABGadget_Magnet> MagnetGadget;
	UPROPERTY(VisibleAnywhere, Category = "Gadgets") TObjectPtr<UPABGadget_Glove> GloveGadget;
	UPROPERTY(VisibleAnywhere, Category = "Gadgets") TObjectPtr<UPABGadget_Lance> LanceGadget;

	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> RobeMat;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> HatMat;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> StarMat;

	UPROPERTY(Transient) TObjectPtr<UPABBroomMovementComponent> BroomMovement;

	UPROPERTY(ReplicatedUsing = OnRep_Dead) bool bDead = false;
	UPROPERTY(Replicated) float InvulnerableUntil = 0.f;
	UPROPERTY(Replicated) float OOBAlpha = 0.f;
	UPROPERTY(Replicated) bool bModifierActiveRep = false;
	UPROPERTY(Replicated) int32 ThornHits = 0;

	// Server only
	TWeakObjectPtr<APABPlayerState> LastAttacker;
	float LastAttackTime = -100.f;
	float OOBTime = 0.f;
	float BumpCooldownUntil = 0.f;

	// Cosmetic
	int32 AppliedColorIndex = -1;
	bool bOOBTinted = false;
	EPABGadget ShownGadget = EPABGadget::MAX;
	float VisualYawRate = 0.f;
	float LastYaw = 0.f;
	float HitFlashTime = 0.f;
	float PoofDelayedHide = 0.f;
	bool bWasBoosting = false;
};
