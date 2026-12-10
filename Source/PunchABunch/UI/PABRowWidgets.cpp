// Copyright Punch A Bunch.
#include "UI/PABRowWidgets.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Core/PABPlayerState.h"
#include "Core/PABTypes.h"

namespace
{
	void Show(UWidget* W, bool bShow, ESlateVisibility Hidden = ESlateVisibility::Collapsed)
	{
		if (W)
		{
			W->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : Hidden);
		}
	}
}

// ------------------------------------------------------------------------------- Lobby row

void UPABLobbyPlayerRow::SetPlayer(const APABPlayerState* P, bool bMe)
{
	if (bHideWhenEmpty)
	{
		SetVisibility(P ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	Show(Portrait, P != nullptr);
	Show(Empty, P == nullptr);
	if (!P)
	{
		if (Name)
		{
			Name->SetText(EmptyText);
			Name->SetColorAndOpacity(EmptyNameColor);
		}
		Show(ReadyDot, false, ESlateVisibility::Hidden);
		Show(HostTag, false);
		Show(Crown, false, ESlateVisibility::Hidden);
		Show(ReadyBadge, false);
		Show(Waiting, false);
		return;
	}
	const FLinearColor House = PAB::GetHouseColor(P->ColorIndex);
	if (Disc) { Disc->SetBrushColor(House * DiscTint + DiscBase); }
	if (Hat) { Hat->SetColorAndOpacity(House); }
	if (Name)
	{
		Name->SetText(FText::FromString(P->GetPlayerName()));
		Name->SetColorAndOpacity(bMe ? MyNameColor : NameColor);
	}
	const bool bReady = P->bIsHost || P->bReady;
	Show(ReadyDot, true);
	if (ReadyDot) { ReadyDot->SetBrushColor(bReady ? ReadyColor : WaitingColor); }
	Show(HostTag, P->bIsHost);
	Show(Crown, P->bIsHost, ESlateVisibility::Hidden);
	Show(ReadyBadge, bReady);
	Show(Waiting, !bReady);
}

// ------------------------------------------------------------------------------- HUD card

void UPABPlayerCard::SetPlayer(const APABPlayerState* P, int32 MaxLives, bool bShowPoints)
{
	const FLinearColor House = PAB::GetHouseColor(P->ColorIndex);
	Card->SetBrushColor(FLinearColor(House.R * CardTint, House.G * CardTint, House.B * CardTint, P->Lives > 0 ? CardAlpha : CardAlphaOut));
	Name->SetText(FText::FromString(P->GetPlayerName()));
	if (Points)
	{
		Points->SetText(bShowPoints ? FText::Format(NSLOCTEXT("PAB", "CardPoints", "{0} pts"), P->TotalPoints) : FText::GetEmpty());
	}
	for (int32 h = 0; h < Hats->GetChildrenCount(); ++h)
	{
		UWidget* HatWidget = Hats->GetChildAt(h);
		HatWidget->SetVisibility(h < MaxLives ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		const FLinearColor C = h < P->Lives ? HatColor : LostHatColor;
		if (UImage* Img = Cast<UImage>(HatWidget))
		{
			Img->SetColorAndOpacity(C);
		}
		else if (UBorder* B = Cast<UBorder>(HatWidget))
		{
			B->SetBrushColor(C);
		}
	}
}

// ------------------------------------------------------------------------------- Score row

void UPABScoreRow::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Cols[0] = Col0; Cols[1] = Col1; Cols[2] = Col2; Cols[3] = Col3; Cols[4] = Col4; Cols[5] = Col5;
}

void UPABScoreRow::SetColumns(const FString (&Texts)[NumCols])
{
	for (int32 c = 0; c < NumCols; ++c)
	{
		Cols[c]->SetText(FText::FromString(Texts[c]));
	}
}

void UPABScoreRow::SetRowLook(int32 Rank, bool bMe, const FLinearColor& NameColor)
{
	if (Background)
	{
		Background->SetBrush(bMe ? MyRowBrush : RowBrush);
	}
	if (Badge && RankBrushes.Num() > 0)
	{
		Badge->SetBrush(RankBrushes[FMath::Clamp(Rank, 1, RankBrushes.Num()) - 1]);
	}
	Col0->SetColorAndOpacity(Rank <= 3 ? PodiumRankColor : RankColor);
	Col1->SetColorAndOpacity(FSlateColor(NameColor));
}
