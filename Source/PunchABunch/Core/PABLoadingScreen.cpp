// Copyright Punch A Bunch.
#include "Core/PABLoadingScreen.h"

#include "Core/PABTuning.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Core/PABAssets.h"
#include "UI/PABLoadingScreenWidget.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogPABLoading, Log, All);

namespace
{
	/** Above every menu and HUD layer, below the perf readout (10000). */
	constexpr int32 LoadingScreenZOrder = 9000;
	/** Longest frame the fades advance by, so a load hitch can't skip a fade (real time down to 10 fps). */
	constexpr float MaxLoadingStep = 0.1f;
	/** If no new map reports in by then (failed travel), the loading screen ends anyway. */
	constexpr float GiveUpTime = 60.f;
}

UPABLoadingScreenSubsystem* UPABLoadingScreenSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UPABLoadingScreenSubsystem>() : nullptr;
}

void UPABLoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TravelStartHandle = FWorldDelegates::OnSeamlessTravelStart.AddUObject(this, &UPABLoadingScreenSubsystem::HandleSeamlessTravelStart);
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UPABLoadingScreenSubsystem::HandlePostLoadMap);
}

void UPABLoadingScreenSubsystem::Deinitialize()
{
	FWorldDelegates::OnSeamlessTravelStart.Remove(TravelStartHandle);
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
	if (TickHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
		TickHandle.Reset();
	}
	RemoveFromViewport();
	Widget = nullptr;
	SlateWidget.Reset();
	Stage = EStage::Hidden;
	Super::Deinitialize();
}

void UPABLoadingScreenSubsystem::HandleSeamlessTravelStart(UWorld* World, const FString& MapName)
{
	if (World && World->GetGameInstance() == GetGameInstance())
	{
		Begin(World);
	}
}

void UPABLoadingScreenSubsystem::HandlePostLoadMap(UWorld* World)
{
	// A hard map load (e.g. back to the menu after a lost connection) clears the viewport: put the screen back.
	if (IsActive() && World && World->GetGameInstance() == GetGameInstance())
	{
		AddToViewport();
	}
}

void UPABLoadingScreenSubsystem::Begin(UWorld* InLeavingWorld)
{
	LeavingWorld = InLeavingWorld;
	bWorldReady = false;
	HoldTime = 0.f;
	if (Stage == EStage::Hidden)
	{
		Opacity = 0.f;
	}
	// Already shown (e.g. a travel right after the last one): fade the image back in from where it is.
	Stage = Opacity >= 1.f ? EStage::Holding : EStage::FadingIn;
	if (UPABLoadingScreenWidget* W = GetOrCreateWidget())
	{
		W->UpdateLoading(Opacity, 0.f);
	}
	AddToViewport();
	if (!TickHandle.IsValid())
	{
		TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UPABLoadingScreenSubsystem::Tick));
	}
	UE_LOG(LogPABLoading, Log, TEXT("Loading screen: travel from %s"), InLeavingWorld ? *InLeavingWorld->GetMapName() : TEXT("?"));
}

void UPABLoadingScreenSubsystem::NotifyWorldReady(UWorld* World)
{
	if (!IsActive() || bWorldReady || !World || World == LeavingWorld.Get() || World->IsInSeamlessTravel())
	{
		return;
	}
	bWorldReady = true;
	UE_LOG(LogPABLoading, Log, TEXT("Loading screen: %s is ready"), *World->GetMapName());
}

bool UPABLoadingScreenSubsystem::Tick(float DeltaTime)
{
	const UPABTuning* T = UPABTuning::Get();
	const float Step = FMath::Min(DeltaTime, MaxLoadingStep);
	const float FadeRate = T->LoadingFadeTime > 0.f ? Step / T->LoadingFadeTime : 1.f;
	switch (Stage)
	{
	case EStage::FadingIn:
		Opacity = FMath::Min(1.f, Opacity + FadeRate);
		if (Opacity >= 1.f)
		{
			Stage = EStage::Holding;
			HoldTime = 0.f;
		}
		break;
	case EStage::Holding:
		HoldTime += Step;
		if ((bWorldReady && HoldTime >= T->LoadingMinImageTime) || HoldTime >= GiveUpTime)
		{
			UE_CLOG(!bWorldReady, LogPABLoading, Warning, TEXT("Loading screen: no map reported ready in %.0f s, closing it"), GiveUpTime);
			Stage = EStage::FadingOut;
		}
		break;
	case EStage::FadingOut:
		Opacity = FMath::Max(0.f, Opacity - FadeRate);
		if (Opacity <= 0.f)
		{
			Finish();
			return false; // ticker removed
		}
		break;
	default:
		break;
	}
	if (Widget)
	{
		Widget->UpdateLoading(Opacity, Step);
	}
	return true;
}

void UPABLoadingScreenSubsystem::Finish()
{
	Stage = EStage::Hidden;
	Opacity = 0.f;
	TickHandle.Reset();
	RemoveFromViewport();
	UE_LOG(LogPABLoading, Log, TEXT("Loading screen: removed"));
}

UPABLoadingScreenWidget* UPABLoadingScreenSubsystem::GetOrCreateWidget()
{
	if (!Widget)
	{
		const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
		if (TSubclassOf<UPABLoadingScreenWidget> Class = Assets ? Assets->LoadingScreenWidget : nullptr)
		{
			// Owned by the game instance, not a world, so travel doesn't tear it down.
			Widget = CreateWidget<UPABLoadingScreenWidget>(GetGameInstance(), Class);
		}
		UE_CLOG(!Widget, LogPABLoading, Warning, TEXT("Loading screen: no LoadingScreenWidget in the asset library, nothing is shown"));
	}
	if (Widget && !SlateWidget.IsValid())
	{
		SlateWidget = Widget->TakeWidget();
	}
	return Widget;
}

void UPABLoadingScreenSubsystem::AddToViewport()
{
	UGameViewportClient* Viewport = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	if (Viewport && SlateWidget.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(SlateWidget.ToSharedRef());
		Viewport->AddViewportWidgetContent(SlateWidget.ToSharedRef(), LoadingScreenZOrder);
	}
}

void UPABLoadingScreenSubsystem::RemoveFromViewport()
{
	UGameViewportClient* Viewport = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	if (Viewport && SlateWidget.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(SlateWidget.ToSharedRef());
	}
}
