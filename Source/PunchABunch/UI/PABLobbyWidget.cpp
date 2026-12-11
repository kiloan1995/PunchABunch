// Copyright Punch A Bunch.
#include "UI/PABLobbyWidget.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Core/PABAssets.h"
#include "Core/PABLobby.h"
#include "Core/PABPlayerState.h"
#include "Engine/Texture2D.h"
#include "FX/PABAudio.h"
#include "UI/PABMenuSubsystem.h"
#include "UI/PABOptionsWidget.h"
#include "UI/PABRowWidgets.h"
#include "UI/PABWidgets.h"

// ============================================================================ Shared

APABLobbyPlayerController* UPABLobbyWidget::GetPC() const
{
	return GetOwningPlayer<APABLobbyPlayerController>();
}

void UPABLobbyWidget::BindAction(UPABButton* Button, TFunction<void(APABLobbyPlayerController*)> Action)
{
	Button->OnClickedNative.AddWeakLambda(this, [this, Action = MoveTemp(Action)]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { Action(PC); }
	});
}

void UPABLobbyWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BindAction(LeaveButton, [](APABLobbyPlayerController* PC) { PC->LeaveLobby(); });
	SettingsButton->OnClickedNative.AddWeakLambda(this, [this]() { OpenOptions(); });
	BindAction(ColorPrev, [](APABLobbyPlayerController* PC) { PC->ServerCycleColor(-1); });
	BindAction(ColorNext, [](APABLobbyPlayerController* PC) { PC->ServerCycleColor(1); });
	FillRows();
}

void UPABLobbyWidget::FillRows()
{
	// Rows placed in the designer are used as they are; the list is topped up to MaxRows with RowClass.
	for (int32 i = 0; i < PlayerList->GetChildrenCount(); ++i)
	{
		if (UPABLobbyPlayerRow* Row = Cast<UPABLobbyPlayerRow>(PlayerList->GetChildAt(i)))
		{
			Rows.Add(Row);
		}
	}
	while (RowClass && Rows.Num() < MaxRows)
	{
		UPABLobbyPlayerRow* Row = CreateWidget<UPABLobbyPlayerRow>(this, RowClass);
		PlayerList->AddChild(Row);
		Rows.Add(Row);
	}
}

void UPABLobbyWidget::SetThumbnail(UTexture2D* Texture)
{
	if (!Texture)
	{
		Thumb->SetVisibility(ESlateVisibility::Hidden);
		return;
	}
	FSlateBrush Brush = Thumb->GetBrush(); // keeps the designed size, shape and frame
	Brush.SetResourceObject(Texture);
	const float Aspect = Brush.ImageSize.Y > 0.f ? Brush.ImageSize.X / Brush.ImageSize.Y : 16.f / 9.f;
	const float Frac = FMath::Clamp(Aspect / (16.f / 9.f), 0.05f, 1.f);
	Brush.SetUVRegion(FBox2f(FVector2f(0.5f - Frac * 0.5f, 0.f), FVector2f(0.5f + Frac * 0.5f, 1.f)));
	Thumb->SetBrush(Brush);
	Thumb->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UPABLobbyWidget::OpenOptions()
{
	const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
	UPABMenuSubsystem* Menus = GetMenus();
	if (Assets && Menus)
	{
		Menus->PushMenu(Assets->OptionsWidget);
	}
}

void UPABLobbyWidget::UpdateLobby()
{
	const APABLobbyGameState* GS = GetWorld() ? GetWorld()->GetGameState<APABLobbyGameState>() : nullptr;
	APABLobbyPlayerController* PC = GetPC();
	const APABPlayerState* Me = PC ? PC->GetPlayerState<APABPlayerState>() : nullptr;
	if (!GS || !Me)
	{
		return;
	}

	TArray<const APABPlayerState*> Players;
	int32 Waiting = 0;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (const APABPlayerState* P = Cast<APABPlayerState>(PS))
		{
			Players.Add(P);
			if (!P->bIsHost && !P->bReady) { Waiting++; }
		}
	}
	// Host first, then in join order.
	Players.StableSort([](const APABPlayerState& A, const APABPlayerState& B) { return A.bIsHost && !B.bIsHost; });
	for (int32 i = 0; i < Rows.Num(); ++i)
	{
		const APABPlayerState* P = Players.IsValidIndex(i) ? Players[i] : nullptr;
		Rows[i]->SetPlayer(P, P == Me);
	}
	SetPlayersHeading(FText::Format(NSLOCTEXT("PAB", "LobbyPlayers", "Players ({0}/{1})"), Players.Num(), MaxRows));

	ColorSwatch->SetBrushColor(PAB::GetHouseColor(Me->ColorIndex));
	ColorName->SetText(FText::FromString(PAB::GetHouseName(Me->ColorIndex)));

	// Arena (server-driven)
	const FPABMatchSettings& S = GS->Settings;
	const TArray<FPABArenaInfo> Arenas = PAB::GetArenas();
	const bool bFixedArena = Arenas.IsValidIndex(S.ArenaIndex);
	const FString ArenaName = bFixedArena ? Arenas[S.ArenaIndex].Name : FString(TEXT("Random Arenas"));
	ArenaTitle->SetText(FText::FromString(ArenaName));
	UTexture2D* NewThumb = bFixedArena ? Arenas[S.ArenaIndex].Thumbnail : RandomArenaThumbnail.Get();
	if (!bThumbSet || NewThumb != ShownThumb)
	{
		bThumbSet = true;
		ShownThumb = NewThumb;
		SetThumbnail(NewThumb);
	}
	UpdateRole(*GS, *Me, ArenaName, bFixedArena, Waiting);
}

// ============================================================================ Host

void UPABLobbyHostWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BindAction(ArenaPrev, [](APABLobbyPlayerController* PC) { PC->ServerChangeSetting(EPABLobbySetting::Arena, -1); });
	BindAction(ArenaNext, [](APABLobbyPlayerController* PC) { PC->ServerChangeSetting(EPABLobbySetting::Arena, 1); });
	BindAction(StartButton, [](APABLobbyPlayerController* PC) { PC->ServerStartMatch(); });
	TArray<FString> Lives;
	for (int32 i = 1; i <= 5; ++i)
	{
		Lives.Add(FString::FromInt(i));
	}
	LivesSelector->SetOptions(Lives, 0);
	LivesSelector->OnStep = [this](int32 Dir) { if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerChangeSetting(EPABLobbySetting::Lives, Dir); } };
	TArray<FString> Speeds;
	for (const float Speed : PAB::GetSpeedOptions())
	{
		Speeds.Add(PAB::GetSpeedName(Speed));
	}
	SpeedSelector->SetOptions(Speeds, 0);
	SpeedSelector->OnStep = [this](int32 Dir) { if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerChangeSetting(EPABLobbySetting::Speed, Dir); } };
}

void UPABLobbyHostWidget::SetPlayersHeading(const FText& Heading)
{
	PlayersHeading->SetText(Heading);
}

void UPABLobbyHostWidget::UpdateRole(const APABLobbyGameState& GS, const APABPlayerState& Me, const FString& ArenaName, bool bFixedArena, int32 Waiting)
{
	const FPABMatchSettings& S = GS.Settings;
	ArenaValue->SetText(FText::FromString(bFixedArena ? ArenaName : FString(TEXT("Random order"))));
	LivesSelector->SetIndex(FMath::Clamp(S.LivesPerRound - 1, 0, 4));
	SpeedSelector->SetIndex(PAB::GetSpeedOptionIndex(S.SpeedMultiplier));
	const bool bEditable = !GS.bStarting;
	LivesSelector->SetArrowsEnabled(bEditable);
	SpeedSelector->SetArrowsEnabled(bEditable);
	ArenaPrev->SetButtonEnabled(bEditable);
	ArenaNext->SetButtonEnabled(bEditable);
	StartButton->SetButtonEnabled(Waiting == 0 && !GS.bStarting);
	StartButton->SetCaption(GS.bStarting ? TEXT("Flying off...") : TEXT("Start Game"));
}

// ============================================================================ Client

void UPABLobbyClientWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BindAction(ReadyButton, [this](APABLobbyPlayerController* PC)
	{
		if (const APABPlayerState* PS = PC->GetPlayerState<APABPlayerState>())
		{
			PC->ServerSetReady(!PS->bReady);
			PABAudio::Play(this, EPABSfx::Ready);
		}
	});
}

void UPABLobbyClientWidget::SetPlayersHeading(const FText& Heading)
{
	PlayersPlaque->SetCaption(Heading);
}

void UPABLobbyClientWidget::UpdateRole(const APABLobbyGameState& GS, const APABPlayerState& Me, const FString& ArenaName, bool bFixedArena, int32 Waiting)
{
	const FPABMatchSettings& S = GS.Settings;
	RoundsValue->SetText(FText::AsNumber(FMath::Max(1, S.Rounds)));
	LivesValue->SetText(FText::AsNumber(S.LivesPerRound));
	SpeedValue->SetText(FText::FromString(PAB::GetSpeedName(S.SpeedMultiplier)));
	if (Me.bReady != bLastReady)
	{
		bLastReady = Me.bReady;
		ReadyButton->SetKind(Me.bReady ? EPABButtonKind::Secondary : EPABButtonKind::Primary);
		ReadyButton->SetCaption(Me.bReady ? TEXT("Not ready") : TEXT("I'm ready!"));
	}
}
