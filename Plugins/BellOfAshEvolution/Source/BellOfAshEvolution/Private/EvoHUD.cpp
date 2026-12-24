#include "EvoHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EvoPawn.h"
#include "EvoTables.h"
#include "ResonanceComponent.h"

namespace EvoHudColor
{
	static const FLinearColor Navy(0.005f, 0.009f, 0.03f, 0.82f), Gold(0.87f, 0.392f, 0.03f), Ink(0.85f, 0.82f, 0.75f), Dim(0.42f, 0.4f, 0.4f);
}

void AEvoHUD::Bar(float X, float Y, float W, float H, float Share, const FLinearColor& Color)
{
	DrawRect(FLinearColor(0, 0, 0, 0.65f), (X - 2) * U, (Y - 2) * U, (W + 4) * U, (H + 4) * U);
	DrawRect(Color, X * U, Y * U, W * FMath::Clamp(Share, 0.f, 1.f) * U, H * U);
}

void AEvoHUD::Text(const FString& Words, float X, float Y, float Size, const FLinearColor& Color, bool bCentered)
{
	UFont* Font = GEngine->GetLargeFont();
	float W = 0.f, H = 0.f;
	GetTextSize(Words, W, H, Font, 1.f);
	const float Scale = H > 0.f ? Size * U / H : U;
	const float Left = bCentered ? X * U - W * Scale * 0.5f : X * U;
	DrawText(Words, FLinearColor(0, 0, 0, Color.A * 0.8f), Left + 2.f * U, Y * U + 2.f * U, Font, Scale);
	DrawText(Words, Color, Left, Y * U, Font, Scale);
}

void AEvoHUD::DrawHUD()
{
	Super::DrawHUD();
	const AEvoPawn* Pawn = Cast<AEvoPawn>(GetOwningPawn());
	if (!Pawn || !Canvas || !Pawn->Tables) { return; }
	U = Canvas->ClipY / 1080.f;
	const float Wide = Canvas->ClipX / U;

	float ProblemY = 200.f;
	for (const FString& Problem : Pawn->Tables->Problems)
	{
		Text(Problem, 60, ProblemY, 26, FLinearColor(1.f, 0.2f, 0.15f));
		ProblemY += 32.f;
		if (ProblemY > 700.f) { break; }
	}
	if (!Pawn->bReady) { Text(TEXT("The tables could not be loaded, so the test cannot start."), 60, 150, 32, EvoHudColor::Ink); return; }

	const Evo::FPlayer& Me = Pawn->Sim.P;
	Bar(60, 50, Me.MaxHP * 4.f, 18, Me.HP / Me.MaxHP, FLinearColor(0.42f, 0.02f, 0.02f));
	Bar(60, 78, Me.MaxStamina * 4.f, 14, Me.Stamina / Me.MaxStamina, Me.bExhausted ? FLinearColor(0.3f, 0.25f, 0.08f) : FLinearColor(0.05f, 0.33f, 0.1f));
	Bar(60, 102, Me.MaxMagic * 4.f, 14, Me.Magic / Me.MaxMagic, FLinearColor(0.03f, 0.12f, 0.55f));
	Text(FString::Printf(TEXT("%s     Healing %d     Slain %d     Deaths %d"), *Pawn->Tables->ClassInfo.DisplayName, Me.Heals, Pawn->Kills, Pawn->Deaths), 60, 126, 24, EvoHudColor::Ink);

	DrawPrinciples(*Pawn);
	DrawFoeBars(*Pawn);
	if (Pawn->bShowHelp) { DrawHelp(); }
	else { Text(TEXT("H  Keys"), Wide - 160.f, 50, 22, EvoHudColor::Dim); }

	if (Pawn->Sim.AtEmber()) { Text(Pawn->Tables->Message(TEXT("AtEmber")), Wide * 0.5f, 820, 28, EvoHudColor::Gold, true); }
	if (Pawn->MessageAge < 2.2f)
	{
		FLinearColor Color = EvoHudColor::Ink; Color.A = FMath::Clamp((2.2f - Pawn->MessageAge) * 2.f, 0.f, 1.f);
		Text(Pawn->MessageText, Wide * 0.5f, 870, 30, Color, true);
	}
	if (Pawn->BannerAge < 3.f)
	{
		const float Fade = FMath::Clamp(FMath::Min(Pawn->BannerAge * 4.f, (3.f - Pawn->BannerAge) * 1.5f), 0.f, 1.f);
		DrawRect(FLinearColor(0, 0, 0, 0.55f * Fade), 0, 360 * U, Canvas->ClipX, 150 * U);
		FLinearColor Main = Pawn->BannerColor, Sub = EvoHudColor::Ink; Main.A = Sub.A = Fade;
		Text(Pawn->BannerText, Wide * 0.5f, 376, 72, Main, true);
		Text(Pawn->BannerSub, Wide * 0.5f, 462, 30, Sub, true);
	}
}

void AEvoHUD::DrawPrinciples(const AEvoPawn& Pawn)
{
	const Evo::FResonance& R = Pawn.Resonance->Core;
	const Evo::FPlayer& Me = Pawn.Sim.P;
	float Y = 1080.f - 40.f - Pawn.Tables->Principles.Num() * 96.f;
	for (const FEvoPrincipleInfo& Info : Pawn.Tables->Principles)
	{
		const int32 I = Info.Index, Rank = R.Rank[I];
		const bool bActive = R.IsActive(I);
		DrawRect(EvoHudColor::Navy, 56 * U, Y * U, 470 * U, 88 * U);
		DrawRect(bActive ? Info.Color : FLinearColor(0.08f, 0.08f, 0.1f), 56 * U, Y * U, 6 * U, 88 * U);
		const FString Slot = I == R.Home ? TEXT("ACTIVE (highest)") : I == R.Equip ? TEXT("ACTIVE (equipped)") : Rank > 0 ? TEXT("resting") : TEXT("");
		Text(FString::Printf(TEXT("%s   %s"), *Info.Row.DisplayName, Rank > 0 ? *FString::Printf(TEXT("%d %s"), Rank, *Info.RankNames[Rank]) : TEXT("silent")), 76, Y + 6, 28, bActive ? Info.Color : EvoHudColor::Dim);
		Text(Slot, 366, Y + 10, 18, EvoHudColor::Dim);
		Bar(78, Y + 42, 430, 7, R.Progress(I), Info.Color);

		FString Line = Info.Row.RaisedBy;
		if (R.HasTechnique(I))
		{
			FString State = TEXT("ready");
			if (I == Evo::Stillness) { State = Pawn.Sim.BreathReady() ? TEXT("HELD") : Info.Row.TechniqueHint; }
			if (I == Evo::Wind && Me.GoneCD > 0.f) { State = FString::Printf(TEXT("%.1f s"), Me.GoneCD); }
			if (I == Evo::Fire && Me.KindleT > 0.f) { State = FString::Printf(TEXT("BURNING %.0f s"), Me.KindleT); }
			else if (I == Evo::Fire && Me.KindleCD > 0.f) { State = FString::Printf(TEXT("%.0f s"), Me.KindleCD); }
			Line = I == Evo::Stillness ? FString::Printf(TEXT("%s: %s"), *Info.Row.TechniqueName, *State)
				: FString::Printf(TEXT("%s  %s: %s"), *Info.Row.TechniqueHint, *Info.Row.TechniqueName, *State);
		}
		Text(Line, 78, Y + 57, 20, EvoHudColor::Ink);
		Y += 96.f;
	}
}

void AEvoHUD::DrawFoeBars(const AEvoPawn& Pawn)
{
	for (const Evo::FFoe& F : Pawn.Sim.Foes)
	{
		if (F.HP >= F.MaxHP && F.Id != Pawn.Sim.P.LockId) { continue; }
		const FVector Screen = Project(FVector(F.Pos.X, F.Pos.Y, 215.0));
		if (Screen.Z <= 0.0) { continue; }
		Bar(static_cast<float>(Screen.X) / U - 60.f, static_cast<float>(Screen.Y) / U, 120, 8, F.HP / F.MaxHP, FLinearColor(0.42f, 0.02f, 0.02f));
	}
}

void AEvoHUD::DrawHelp()
{
	const TCHAR* Lines[] = {
		TEXT("WASD  Move        Shift  Sprint"), TEXT("Mouse or arrows  Camera        Q  Lock on"),
		TEXT("J / left click  Light attack"), TEXT("K / right click  Heavy attack"), TEXT("Space  Roll        Ctrl or G  Guard"),
		TEXT("C  Parry (yellow arcs only)"), TEXT("Orange arcs cannot be parried. Roll."), TEXT("R  Reave        F  Heal"),
		TEXT("V  Gone        T  Kindle  (at Chord)"), TEXT("At the ember:  E  Rest        X  Swap"), TEXT(""),
		TEXT("PLAYTEST"), TEXT("7 8 9  Raise Stillness, Wind, Fire"), TEXT("0  Reset ranks        L  Reload tables"), TEXT("H  Hide this") };
	const float Left = Canvas->ClipX / U - 520.f;
	DrawRect(EvoHudColor::Navy, Left * U, 40 * U, 470 * U, (UE_ARRAY_COUNT(Lines) * 29 + 24) * U);
	float Y = 52.f;
	for (const TCHAR* Line : Lines)
	{
		Text(Line, Left + 20.f, Y, 22, EvoHudColor::Ink);
		Y += 29.f;
	}
}
