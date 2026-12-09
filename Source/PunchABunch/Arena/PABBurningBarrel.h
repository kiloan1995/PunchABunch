// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PABBurningBarrel.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UPABParticles;
class APABPlayerState;
class APABRider;

/**
 * Burning barrel: a physics prop that can be bumped, punched, pulled and rolled around (and off the
 * island). As soon as a wizard touches it or anything hits it (gadgets, other explosions) it starts
 * burning for BarrelFuseMin..Max seconds, showing its blast radius on the floor, then explodes:
 * everyone inside the blast radius is popped, riders and barrels a bit further out get shoved.
 * The wizard who lit it gets the knockout credit. Reappears at its start spot after BarrelRespawnTime.
 */
UCLASS()
class PUNCHABUNCH_API APABBurningBarrel : public AActor
{
	GENERATED_BODY()

public:
	APABBurningBarrel();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: light the fuse (no effect if already burning or gone). FuseOverride < 0 = random fuse. */
	void Ignite(APABPlayerState* By, float FuseOverride = -1.f);
	/** Server: shove the barrel (velocity change, cm/s). */
	void Shove(const FVector& VelocityChange, const FVector& AtLocation = FVector::ZeroVector);
	/** Server: back to an intact, unlit barrel at its start spot. */
	void ResetBarrel();

	bool IsActive() const { return !bGone; }
	bool CanIgnite() const { return !bGone && BurnEndTime <= 0.f; }
	bool IsBurning() const { return !bGone && BurnEndTime > 0.f; }

protected:
	void BuildVisuals();
	void Explode();
	void Vanish();
	float ServerNow() const;
	void ServerTickTouches();

	UFUNCTION() void OnRep_State();
	UFUNCTION(NetMulticast, Reliable) void MulticastExplode();
	UFUNCTION(NetMulticast, Unreliable) void MulticastIgnite();

	/** Server time when it explodes (0 = not lit). */
	UPROPERTY(ReplicatedUsing = OnRep_State) float BurnEndTime = 0.f;
	UPROPERTY(ReplicatedUsing = OnRep_State) float BurnDuration = 0.f;
	/** Exploded or fell off the island; waiting to respawn. */
	UPROPERTY(ReplicatedUsing = OnRep_State) bool bGone = false;

	/** Physics body (the barrel itself). */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Trigger;
	/** Unscaled holder for the decorative parts (rolls with the body). */
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> VisualRoot;
	/** Floor ring showing the blast radius; stays flat under the barrel. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> WarningRing;

	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> BodyMat;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> RingMat;
	UPROPERTY(Transient) TObjectPtr<UPABParticles> Flames;
	UPROPERTY(Transient) TObjectPtr<UPABParticles> Embers;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> FireLight;

	TWeakObjectPtr<APABPlayerState> Igniter;
	TMap<TWeakObjectPtr<APABRider>, float> TouchCooldowns;
	FTransform HomeTransform;
	float RespawnAt = 0.f;
	float SizzleTimer = 0.f;
	float FlashTime = 10.f;
};
