// Copyright Punch A Bunch.
#include "UI/PABLobbyWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/SizeBox.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/PABLobby.h"
#include "Core/PABPlayerState.h"
#include "Engine/Texture2D.h"
#include "FX/PABAudio.h"
#include "UI/PABOptionsWidget.h"

// Sizes are UMG units at the 1920 x 1080 design size: the artboards (1672 x 941) times 1.15.
namespace
{
	const TCHAR* Tips[] = {
		TEXT("Tip: lure rivals into the brambles - three pricks and they pop!"),
		TEXT("Tip: the lowered lance is fast but turns like a stubborn cauldron."),
		TEXT("Tip: Spark Burst (Space) can save you from falling off the edge."),
		TEXT("Tip: pull with the Lodestone, then push - straight into a toadstool."),
		TEXT("Tip: the orb above a portal shows the color of where it sends you."),
		TEXT("Tip: holes in the Clocktower roof count as off the arena - mind your step!"),
		TEXT("Tip: a burning barrel blows up after a few seconds - punch it toward your rivals!"),
		TEXT("Tip: every place counts - outlasting just one more wizard still earns points."),
	};

	const FLinearColor ReadyGreen = FLinearColor::FromSRGBColor(FColor(110, 230, 80));
	const FLinearColor WaitingYellow = FLinearColor::FromSRGBColor(FColor(255, 200, 60));

	UCanvasPanelSlot* Place(UCanvasPanel* Canvas, UWidget* W, FAnchors Anchors, FVector2D Alignment, FVector2D Pos)
	{
		UCanvasPanelSlot* S = Canvas->AddChildToCanvas(W);
		S->SetAnchors(Anchors);
		S->SetAlignment(Alignment);
		S->SetPosition(Pos);
		S->SetAutoSize(true);
		return S;
	}

	UCanvasPanel* FullCanvas(UWidgetTree* T, UCanvasPanel* Parent)
	{
		UCanvasPanel* C = T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
		UCanvasPanelSlot* S = Parent->AddChildToCanvas(C);
		S->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		S->SetOffsets(FMargin(0.f));
		return C;
	}

	TArray<FString> NumberOptions(int32 From, int32 To)
	{
		TArray<FString> Out;
		for (int32 i = From; i <= To; ++i)
		{
			Out.Add(FString::FromInt(i));
		}
		return Out;
	}

	FSlateBrush Circle(const FLinearColor& Fill, float Size, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f)
	{
		return PABUI::RoundedBrush(Fill, Size * 0.5f, Outline, OutlineWidth);
	}

	/** Thin divider line between the client's player rows. */
	UWidget* Divider(UWidgetTree* T)
	{
		UBorder* B = T->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrushColor(FLinearColor(0.8f, 0.7f, 1.f, 0.12f));
		B->SetPadding(FMargin(0.f));
		return PABUI::Sized(T, B, 0.f, 1.f);
	}

	UTextBlock* Bold(UWidgetTree* T, const FString& Content, int32 Size, const FLinearColor& Color = PABUI::Ink)
	{
		UTextBlock* Txt = PABUI::Text(T, Content, Size, Color, true);
		Txt->SetFont(PABUI::Font(Size, FName(TEXT("Bold"))));
		return Txt;
	}
}

APABLobbyPlayerController* UPABLobbyWidget::GetPC() const
{
	return GetOwningPlayer<APABLobbyPlayerController>();
}

bool UPABLobbyWidget::Initialize()
{
	const bool bResult = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		Build();
	}
	return bResult;
}

// ============================================================================ shared parts

UWidget* UPABLobbyWidget::MakePortrait(FPlayerRow& Row, float Size)
{
	UWidgetTree* T = WidgetTree;
	UOverlay* O = T->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Row.Disc = T->ConstructWidget<UBorder>(UBorder::StaticClass());
	Row.Disc->SetBrush(Circle(FLinearColor::White, Size));
	UOverlaySlot* DS = O->AddChildToOverlay(Row.Disc);
	DS->SetHorizontalAlignment(HAlign_Fill);
	DS->SetVerticalAlignment(VAlign_Fill);
	DS->SetPadding(FMargin(Size * 0.08f));
	Row.Hat = PABUI::Icon(T, TEXT("T_UI_AvatarHat"), Size);
	O->AddChildToOverlay(Row.Hat);
	O->AddChildToOverlay(PABUI::Icon(T, TEXT("T_UI_AvatarFrame"), Size));
	Row.Portrait = O;

	UOverlay* Holder = T->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Holder->AddChildToOverlay(O);
	Row.Empty = PABUI::Icon(T, TEXT("T_UI_EmptySlot"), Size);
	Holder->AddChildToOverlay(Row.Empty);
	return PABUI::Sized(T, Holder, Size, Size);
}

UWidget* UPABLobbyWidget::MakeCompactRow(const TCHAR* IconTex, const FString& Label, UWidget* Control, float Height)
{
	UWidgetTree* T = WidgetTree;
	UBorder* Back = T->ConstructWidget<UBorder>(UBorder::StaticClass());
	Back->SetBrush(PABUI::RowBrush(false));
	Back->SetPadding(FMargin(12.f, 0.f, 10.f, 0.f));
	UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	H->AddChildToHorizontalBox(PABUI::Icon(T, IconTex, 34.f))->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* LS = H->AddChildToHorizontalBox(Bold(T, Label, 21));
	LS->SetVerticalAlignment(VAlign_Center);
	LS->SetPadding(FMargin(12.f, 0.f, 6.f, 0.f));
	LS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	H->AddChildToHorizontalBox(Control)->SetVerticalAlignment(VAlign_Center);
	Back->SetContent(H);
	return PABUI::Sized(T, Back, 0.f, Height);
}

UWidget* UPABLobbyWidget::MakeColorRow(FView& View, float Width)
{
	UWidgetTree* T = WidgetTree;
	UHorizontalBox* Picker = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Picker->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::MakeArrow(T, -1, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerCycleColor(-1); }
	}), 30.f, 34.f))->SetVerticalAlignment(VAlign_Center);
	View.ColorSwatch = T->ConstructWidget<UBorder>(UBorder::StaticClass());
	View.ColorSwatch->SetBrush(PABUI::RoundedBrush(FLinearColor::White, 10.f, PABUI::Ink, 2.f));
	View.ColorSwatch->SetHorizontalAlignment(HAlign_Center);
	View.ColorSwatch->SetVerticalAlignment(VAlign_Center);
	View.ColorName = Bold(T, TEXT(""), 17, FLinearColor::White);
	View.ColorName->SetJustification(ETextJustify::Center);
	View.ColorSwatch->SetContent(View.ColorName);
	UHorizontalBoxSlot* SS = Picker->AddChildToHorizontalBox(PABUI::Sized(T, View.ColorSwatch, Width, 32.f));
	SS->SetVerticalAlignment(VAlign_Center);
	SS->SetPadding(FMargin(4.f, 0.f));
	Picker->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::MakeArrow(T, 1, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerCycleColor(1); }
	}), 30.f, 34.f))->SetVerticalAlignment(VAlign_Center);
	return Picker;
}

void UPABLobbyWidget::SetThumbnail(UImage* Image, UTexture2D* Texture, const FVector2D& Size, bool bPortraitCrop)
{
	if (!Image)
	{
		return;
	}
	if (!Texture)
	{
		Image->SetVisibility(ESlateVisibility::Hidden);
		return;
	}
	FSlateBrush Brush;
	Brush.SetResourceObject(Texture);
	Brush.ImageSize = Size;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(10.f, 10.f, 10.f, 10.f), FSlateColor(PABUI::Gold), 2.f);
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	if (bPortraitCrop)
	{
		// Centre slice of the 16:9 preview with the slot's aspect.
		const float Frac = FMath::Clamp((Size.X / Size.Y) / (16.f / 9.f), 0.05f, 1.f);
		Brush.SetUVRegion(FBox2f(FVector2f(0.5f - Frac * 0.5f, 0.f), FVector2f(0.5f + Frac * 0.5f, 1.f)));
	}
	Image->SetBrush(Brush);
	Image->SetVisibility(ESlateVisibility::HitTestInvisible);
}

// ============================================================================ build

void UPABLobbyWidget::Build()
{
	UWidgetTree* T = WidgetTree;
	UCanvasPanel* Root = T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	T->RootWidget = Root;
	UCanvasPanel* Main = FullCanvas(T, Root);
	MainLayer = Main;

	HostView.Layer = BuildHost();
	ClientView.Layer = BuildClient();
	for (UWidget* Layer : { HostView.Layer, ClientView.Layer })
	{
		UCanvasPanelSlot* S = Main->AddChildToCanvas(Layer);
		S->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		S->SetOffsets(FMargin(0.f));
		Layer->SetVisibility(ESlateVisibility::Collapsed);
	}

	// ---------------- Bottom centre (both layouts): status with an hourglass, tip below ----------------
	{
		UBorder* B = T->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(PABUI::TexBrush(TEXT("T_UI_BtnSecondary_Normal"), FVector2D(256.f, 80.f), FMargin(0.16f, 0.375f)));
		B->SetPadding(FMargin(0.f));
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		H->AddChildToHorizontalBox(PABUI::Icon(T, TEXT("T_UI_IconHourglass"), 36.f))->SetVerticalAlignment(VAlign_Center);
		UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		StatusText = Bold(T, TEXT(""), 23);
		V->AddChildToVerticalBox(StatusText);
		TipText = PABUI::Text(T, Tips[0], 15, PABUI::InkSoft, true);
		TipText->SetAutoWrapText(true);
		V->AddChildToVerticalBox(TipText);
		// Long tips wrap instead of widening the chip into the host's Start button.
		USizeBox* Cap = T->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Cap->SetMinDesiredWidth(460.f);
		Cap->SetMaxDesiredWidth(460.f);
		Cap->SetContent(V);
		UHorizontalBoxSlot* VS = H->AddChildToHorizontalBox(Cap);
		VS->SetVerticalAlignment(VAlign_Center);
		VS->SetPadding(FMargin(14.f, 0.f, 0.f, 0.f));
		B->SetContent(PABUI::WithNubs(T, H, EPABButton::Secondary, FMargin(40.f, 12.f, 44.f, 13.f)));
		B->SetVisibility(ESlateVisibility::HitTestInvisible);
		StatusSlot = Place(Main, B, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -34.f));
	}

	// ---------------- Settings overlay ----------------
	Options = CreateWidget<UPABOptionsWidget>(this, UPABOptionsWidget::StaticClass());
	Options->OnBack = [this]() { ShowOptions(false); };
	Place(Root, Options, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
	ShowOptions(false);
}

UWidget* UPABLobbyWidget::BuildHost()
{
	// Artboard/styles_lobby_host.
	UWidgetTree* T = WidgetTree;
	FView& View = HostView;
	UCanvasPanel* C = T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());

	// ---------------- Top-left: back, plaque, settings ----------------
	UHorizontalBox* Header = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UHorizontalBoxSlot* BackSlot = Header->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::MakeIcon(T, TEXT("T_UI_IconBack"), [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->LeaveLobby(); }
	}, 46.f), 92.f, 86.f));
	BackSlot->SetVerticalAlignment(VAlign_Center);
	BackSlot->SetPadding(FMargin(0.f, 18.f, 14.f, 0.f));
	Header->AddChildToHorizontalBox(PABUI::Plaque(T, TEXT("Lobby"), 50, nullptr, 420.f, 1.3f));
	UHorizontalBoxSlot* GearSlot = Header->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::MakeIcon(T, TEXT("T_UI_IconGear"), [this]() { ShowOptions(true); }, 40.f), 70.f, 66.f));
	GearSlot->SetVerticalAlignment(VAlign_Center);
	GearSlot->SetPadding(FMargin(10.f, 18.f, 0.f, 0.f));
	Place(C, Header, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(50.f, 12.f));

	// ---------------- Left: the rules ----------------
	UVerticalBox* Left = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	{
		// Two-line rows: game mode (fixed) and arena (arrows).
		UBorder* P = PABUI::Panel(T, 16.f);
		UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		P->SetContent(V);
		auto BigRow = [this, T, V](const TCHAR* IconTex, const FString& Title, UTextBlock*& OutValue, bool bArrows)
		{
			UBorder* Back = T->ConstructWidget<UBorder>(UBorder::StaticClass());
			Back->SetBrush(PABUI::RowBrush(false));
			Back->SetPadding(FMargin(8.f, 0.f));
			UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			UWidget* LeftPart = bArrows
				? PABUI::Sized(T, HostArenaPrev = UPABButton::MakeArrow(T, -1, [this]()
					{
						if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerChangeSetting(EPABLobbySetting::Arena, -1); }
					}), 40.f, 46.f)
				: PABUI::Sized(T, PABUI::Icon(T, IconTex, 36.f), 40.f, 46.f);
			H->AddChildToHorizontalBox(LeftPart)->SetVerticalAlignment(VAlign_Center);
			UVerticalBox* Mid = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			UTextBlock* TitleText = Bold(T, Title, 22);
			TitleText->SetJustification(ETextJustify::Center);
			Mid->AddChildToVerticalBox(TitleText)->SetHorizontalAlignment(HAlign_Center);
			OutValue = PABUI::Text(T, TEXT(""), 19, PABUI::InkSoft, true);
			OutValue->SetJustification(ETextJustify::Center);
			Mid->AddChildToVerticalBox(OutValue)->SetHorizontalAlignment(HAlign_Center);
			UHorizontalBoxSlot* MS = H->AddChildToHorizontalBox(Mid);
			MS->SetVerticalAlignment(VAlign_Center);
			MS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			UWidget* RightPart = bArrows
				? PABUI::Sized(T, HostArenaNext = UPABButton::MakeArrow(T, 1, [this]()
					{
						if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerChangeSetting(EPABLobbySetting::Arena, 1); }
					}), 40.f, 46.f)
				: PABUI::Spacer(T, 0.f);
			if (!bArrows)
			{
				RightPart = PABUI::Sized(T, RightPart, 40.f, 1.f);
			}
			H->AddChildToHorizontalBox(RightPart)->SetVerticalAlignment(VAlign_Center);
			Back->SetContent(H);
			V->AddChildToVerticalBox(PABUI::Sized(T, Back, 0.f, 88.f))->SetPadding(FMargin(0.f, 3.f));
		};
		UTextBlock* ModeValue = nullptr;
		BigRow(TEXT("T_UI_IconCrown"), TEXT("Game Mode"), ModeValue, false);
		ModeValue->SetText(FText::FromString(TEXT("Last Man Standing")));
		UTextBlock* ArenaValue = nullptr;
		BigRow(nullptr, TEXT("Arena"), ArenaValue, true);
		HostArenaValue = ArenaValue;
		Left->AddChildToVerticalBox(PABUI::Sized(T, P, 384.f));
	}
	{
		// Compact rows: lives, broom speed, own color.
		UBorder* P = PABUI::Panel(T, 16.f);
		UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		P->SetContent(V);
		TArray<FString> SpeedOptions;
		for (const float Speed : PAB::GetSpeedOptions())
		{
			SpeedOptions.Add(PAB::GetSpeedName(Speed));
		}
		LivesSel = FPABSelector::Make(T, NumberOptions(1, 5), 0, 58.f, nullptr, 34.f, 19);
		LivesSel->OnStep = [this](int32 Dir) { if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerChangeSetting(EPABLobbySetting::Lives, Dir); } };
		SpeedSel = FPABSelector::Make(T, SpeedOptions, 0, 58.f, nullptr, 34.f, 19);
		SpeedSel->OnStep = [this](int32 Dir) { if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerChangeSetting(EPABLobbySetting::Speed, Dir); } };
		V->AddChildToVerticalBox(MakeCompactRow(TEXT("T_UI_IconHeart"), TEXT("Lives"), LivesSel->Root, 60.f))->SetPadding(FMargin(0.f, 3.f));
		V->AddChildToVerticalBox(MakeCompactRow(TEXT("T_UI_IconBolt"), TEXT("Broom speed"), SpeedSel->Root, 60.f))->SetPadding(FMargin(0.f, 3.f));
		V->AddChildToVerticalBox(MakeCompactRow(TEXT("T_UI_IconHat"), TEXT("Color"), MakeColorRow(View, 104.f), 60.f))->SetPadding(FMargin(0.f, 3.f));
		Left->AddChildToVerticalBox(PABUI::Sized(T, P, 384.f))->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
	}
	Place(C, Left, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(52.f, 190.f));

	// ---------------- Bottom-left: arena card ----------------
	{
		UBorder* Card = PABUI::Panel(T, 22.f);
		UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Card->SetContent(V);
		View.ArenaTitle = PABUI::Heading(T, TEXT(""), 25);
		V->AddChildToVerticalBox(View.ArenaTitle)->SetPadding(FMargin(52.f, 0.f, 0.f, 8.f));
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		View.Thumb = T->ConstructWidget<UImage>(UImage::StaticClass());
		H->AddChildToHorizontalBox(PABUI::Sized(T, View.Thumb, 312.f, 170.f));
		UVerticalBox* Info = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UHorizontalBox* ModeLine = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		ModeLine->AddChildToHorizontalBox(PABUI::Icon(T, TEXT("T_UI_IconCrown"), 30.f))->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* MS = ModeLine->AddChildToHorizontalBox(Bold(T, TEXT("Last Man Standing"), 23));
		MS->SetVerticalAlignment(VAlign_Center);
		MS->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
		Info->AddChildToVerticalBox(ModeLine)->SetPadding(FMargin(0.f, 10.f, 0.f, 8.f));
		UTextBlock* Desc = PABUI::Text(T, TEXT("Be the last wizard standing!"), 19, PABUI::Ink, true);
		Desc->SetAutoWrapText(true);
		Info->AddChildToVerticalBox(Desc);
		HostRoundsText = PABUI::Text(T, TEXT(""), 17, PABUI::InkSoft, true);
		Info->AddChildToVerticalBox(HostRoundsText)->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
		H->AddChildToHorizontalBox(PABUI::Sized(T, Info, 290.f))->SetPadding(FMargin(18.f, 0.f, 0.f, 0.f));
		V->AddChildToVerticalBox(H);
		Place(C, PABUI::Sized(T, Card, 672.f), FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(44.f, -44.f));
	}

	// ---------------- Top-right: wizards ----------------
	{
		UBorder* P = PABUI::Panel(T, 16.f);
		UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		P->SetContent(V);
		UHorizontalBox* Head = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Head->AddChildToHorizontalBox(PABUI::Icon(T, TEXT("T_UI_IconCrown"), 32.f))->SetVerticalAlignment(VAlign_Center);
		View.PlayersHeading = Bold(T, TEXT(""), 25);
		UHorizontalBoxSlot* HS = Head->AddChildToHorizontalBox(View.PlayersHeading);
		HS->SetVerticalAlignment(VAlign_Center);
		HS->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
		V->AddChildToVerticalBox(Head)->SetPadding(FMargin(8.f, 0.f, 0.f, 8.f));
		for (int32 i = 0; i < MaxRows; ++i)
		{
			FPlayerRow& Row = View.Rows[i];
			UBorder* Back = T->ConstructWidget<UBorder>(UBorder::StaticClass());
			Back->SetBrush(PABUI::RowBrush(false));
			Back->SetPadding(FMargin(6.f, 0.f, 12.f, 0.f));
			UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			H->AddChildToHorizontalBox(MakePortrait(Row, 50.f))->SetVerticalAlignment(VAlign_Center);
			Row.Dot = T->ConstructWidget<UBorder>(UBorder::StaticClass());
			Row.Dot->SetBrush(Circle(ReadyGreen, 13.f, FLinearColor(0.f, 0.f, 0.f, 0.5f), 1.f));
			UHorizontalBoxSlot* DS = H->AddChildToHorizontalBox(PABUI::Sized(T, Row.Dot, 13.f, 13.f));
			DS->SetVerticalAlignment(VAlign_Center);
			DS->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
			Row.Name = Bold(T, TEXT(""), 21);
			Row.Name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
			Row.Name->SetClipping(EWidgetClipping::ClipToBounds);
			UHorizontalBoxSlot* NS = H->AddChildToHorizontalBox(Row.Name);
			NS->SetVerticalAlignment(VAlign_Center);
			NS->SetPadding(FMargin(10.f, 0.f));
			NS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			UHorizontalBox* Tag = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			Tag->AddChildToHorizontalBox(Bold(T, TEXT("Host"), 19, PABUI::Gold))->SetVerticalAlignment(VAlign_Center);
			Tag->AddChildToHorizontalBox(PABUI::Icon(T, TEXT("T_UI_IconCrown"), 22.f))->SetPadding(FMargin(4.f, 0.f, 0.f, 0.f));
			Row.HostTag = Tag;
			H->AddChildToHorizontalBox(Tag)->SetVerticalAlignment(VAlign_Center);
			Back->SetContent(H);
			Row.Root = Back;
			V->AddChildToVerticalBox(PABUI::Sized(T, Back, 0.f, 58.f))->SetPadding(FMargin(0.f, 2.f));
		}
		Place(C, PABUI::Sized(T, P, 380.f), FAnchors(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-36.f, 106.f));
	}

	// ---------------- Bottom-right: start ----------------
	StartButton = UPABButton::Make(T, TEXT("Start Game"), 42, EPABButton::Primary, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerStartMatch(); }
	});
	Place(C, PABUI::Sized(T, PABUI::Sparkled(T, StartButton, 66.f), 560.f, 150.f), FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-10.f, -34.f));
	return C;
}

UWidget* UPABLobbyWidget::BuildClient()
{
	// Artboard/styles_lobby_client.
	UWidgetTree* T = WidgetTree;
	FView& View = ClientView;
	UCanvasPanel* C = T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());

	// ---------------- Top-left: logo ----------------
	{
		UVerticalBox* Logo = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Logo->AddChildToVerticalBox(PABUI::Title(T, TEXT("Punch A"), 66))->SetHorizontalAlignment(HAlign_Center);
		UVerticalBoxSlot* S = Logo->AddChildToVerticalBox(PABUI::Title(T, TEXT("Bunch"), 80));
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, -40.f, 0.f, 0.f));
		UOverlay* O = T->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		O->AddChildToOverlay(Logo);
		const struct { EHorizontalAlignment H; EVerticalAlignment V; FMargin Pad; float Size; } Twinkles[] = {
			{ HAlign_Left, VAlign_Top, FMargin(0.f, 10.f, 0.f, 0.f), 34.f },
			{ HAlign_Right, VAlign_Top, FMargin(0.f, 0.f, 0.f, 0.f), 42.f },
			{ HAlign_Right, VAlign_Bottom, FMargin(0.f, 0.f, 4.f, 20.f), 28.f },
		};
		for (const auto& Tw : Twinkles)
		{
			UOverlaySlot* TS = O->AddChildToOverlay(PABUI::Icon(T, TEXT("T_UI_Sparkle"), Tw.Size));
			TS->SetHorizontalAlignment(Tw.H);
			TS->SetVerticalAlignment(Tw.V);
			TS->SetPadding(Tw.Pad);
		}
		Place(C, PABUI::Sized(T, O, 380.f), FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(40.f, 22.f));
	}

	// ---------------- Left: buttons + own color ----------------
	{
		UVerticalBox* Left = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		ReadyButton = UPABButton::Make(T, TEXT("I'm ready!"), 28, EPABButton::Primary, [this]()
		{
			APABLobbyPlayerController* PC = GetPC();
			const APABPlayerState* PS = PC ? PC->GetPlayerState<APABPlayerState>() : nullptr;
			if (PC && PS)
			{
				PC->ServerSetReady(!PS->bReady);
				PABAudio::Play(this, EPABSfx::Ready);
			}
		}, TEXT("T_UI_IconCheck"));
		Left->AddChildToVerticalBox(PABUI::Sized(T, PABUI::Sparkled(T, ReadyButton, 48.f), 420.f, 112.f));
		auto Add = [T, Left](UPABButton* B)
		{
			UVerticalBoxSlot* S = Left->AddChildToVerticalBox(PABUI::Sized(T, B, 340.f, 84.f));
			S->SetHorizontalAlignment(HAlign_Left);
			S->SetPadding(FMargin(38.f, 0.f, 0.f, 0.f));
		};
		Add(UPABButton::Make(T, TEXT("Settings"), 25, EPABButton::Secondary, [this]() { ShowOptions(true); }, TEXT("T_UI_IconGear")));
		Add(UPABButton::Make(T, TEXT("Leave Lobby"), 25, EPABButton::Secondary, [this]()
		{
			if (APABLobbyPlayerController* PC = GetPC()) { PC->LeaveLobby(); }
		}, TEXT("T_UI_IconDoor")));
		UBorder* P = PABUI::Panel(T, 14.f);
		P->SetContent(MakeCompactRow(TEXT("T_UI_IconHat"), TEXT("Color"), MakeColorRow(View, 104.f), 58.f));
		UVerticalBoxSlot* PS = Left->AddChildToVerticalBox(PABUI::Sized(T, P, 340.f));
		PS->SetPadding(FMargin(38.f, 10.f, 0.f, 0.f));
		PS->SetHorizontalAlignment(HAlign_Left);
		Place(C, Left, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(24.f, 290.f));
	}

	// ---------------- Top centre: plaque ----------------
	Place(C, PABUI::Plaque(T, TEXT("Lobby"), 50, nullptr, 400.f, 1.2f), FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 14.f));

	// ---------------- Right: arena card, wizards below it ----------------
	UVerticalBox* RightColumn = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	{
		UBorder* Card = PABUI::Panel(T, 18.f);
		UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Card->SetContent(V);
		View.ArenaTitle = PABUI::Heading(T, TEXT(""), 26);
		View.ArenaTitle->SetJustification(ETextJustify::Center);
		V->AddChildToVerticalBox(View.ArenaTitle)->SetHorizontalAlignment(HAlign_Center);
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		View.Thumb = T->ConstructWidget<UImage>(UImage::StaticClass());
		H->AddChildToHorizontalBox(PABUI::Sized(T, View.Thumb, 156.f, 218.f));
		UVerticalBox* Info = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		auto InfoRow = [T, Info](const TCHAR* IconTex, const FString& Label, const FString& Value) -> UTextBlock*
		{
			UHorizontalBox* R = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			R->AddChildToHorizontalBox(PABUI::Icon(T, IconTex, 32.f))->SetVerticalAlignment(VAlign_Center);
			UVerticalBox* LV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			LV->AddChildToVerticalBox(Bold(T, Label, 18, PABUI::InkSoft));
			UTextBlock* Val = Bold(T, Value, 17);
			LV->AddChildToVerticalBox(Val);
			UHorizontalBoxSlot* LS = R->AddChildToHorizontalBox(LV);
			LS->SetVerticalAlignment(VAlign_Center);
			LS->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
			Info->AddChildToVerticalBox(R)->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
			return Val;
		};
		InfoRow(TEXT("T_UI_IconStar"), TEXT("Mode"), TEXT("Last Man Standing"));
		ClientRoundsValue = InfoRow(TEXT("T_UI_IconRefresh"), TEXT("Rounds"), TEXT(""));
		ClientLivesValue = InfoRow(TEXT("T_UI_IconHeart"), TEXT("Lives"), TEXT(""));
		ClientSpeedValue = InfoRow(TEXT("T_UI_IconBolt"), TEXT("Broom speed"), TEXT(""));
		UHorizontalBoxSlot* IS = H->AddChildToHorizontalBox(Info);
		IS->SetPadding(FMargin(14.f, 0.f, 0.f, 0.f));
		IS->SetVerticalAlignment(VAlign_Center);
		IS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		V->AddChildToVerticalBox(H)->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
		RightColumn->AddChildToVerticalBox(PABUI::Sized(T, Card, 440.f));
	}

	// ---------------- Right: wizards, with a small plaque over the panel's top edge ----------------
	{
		UBorder* P = PABUI::Panel(T, 16.f);
		P->SetPadding(FMargin(16.f, 40.f, 16.f, 14.f));
		UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		P->SetContent(V);
		for (int32 i = 0; i < MaxRows; ++i)
		{
			FPlayerRow& Row = View.Rows[i];
			UVerticalBox* RowBox = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			Row.Crown = PABUI::Icon(T, TEXT("T_UI_IconCrown"), 28.f);
			H->AddChildToHorizontalBox(PABUI::Sized(T, Row.Crown, 32.f, 28.f))->SetVerticalAlignment(VAlign_Center);
			UHorizontalBoxSlot* PS = H->AddChildToHorizontalBox(MakePortrait(Row, 48.f));
			PS->SetVerticalAlignment(VAlign_Center);
			PS->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
			Row.Name = Bold(T, TEXT(""), 20);
			Row.Name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
			Row.Name->SetClipping(EWidgetClipping::ClipToBounds);
			UHorizontalBoxSlot* NS = H->AddChildToHorizontalBox(Row.Name);
			NS->SetVerticalAlignment(VAlign_Center);
			NS->SetPadding(FMargin(12.f, 0.f));
			NS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			UOverlay* State = T->ConstructWidget<UOverlay>(UOverlay::StaticClass());
			Row.Badge = PABUI::Icon(T, TEXT("T_UI_ReadyBadge"), 32.f);
			State->AddChildToOverlay(Row.Badge);
			Row.Waiting = PABUI::Icon(T, TEXT("T_UI_IconHourglass"), 26.f);
			UOverlaySlot* WS = State->AddChildToOverlay(Row.Waiting);
			WS->SetHorizontalAlignment(HAlign_Center);
			WS->SetVerticalAlignment(VAlign_Center);
			H->AddChildToHorizontalBox(PABUI::Sized(T, State, 32.f, 32.f))->SetVerticalAlignment(VAlign_Center);
			RowBox->AddChildToVerticalBox(PABUI::Sized(T, H, 0.f, 56.f));
			if (i < MaxRows - 1)
			{
				RowBox->AddChildToVerticalBox(Divider(T));
			}
			Row.Root = RowBox;
			V->AddChildToVerticalBox(RowBox);
		}
		UOverlay* O = T->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		UOverlaySlot* PSlot = O->AddChildToOverlay(PABUI::Sized(T, P, 400.f));
		PSlot->SetPadding(FMargin(0.f, 30.f, 0.f, 0.f));
		UTextBlock* HeadText = nullptr;
		UOverlaySlot* HSlot = O->AddChildToOverlay(PABUI::Plaque(T, TEXT("Players"), 26, &HeadText, 230.f, 0.62f));
		HSlot->SetHorizontalAlignment(HAlign_Center);
		HSlot->SetVerticalAlignment(VAlign_Top);
		HSlot->SetPadding(FMargin(0.f, -24.f, 0.f, 0.f));
		View.PlayersHeading = HeadText;
		UVerticalBoxSlot* OS = RightColumn->AddChildToVerticalBox(O);
		OS->SetHorizontalAlignment(HAlign_Right);
		OS->SetPadding(FMargin(0.f, 36.f, 0.f, 0.f));
	}
	Place(C, RightColumn, FAnchors(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-40.f, 56.f));
	return C;
}

// ============================================================================ update

void UPABLobbyWidget::ShowOptions(bool bShow)
{
	MainLayer->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	Options->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bShow)
	{
		Options->Refresh();
	}
}

void UPABLobbyWidget::UpdateView(FView& View, const TArray<const APABPlayerState*>& Players, const APABPlayerState* Me, bool bHostLayout)
{
	View.PlayersHeading->SetText(FText::FromString(FString::Printf(TEXT("Players (%d/%d)"), Players.Num(), MaxRows)));
	for (int32 i = 0; i < MaxRows; ++i)
	{
		FPlayerRow& Row = View.Rows[i];
		const APABPlayerState* P = Players.IsValidIndex(i) ? Players[i] : nullptr;
		if (!bHostLayout)
		{
			// The guest list shows only who is here.
			Row.Root->SetVisibility(P ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		}
		Row.Portrait->SetVisibility(P ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		Row.Empty->SetVisibility(P ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		if (!P)
		{
			Row.Name->SetText(FText::FromString(TEXT("Empty Slot")));
			Row.Name->SetColorAndOpacity(FSlateColor(PABUI::InkSoft * FLinearColor(1.f, 1.f, 1.f, 0.7f)));
			if (Row.Dot) { Row.Dot->SetVisibility(ESlateVisibility::Hidden); }
			if (Row.HostTag) { Row.HostTag->SetVisibility(ESlateVisibility::Collapsed); }
			continue;
		}
		const FLinearColor House = PAB::GetHouseColor(P->ColorIndex);
		Row.Disc->SetBrushColor(House * 0.35f + FLinearColor(0.02f, 0.f, 0.05f, 0.65f));
		Row.Hat->SetColorAndOpacity(House);
		Row.Name->SetText(FText::FromString(P->GetPlayerName()));
		Row.Name->SetColorAndOpacity(FSlateColor(P == Me ? PABUI::Gold : PABUI::Ink));
		const bool bReady = P->bIsHost || P->bReady;
		if (bHostLayout)
		{
			Row.Dot->SetVisibility(ESlateVisibility::HitTestInvisible);
			Row.Dot->SetBrushColor(bReady ? ReadyGreen : WaitingYellow);
			Row.HostTag->SetVisibility(P->bIsHost ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		else
		{
			Row.Crown->SetVisibility(P->bIsHost ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
			Row.Badge->SetVisibility(bReady ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			Row.Waiting->SetVisibility(bReady ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		}
	}

	const FLinearColor MyColor = PAB::GetHouseColor(Me->ColorIndex);
	View.ColorSwatch->SetBrushColor(MyColor);
	View.ColorName->SetText(FText::FromString(PAB::GetHouseName(Me->ColorIndex)));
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
	HostView.Layer->SetVisibility(bHost ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	ClientView.Layer->SetVisibility(bHost ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	StatusSlot->SetPosition(FVector2D(bHost ? 95.f : 0.f, -34.f));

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

	FView& View = bHost ? HostView : ClientView;
	UpdateView(View, Players, Me, bHost);

	// Arena and rules (server-driven)
	const FPABMatchSettings& S = GS->Settings;
	const TArray<FPABArenaInfo> Arenas = PAB::GetArenas();
	const bool bFixedArena = Arenas.IsValidIndex(S.ArenaIndex);
	const FString ArenaName = bFixedArena ? Arenas[S.ArenaIndex].Name : FString(TEXT("Random Arenas"));
	View.ArenaTitle->SetText(FText::FromString(ArenaName));
	UTexture2D* Thumb = bFixedArena ? Arenas[S.ArenaIndex].Thumbnail : PABUI::Tex(TEXT("T_UI_ArenaRandom"));
	if (Thumb != ShownThumb || bHost != bLastHost)
	{
		ShownThumb = Thumb;
		bLastHost = bHost;
		SetThumbnail(HostView.Thumb, Thumb, FVector2D(312.f, 170.f), false);
		SetThumbnail(ClientView.Thumb, Thumb, FVector2D(156.f, 218.f), true);
	}
	const FString SpeedName = PAB::GetSpeedName(S.SpeedMultiplier);
	const int32 Rounds = FMath::Max(1, S.Rounds);
	if (bHost)
	{
		HostArenaValue->SetText(FText::FromString(bFixedArena ? ArenaName : FString(TEXT("Random order"))));
		LivesSel->SetIndex(FMath::Clamp(S.LivesPerRound - 1, 0, 4), false);
		SpeedSel->SetIndex(PAB::GetSpeedOptionIndex(S.SpeedMultiplier), false);
		const bool bEditable = !GS->bStarting;
		LivesSel->SetEnabled(bEditable);
		SpeedSel->SetEnabled(bEditable);
		HostArenaPrev->SetIsEnabled(bEditable);
		HostArenaNext->SetIsEnabled(bEditable);
		HostRoundsText->SetText(FText::FromString(FString::Printf(TEXT("%d rounds, %d %s each"), Rounds, S.LivesPerRound, S.LivesPerRound == 1 ? TEXT("life") : TEXT("lives"))));

		const bool bCanStart = Waiting == 0 && !GS->bStarting;
		StartButton->SetIsEnabled(bCanStart);
		StartButton->SetCaption(GS->bStarting ? TEXT("Flying off...") : TEXT("Start Game"));
		StatusText->SetText(FText::FromString(GS->bStarting ? TEXT("Flying off to the arena...")
			: Waiting > 0 ? FString::Printf(TEXT("Waiting for %d wizard%s to get ready..."), Waiting, Waiting == 1 ? TEXT("") : TEXT("s"))
			: Players.Num() < 2 ? TEXT("Waiting for players...")
			: TEXT("Everyone is ready!")));
	}
	else
	{
		ClientRoundsValue->SetText(FText::FromString(FString::FromInt(Rounds)));
		ClientLivesValue->SetText(FText::FromString(FString::FromInt(S.LivesPerRound)));
		ClientSpeedValue->SetText(FText::FromString(SpeedName));
		if (Me->bReady != bLastReady)
		{
			bLastReady = Me->bReady;
			ReadyButton->SetKind(Me->bReady ? EPABButton::Secondary : EPABButton::Primary);
			ReadyButton->SetCaption(Me->bReady ? TEXT("Not ready") : TEXT("I'm ready!"));
		}
		StatusText->SetText(FText::FromString(GS->bStarting ? TEXT("Flying off to the arena...")
			: Me->bReady ? TEXT("Waiting for the host to start...")
			: TEXT("Get ready, wizard!")));
	}

	// Rotating tips
	TipTimer += GetWorld()->GetDeltaSeconds();
	if (TipTimer > 7.f)
	{
		TipTimer = 0.f;
		TipIndex = (TipIndex + 1) % UE_ARRAY_COUNT(Tips);
		TipText->SetText(FText::FromString(Tips[TipIndex]));
	}
}
