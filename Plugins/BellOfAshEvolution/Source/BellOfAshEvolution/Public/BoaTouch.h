#pragma once
// Touch controls: which finger holds which button, the floating stick, and dragging to look.
// Plain C++, so Tests/touch_test.cpp can check it. Lengths are in units of a screen 1080 tall, whatever its real size.
#include <cmath>
#include <vector>

namespace Boa
{
	enum class ETouch { Light, Heavy, Roll, Guard, Magic, Magic2, Shoot, Flask, Lock, Switch, Rest, Class, Build, Evolve, Watch, Take, Vow, Forget, Close, Boss, Count };
	constexpr int Touches = static_cast<int>(ETouch::Count);
	constexpr unsigned Bit(ETouch Which) { return 1u << static_cast<int>(Which); }
	constexpr unsigned FightTouches = (1u << (static_cast<int>(ETouch::Lock) + 1)) - 1u - Bit(ETouch::Magic2) - Bit(ETouch::Shoot);	// Light to Lock, without the second power. Shoot lives in Magic: hold it

	struct FFinger { bool bDown = false; float X = 0, Y = 0; };
	struct FTouchSpot { float X = 0, Y = 0, R = 0; };

	// Where each power sits on the evolution ring. Your own is at the top.
	constexpr float RingHalfWide = 78.f, RingHalfTall = 36.f;
	inline FTouchSpot RingSpot(int Power, int Own, float Wide)
	{
		const float A = float(Power - Own) / 8.f * 6.2831853f - 1.5707963f;
		return { Wide * 0.3f + std::cos(A) * 285.f, 560.f + std::sin(A) * 285.f, RingHalfWide };
	}
	// The power under a finger, or -1
	inline int RingAt(float X, float Y, int Count, int Own, float Wide)
	{
		for (int I = 0; I < Count; ++I)
		{
			const FTouchSpot S = RingSpot(I, Own, Wide);
			if (std::fabs(X - S.X) <= RingHalfWide + 10.f && std::fabs(Y - S.Y) <= RingHalfTall + 10.f) { return I; }
		}
		return -1;
	}

	class FTouchPad
	{
	public:
		static constexpr int Fingers = 10;
		static constexpr float StickReach = 130.f, StickDead = 0.14f, HoldToShoot = 0.24f, ShootEvery = 0.4f, LookYaw = 0.0025f, LookPitch = 0.0018f;	// the browser game's drag speed

		float Side = 0, Ahead = 0;		// the stick, -1 to 1
		float Yaw = 0, Pitch = 0;		// how far this frame's drag turns the camera, in radians
		bool bTapped = false;			// a new touch that landed on no button
		float TapX = 0, TapY = 0;
		bool bStick = false;
		float StickX = 0, StickY = 0, KnobX = 0, KnobY = 0;

		bool Held(ETouch Which) const { return (Now & Bit(Which)) != 0; }
		bool Pressed(ETouch Which) const { return (Fresh & Bit(Which)) != 0; }

		// Attack buttons fan out from the bottom right, as in the browser game. Margin keeps clear of a notch or rounded corners.
		static FTouchSpot Spot(ETouch Which, float Wide, float Margin)
		{
			const float Right = Wide - Margin, Middle = Wide * 0.5f, Words = Wide * 0.55f;
			switch (Which)
			{
			case ETouch::Light: return { Right - 169, 889, 119 };
			case ETouch::Roll: return { Right - 407, 944, 97 };
			case ETouch::Heavy: return { Right - 163, 656, 91 };
			case ETouch::Guard: return { Right - 377, 731, 94 };
			case ETouch::Magic: return { Right - 357, 529, 86 };
			case ETouch::Magic2: return { Right - 163, 460, 80 };
			case ETouch::Flask: return { Right - 601, 955, 75 };
			case ETouch::Lock: return { Right - 560, 781, 66 };
			case ETouch::Shoot: return { Right - 535, 620, 66 };
			case ETouch::Switch: return { Right - 340, 350, 62 };
			case ETouch::Watch: return { Right - 66, 90, 62 };
			case ETouch::Rest: return { Middle - 340, 225, 74 };
			case ETouch::Class: return { Middle - 170, 225, 74 };
			case ETouch::Build: return { Middle, 225, 74 };
			case ETouch::Evolve: return { Middle + 170, 225, 74 };
			case ETouch::Boss: return { Middle + 340, 225, 74 };
			case ETouch::Take: return { Words + 60, 985, 70 };
			case ETouch::Vow: return { Words + 215, 985, 70 };
			case ETouch::Forget: return { Words + 370, 985, 70 };
			case ETouch::Close: return { Words + 525, 985, 70 };
			default: return {};
			}
		}

		// Shown has a Bit for each button on the screen. bMoves is false on screens without a stick or a camera.
		void Step(const std::vector<FFinger>& In, float Wide, float Margin, unsigned Shown, bool bMoves, float Dt = 1.f / 60)
		{
			unsigned Holding = 0;
			Fresh = 0; Side = Ahead = Yaw = Pitch = 0; bTapped = bStick = false;
			for (int I = 0; I < Fingers; ++I)
			{
				FHold& H = Hold[I];
				const FFinger F = I < static_cast<int>(In.size()) ? In[static_cast<size_t>(I)] : FFinger();
				if (!F.bDown) { H = FHold(); continue; }
				if (H.Job == EJob::None) { Land(H, F, Wide, Margin, Shown, bMoves); }
				if (H.Job == EJob::Button)
				{
					// A button that left the screen lets go. The finger must lift before it can press another.
					if (Shown & Bit(H.Button)) { Holding |= Bit(H.Button); } else { H.Job = EJob::Spent; }
				}
				else if (!bMoves) { H.Job = EJob::Spent; }
				else if (H.Job == EJob::Stick)
				{
					const float DX = F.X - H.X, DY = F.Y - H.Y, Far = std::sqrt(DX * DX + DY * DY), Push = Far / StickReach;
					const float Keep = Push > 1.f ? 1.f / Push : 1.f;
					bStick = true; StickX = H.X; StickY = H.Y; KnobX = H.X + DX * Keep; KnobY = H.Y + DY * Keep;
					if (Push > StickDead) { Side = DX / StickReach * Keep; Ahead = -DY / StickReach * Keep; }
				}
				else if (H.Job == EJob::Look) { Yaw += (F.X - H.X) * LookYaw; Pitch += (F.Y - H.Y) * LookPitch; H.X = F.X; H.Y = F.Y; }
			}
			Fresh = Holding & ~Now;
			// One magic button: a tap casts the spell, holding it fires quick shots until it is let go
			if ((Shown & Bit(ETouch::Magic)) && !(Shown & Bit(ETouch::Shoot)))
			{
				const unsigned M = Bit(ETouch::Magic);
				if (Fresh & M) { MagicFor = 0; Fresh &= ~M; }
				else if (Holding & M) { const bool bWas = MagicFor >= HoldToShoot; MagicFor += Dt; if (!bWas && MagicFor >= HoldToShoot) { Fresh |= Bit(ETouch::Shoot); } else if (bWas && MagicFor >= HoldToShoot + ShootEvery) { MagicFor -= ShootEvery; Fresh |= Bit(ETouch::Shoot); } }
				else if ((Now & M) && MagicFor < HoldToShoot) { Fresh |= M; }
			}
			Now = Holding;
		}
		void Clear() { *this = FTouchPad(); }

	private:
		enum class EJob { None, Button, Stick, Look, Spent };
		struct FHold { EJob Job = EJob::None; ETouch Button = ETouch::Count; float X = 0, Y = 0; };
		FHold Hold[Fingers];
		unsigned Now = 0, Fresh = 0;
		float MagicFor = 0;

		void Land(FHold& H, const FFinger& F, float Wide, float Margin, unsigned Shown, bool bMoves)
		{
			// The nearest button, with a little forgiveness around its edge
			float Best = 1.15f;
			for (int B = 0; B < Touches; ++B)
			{
				if (!(Shown & (1u << B))) { continue; }
				const FTouchSpot S = Spot(static_cast<ETouch>(B), Wide, Margin);
				const float Off = std::sqrt((F.X - S.X) * (F.X - S.X) + (F.Y - S.Y) * (F.Y - S.Y)) / S.R;
				if (Off < Best) { Best = Off; H.Job = EJob::Button; H.Button = static_cast<ETouch>(B); }
			}
			H.X = F.X; H.Y = F.Y;
			if (H.Job == EJob::Button) { return; }
			bTapped = true; TapX = F.X; TapY = F.Y;
			bool bHasStick = false;
			for (const FHold& Other : Hold) { bHasStick |= Other.Job == EJob::Stick; }
			H.Job = !bMoves ? EJob::Spent : F.X < Wide * 0.4f && F.Y > 270.f && !bHasStick ? EJob::Stick : EJob::Look;
		}
	};
}
