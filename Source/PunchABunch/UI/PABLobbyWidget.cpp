// Copyright Punch A Bunch.
#include "UI/PABLobbyWidget.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Core/PABLobby.h"
#include "Core/PABPlayerState.h"
#include "Engine/Texture2D.h"
#include "FX/PABAudio.h"
#include "UI/PABOptionsWidget.h"
#include "UI/PABRowWidgets.h"
#include "UI/PABWidgets.h"

APABLobbyPlayerController* UPABLobbyWidget::GetPC() const
{
	return GetOwningPlayer<APABLobbyPlayerController>();
}

void UPABLobbyWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	auto Bind = [this](UPABButton* Button, TFunction<void(APABLobbyPlayerController*)> Action)
	{
		Button->OnClickedNative.AddWeakLambda(this, [this, Action]()
		{
			if (APABLobbyPlayerController* PC = GetPC()) { Action(PC); }
		});
	};

	// Host
	Bind(HostBackButton, [](APABLobbyPlayerController* PC) { PC->LeaveLobby(); });
	HostSettingsButton->OnClickedNative.AddWeakLambda(this, [this]() { ShowOptions(true); });
	Bind(ArenaPrev, [](APABLobbyPlayerController* PC) { PC->ServerChangeSetting(EPABLobbySetting::Arena, -1); });
	Bind(ArenaNext, [](APABLobbyPlayerController* PC) { PC->ServerChangeSetting(EPABLobbySetting::Arena, 1); });
	Bind(HostColorPrev, [](APABLobbyPlayerController* PC) { PC->ServerCycleColor(-1); });
	Bind(HostColorNext, [](APABLobbyPlayerController* PC) { PC->ServerCycleColor(1); });
	Bind(StartButton, [](APABLobbyPlayerController* PC) { PC->ServerStartMatch(); });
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

	// Client
	Bind(ReadyButton, [this](APABLobbyPlayerController* PC)
	{
		if (const APABPlayerState* PS = PC->GetPlayerState<APABPlayerState>())
		{
			PC->ServerSetReady(!PS->bReady);
			PABAudio::Play(this, EPABSfx::Ready);
		}
	});
	ClientSettingsButton->OnClickedNative.AddWeakLambda(this, [this]() { ShowOptions(true); });
	Bind(LeaveButton, [](APABLobbyPlayerController* PC) { PC->LeaveLobby(); });
	Bind(ClientColorPrev, [](APABLobbyPlayerController* PC) { PC->ServerCycleColor(-1); });
	Bind(ClientColorNext, [](APABLobbyPlayerController* PC) { PC->ServerCycleColor(1); });

	FillRows(HostPlayerList, HostRowClass, HostRows);
	FillRows(ClientPlayerList, ClientRowClass, ClientRows);
	HostLayer->SetVisibility(ESlateVisibility::Collapsed);
	ClientLayer->SetVisibility(ESlateVisibility::Collapsed);
	SetTip(0);

	Options->OnBack = [this]() { ShowOptions(false); };
	ApplyOptions(false);
}

void UPABLobbyWidget::FillRows(UPanelWidget* List, TSubclassOf<UPABLobbyPlayerRow> RowClass, TArray<TObjectPtr<UPABLobbyPlayerRow>>& OutRows)
{
	// Rows placed in the designer are used as they are; the list is topped up to MaxRows with RowClass.
	for (int32 i = 0; i < List->GetChildrenCount(); ++i)
	{
		if (UPABLobbyPlayerRow* Row = Cast<UPABLobbyPlayerRow>(List->GetChildAt(i)))
		{
			OutRows.Add(Row);
		}
	}
	while (RowClass && OutRows.Num() < MaxRows)
	{
		UPABLobbyPlayerRow* Row = CreateWidget<UPABLobbyPlayerRow>(this, RowClass);
		List->AddChild(Row);
		OutRows.Add(Row);
	}
}

void UPABLobbyWidget::SetThumbnail(UImage* Image, UTexture2D* Texture)
{
	if (!Texture)
	{
		Image->SetVisibility(ESlateVisibility::Hidden);
		return;
	}
	FSlateBrush Brush = Image->GetBrush(); // keeps the designed size, shape and frame
	Brush.SetResourceObject(Texture);
	const float Aspect = Brush.ImageSize.Y > 0.f ? Brush.ImageSize.X / Brush.ImageSize.Y : 16.f / 9.f;
	const float Frac = FMath::Clamp(Aspect / (16.f / 9.f), 0.05f, 1.f);
	Brush.SetUVRegion(FBox2f(FVector2f(0.5f - Frac * 0.5f, 0.f), FVector2f(0.5f + Frac * 0.5f, 1.f)));
	Image->SetBrush(Brush);
	Image->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UPABLobbyWidget::ShowOptions(bool bShow)
{
	SwitchMenu([this, bShow]() { ApplyOptions(bShow); });
}

void UPABLobbyWidget::ApplyOptions(bool bShow)
{
	MainLayer->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	Options->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (bShow)
	{
		Options->Refresh();
	}
}

void UPABLobbyWidget::SetTip(int32 Index)
{
	TipIndex = Index;
	const FText Tip = Tips.IsValidIndex(Index) ? Tips[Index] : FText::GetEmpty();
	HostTip->SetText(Tip);
	ClientTip->SetText(Tip);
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
	const bool bHost = Me->bIsHost;
	HostLayer->SetVisibility(bHost ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	ClientLayer->SetVisibility(bHost ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);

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

	const TArray<TObjectPtr<UPABLobbyPlayerRow>>& Rows = bHost ? HostRows : ClientRows;
	for (int32 i = 0; i < Rows.Num(); ++i)
	{
		const APABPlayerState* P = Players.IsValidIndex(i) ? Players[i] : nullptr;
		Rows[i]->SetPlayer(P, P == Me);
	}
	const FText Heading = FText::Format(NSLOCTEXT("PAB", "LobbyPlayers", "Players ({0}/{1})"), Players.Num(), MaxRows);
	HostPlayersHeading->SetText(Heading);
	ClientPlayersPlaque->SetCaption(Heading);

	const FLinearColor MyColor = PAB::GetHouseColor(Me->ColorIndex);
	const FText MyColorName = FText::FromString(PAB::GetHouseName(Me->ColorIndex));
	(bHost ? HostColorSwatch : ClientColorSwatch)->SetBrushColor(MyColor);
	(bHost ? HostColorName : ClientColorName)->SetText(MyColorName);

	// Arena and rules (server-driven)
	const FPABMatchSettings& S = GS->Settings;
	const TArray<FPABArenaInfo> Arenas = PAB::GetArenas();
	const bool bFixedArena = Arenas.IsValidIndex(S.ArenaIndex);
	const FString ArenaName = bFixedArena ? Arenas[S.ArenaIndex].Name : FString(TEXT("Random Arenas"));
	(bHost ? HostArenaTitle : ClientArenaTitle)->SetText(FText::FromString(ArenaName));
	UTexture2D* Thumb = bFixedArena ? Arenas[S.ArenaIndex].Thumbnail : RandomArenaThumbnail.Get();
	if (Thumb != ShownThumb)
	{
		ShownThumb = Thumb;
		SetThumbnail(HostThumb, Thumb);
		SetThumbnail(ClientThumb, Thumb);
	}
	const int32 Rounds = FMath::Max(1, S.Rounds);
	UTextBlock* StatusText = bHost ? HostStatus : ClientStatus;
	if (bHost)
	{
		ArenaValue->SetText(FText::FromString(bFixedArena ? ArenaName : FString(TEXT("Random order"))));
		LivesSelector->SetIndex(FMath::Clamp(S.LivesPerRound - 1, 0, 4));
		SpeedSelector->SetIndex(PAB::GetSpeedOptionIndex(S.SpeedMultiplier));
		const bool bEditable = !GS->bStarting;
		LivesSelector->SetArrowsEnabled(bEditable);
		SpeedSelector->SetArrowsEnabled(bEditable);
		ArenaPrev->SetButtonEnabled(bEditable);
		ArenaNext->SetButtonEnabled(bEditable);
		HostRoundsText->SetText(FText::FromString(FString::Printf(TEXT("%d rounds, %d %s each"), Rounds, S.LivesPerRound, S.LivesPerRound == 1 ? TEXT("life") : TEXT("lives"))));

		StartButton->SetButtonEnabled(Waiting == 0 && !GS->bStarting);
		StartButton->SetCaption(GS->bStarting ? TEXT("Flying off...") : TEXT("Start Game"));
		StatusText->SetText(FText::FromString(GS->bStarting ? TEXT("Flying off to the arena...")
			: Waiting > 0 ? FString::Printf(TEXT("Waiting for %d wizard%s to get ready..."), Waiting, Waiting == 1 ? TEXT("") : TEXT("s"))
			: Players.Num() < 2 ? TEXT("Waiting for players...")
			: TEXT("Everyone is ready!")));
	}
	else
	{
		ClientRoundsValue->SetText(FText::AsNumber(Rounds));
		ClientLivesValue->SetText(FText::AsNumber(S.LivesPerRound));
		ClientSpeedValue->SetText(FText::FromString(PAB::GetSpeedName(S.SpeedMultiplier)));
		if (Me->bReady != bLastReady)
		{
			bLastReady = Me->bReady;
			ReadyButton->SetKind(Me->bReady ? EPABButtonKind::Secondary : EPABButtonKind::Primary);
			ReadyButton->SetCaption(Me->bReady ? TEXT("Not ready") : TEXT("I'm ready!"));
		}
		StatusText->SetText(FText::FromString(GS->bStarting ? TEXT("Flying off to the arena...")
			: Me->bReady ? TEXT("Waiting for the host to start...")
			: TEXT("Get ready, wizard!")));
	}

	// Rotating tips
	TipTimer += GetWorld()->GetDeltaSeconds();
	if (TipTimer > TipInterval && Tips.Num() > 0)
	{
		TipTimer = 0.f;
		SetTip((TipIndex + 1) % Tips.Num());
	}
}
