// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PABHazards.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPABParticles;
class APABRider;

/** Shared base: a solid core plus a slightly larger trigger checked on the server every tick. */
UCLASS(Abstract)
class PUNCHABUNCH_API APABHazardBase : public AActor
{
	GENERATED_BODY()

public:
	APABHazardBase();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BuildVisuals() {}
	virtual void OnRiderTouch(APABRider* Rider) {}
	virtual float GetTouchCooldown() const { return 0.4f; }
	FVector AwayFrom(const AActor* Other) const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Core;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Trigger;

	TMap<TWeakObjectPtr<APABRider>, float> TouchCooldowns;
	bool bBuilt = false;
	float FXTime = 10.f;
};

/** Prickly bramble: bounces you back; the 3rd prick in one life pops you. */
UCLASS()
class PUNCHABUNCH_API APABBramble : public APABHazardBase
{
	GENERATED_BODY()
public:
	APABBramble();
	virtual void Tick(float DeltaSeconds) override;
	UFUNCTION(NetMulticast, Unreliable) void MulticastPrick(FVector_NetQuantize Where, int32 Count);
protected:
	virtual void BuildVisuals() override;
	virtual void OnRiderTouch(APABRider* Rider) override;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> BerryMat;
	UPROPERTY(Transient) TObjectPtr<USceneComponent> Wobble;
};

/** Bouncy toadstool: flings riders away hard. Great for combos. */
UCLASS()
class PUNCHABUNCH_API APABToadstool : public APABHazardBase
{
	GENERATED_BODY()
public:
	APABToadstool();
	virtual void Tick(float DeltaSeconds) override;
	UFUNCTION(NetMulticast, Unreliable) void MulticastBoing();
protected:
	virtual void BuildVisuals() override;
	virtual void OnRiderTouch(APABRider* Rider) override;
	virtual float GetTouchCooldown() const override { return 0.3f; }
	UPROPERTY(Transient) TObjectPtr<USceneComponent> Cap;
};

/** Portal: teleports to its fixed Destination portal, keeping your speed, leaving along the exit's forward. */
UCLASS()
class PUNCHABUNCH_API APABPortal : public APABHazardBase
{
	GENERATED_BODY()
public:
	APABPortal();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal") TObjectPtr<APABPortal> Destination;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal") FLinearColor PortalColor = FLinearColor(0.2f, 0.9f, 1.f);

	FVector GetExitLocation() const;
	UFUNCTION(NetMulticast, Unreliable) void MulticastWhoosh();
protected:
	virtual void BuildVisuals() override;
	virtual void OnRiderTouch(APABRider* Rider) override;
	virtual float GetTouchCooldown() const override { return 0.2f; }
	UPROPERTY(Transient) TObjectPtr<USceneComponent> Spinner;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> DiscMat;
};
