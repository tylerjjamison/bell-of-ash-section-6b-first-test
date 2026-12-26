// What the game sounds like when the recorded bank is installed. Part of BoaGame.cpp; the browser version runs it too.
// PlayFile and PlaySong are the only two functions that differ between Unreal and the browser.

bool ABoaPawn::Cue(const std::string& Key, float Volume, const FVector& At)
{
	Boa::FHeard Out; if (!Tables->Bank.Pick(Key, Clock, FMath::FRandRange(0.f, 0.999f), FMath::FRandRange(0.f, 1.f), Out)) { return false; }
	if (!Out.File.empty()) { PlayFile(Out.File, static_cast<float>(Out.Volume) * Volume, static_cast<float>(Out.Pitch), static_cast<float>(Out.Range), At); }
	return true;
}
void ABoaPawn::Noise(EEvoSound Kind, float Volume, float Tone) { if (!bAnswered) { EvoAudio::Play(this, Kind, Volume, Tone); } }

static const char* SurfaceKey(Boa::ESurface What)
{
	switch (What) { case Boa::ESurface::Wet: return "Water"; case Boa::ESurface::Bone: return "Bone"; case Boa::ESurface::Bronze: return "Armor"; case Boa::ESurface::Cloth: return "Flesh"; default: return "Stone"; }
}
static Boa::EPrinciple CastPower(const Boa::FSim& Sim) { return Sim.P.Art == Boa::EArt::Sign ? Sim.Sign().Power : Sim.Lead(); }

// True when a recording answers for this event, so the sound made in code stays quiet and nothing plays twice
bool ABoaPawn::HearEvent(const Boa::FEvent& E, const FVector& Where)
{
	using Boa::EEvent;
	const std::string Power = Boa::PowerName(Sim.C.Principle), Boss = Boa::FoeName(Sim.C.Foe);
	const auto Cast = [&](Boa::EPrinciple Which) { return Cue(std::string("Cast_") + Boa::PowerName(Which), 1.f, Where); };
	const auto KindNear = [&]() -> std::string { const int32 Who = BodyNear(Where, 130.f); return Who < 0 ? std::string() : Sim.C.Foes[static_cast<size_t>(Bodies[Who].Kind)].Name; };
	switch (E.Kind)
	{
	case EEvent::Hit:
	{
		// The material first, then the fighter's own power under it
		const std::string Who = KindNear(); const Boa::ESurface What = Who.empty() ? Sim.C.Body : Sim.C.Foes[static_cast<size_t>(Bodies[BodyNear(Where, 130.f)].Kind)].Body;
		if (!Who.empty()) { Cue("Pain_" + Who, 0.8f, Where); }
		if (Sim.P.State == Boa::EPlayer::Light || Sim.P.State == Boa::EPlayer::Heavy || IsArt()) { const bool bAnswer = Cue(std::string("Hit_") + SurfaceKey(What), E.bBig ? 1.f : 0.72f, Where); if (bAnswer) { Cue("Contact_" + Power, 1.f, Where); } return bAnswer; }
		return Cue(std::string("Impact_") + Boa::PowerName(CastPower(Sim)), 0.8f, Where);
	}
	case EEvent::Echo: return Cue(std::string("Hit_") + SurfaceKey(Sim.C.Body), 0.4f, Where);
	case EEvent::Parry: return Cue("Parry", 1.f, Where);
	case EEvent::Block: return Cue("Block", 1.f, Where);
	case EEvent::Braced: case EEvent::Deflected: return Cue("Block", 1.1f, Where);
	case EEvent::Shielded: return Cue("Hit_Shield", E.bBig ? 1.f : 0.8f, Where);
	case EEvent::GuardBreak: case EEvent::PostureBreak: return Cue("GuardBreak", 1.f, Where);
	case EEvent::Hurt: return Cue("Hurt", 1.f, Where);
	case EEvent::Roll: Cue(Tables->HeroRow == TEXT("Unbroken") || Tables->HeroRow == TEXT("King") || Tables->HeroRow == TEXT("Hundredweight") ? "Armor" : "Cloth", 1.f, Where); return Cue("Roll", 1.f, Where);
	case EEvent::Land: Cue(std::string("Step_") + Boa::GroundAt(Sim, E.X, E.Y), 1.3f, Where); return Cue("Land", 1.f, Where);
	case EEvent::Drink: return Cue("Drink", 1.f, Where);
	case EEvent::Rewound: return Cue("Phase", 1.f, Where);
	case EEvent::Heal: return Cue("Heal", 1.f, Where);
	case EEvent::Shot: return Cue("Shot", 1.f, Where);
	case EEvent::ShotGone: return Cue("ShotGone", 1.f, Where);
	// Spells. A fused art says so, and its two powers stay quiet under it
	case EEvent::Breath: return Cast(Boa::EPrinciple::Stillness);
	case EEvent::Gale: return Cast(Boa::EPrinciple::Wind);
	case EEvent::Cinder: return Cast(Boa::EPrinciple::Fire);
	case EEvent::Sun: return Cast(Boa::EPrinciple::Heat);
	case EEvent::Rage: return Cast(Boa::EPrinciple::Anger);
	case EEvent::Tide: return Cast(Boa::EPrinciple::Water);
	case EEvent::Rime: return Cast(Boa::EPrinciple::Cold);
	case EEvent::Cut: return Cast(Boa::EPrinciple::Essentialism);
	case EEvent::Fused: return Cue("Fused", 1.f, Where);
	case EEvent::Sign: if (IsArt()) { HearSwing(true); return Tables->Bank.bOn; } return Cast(Sim.Sign().Power);
	case EEvent::ArtBeat: if (Sim.Sign().Kind == Boa::EKind::Leap) { Cue("Contact_" + Power, 1.4f, Where); return Cue("Slam", 1.f, Where); } HearSwing(E.bBig); return Tables->Bank.bOn;
	case EEvent::Stance: HearSwing(true); return Cue("Parry", 1.f, Where);
	// Enemies
	case EEvent::BossSwing:
	{
		const std::string Who = KindNear(); return Cue("Weapon_" + (Who.empty() ? Tables->BossSound : Tables->FoeSounds[static_cast<size_t>(Bodies[BodyNear(Where, 130.f)].Kind)]) + (Who.empty() ? "_Heavy" : ""), Who.empty() ? 1.f : 0.8f, Where);
	}
	case EEvent::Slam: return Cue("Slam", E.bBig ? 1.f : 0.7f, Where);
	case EEvent::FoeWake: { const std::string Who = KindNear(); if (Boa::FoesAwake(Sim) <= 1 && !Sim.B.bActive) { Cue("Threat", 1.f, Where); } return Cue("Wake_" + (Who.empty() ? std::string("Gravedigger") : Who), 1.f, Where); }
	case EEvent::FoeDown: return Cue("Fall", 1.f, Where);
	case EEvent::Alarm: Cue("Wake_Lanternist", 1.2f, Where); return false;	// the little bell is made in code
	case EEvent::Wake: Cue("Roar_" + Boss, 1.f, Where); return Cue("Stinger_" + Boss, 1.f, Where);
	case EEvent::Phase: Cue("Roar_" + Boss, 0.9f, Where); return Cue("Phase", 1.f, Where);
	case EEvent::Won: return Cue("Won", 1.f, Where);
	case EEvent::Died: Cue("Death", 1.f, Where); return Cue("Died", 1.f, Where);
	// The world
	case EEvent::Lit: Cue("Kindle", 1.f, Where); return Cue("Rest", 1.f, Where);
	case EEvent::Relit: return Cue("Kindle", 1.f, Where);
	case EEvent::Bell: { const FVector Gate = BoaLook::At(Sim.C.Map.GateX, Boa::Room.Y); Cue("Chains", 1.f, Gate); Cue("Gate", 1.f, Gate); return false; }	// the great bell itself is made in code
	case EEvent::End: return Cue("GateOpen", 1.f, Where);
	case EEvent::Essence: return Cue("Essence", 1.f, Where);
	case EEvent::FlaskFound: return Cue("FlaskFound", 1.f, Where);
	case EEvent::Found: return Cue("ClassUnlock", 1.f, Where);
	case EEvent::Evolved: case EEvent::Level: return Cue("LevelUp", 1.f, Where);
	case EEvent::Flood: Cue("Flood", 1.f, Where); return false;
	case EEvent::Wall: case EEvent::BossWall: return Cue(std::string("Hit_") + SurfaceKey(Sim.C.Walls), E.bBig ? 0.8f : 0.55f, Where);
	case EEvent::Requiem: case EEvent::Choir: Cue("Bones", 1.f, Where); return false;
	case EEvent::Plant: case EEvent::Bone: return Cue("Bones", 0.6f, Where);
	default: return false;
	}
}
// One swing, heard as the weapon moves. A fighter's own layer sounds once for the whole swing, four arms or not
void ABoaPawn::HearSwing(bool bHeavyBlow)
{
	if (Cue("Weapon_" + Tables->WeaponSound + (bHeavyBlow ? "_Heavy" : ""), 1.f, HeroAt)) { Cue(std::string("Swing_") + TCHAR_TO_UTF8(*Tables->HeroRow.ToString()), 1.f, HeroAt); }
}
// A foot has come down: the ground, the power under it, and one small layer of the fighter's own
void ABoaPawn::HearStep(const AEvoFighterVisual& Who, const FVector& At, const std::string& Class, float Weight)
{
	if (Who.Planted < 0) { return; }
	const double X = At.X / BoaLook::Scale + Boa::Room.X, Y = At.Y / BoaLook::Scale + Boa::Room.Y; const float Loud = Weight * (Who.Planted == 2 ? 1.25f : FMath::Clamp(0.45f + Who.Pace() / 700.f, 0.45f, 1.15f));
	if (!Cue(std::string("Step_") + Boa::GroundAt(Sim, X, Y), Loud, At) || Class.empty()) { return; }
	Cue(std::string("Foot_") + Boa::PowerName(Sim.C.Principle), Loud, At); Cue("Foot_" + Class, Loud, At);
}
void ABoaPawn::HearAll()
{
	if (!Tables->Bank.bOn) { return; }
	const Boa::FPlayer& P = Sim.P;
	const bool bSwing = P.State == Boa::EPlayer::Light || P.State == Boa::EPlayer::Heavy; const float T = static_cast<float>(P.T);
	if (!bSwing || T < SwungAt) { bSwung = false; }
	SwungAt = T; if (bSwing && !bSwung && T >= Sim.Move().WindUp - 0.02) { bSwung = true; HearSwing(P.State == Boa::EPlayer::Heavy); }
	if (P.State != Boa::EPlayer::Dead) { HearStep(*Hero, HeroAt, TCHAR_TO_UTF8(*Tables->HeroRow.ToString()), 1.f); }
	if (Sim.C.Foe == Boa::EFoe::Jailer && Sim.B.bAlive && Foe->Planted >= 0) { Cue("HeavyStep", 1.f, BossAt); }
	for (int32 I = 0; I < Bodies.Num(); ++I)
	{
		const FBody& U = Bodies[I]; if (U.Foe < 0 || !U.bPlaced || Crowd[I]->Planted < 0 || !Sim.Foes[static_cast<size_t>(U.Foe)].bAlive) { continue; }
		if (U.Kind == 4) { Cue("HeavyStep", 0.7f, U.At); } else { HearStep(*Crowd[I], U.At, std::string(), 0.5f); if (U.Kind == 2) { Cue("Clank", 0.6f, U.At); } }
	}
	// Music and air. Enemies on the road only press the music down a little: it has no fight of its own
	const std::string Song = Boa::SongFor(Sim, Tables->Bank); const auto At = Tables->Bank.Rows.find(Song); const float Low = !Sim.B.bActive && Boa::FoesAwake(Sim) > 0 ? 0.45f : P.Riposte > 0.0 || BannerAge < 1.2f ? 0.7f : 1.f;
	PlaySong(0, At == Tables->Bank.Rows.end() ? std::string() : At->second.Files[0], At == Tables->Bank.Rows.end() ? 0.f : static_cast<float>(At->second.Volume) * Low, At == Tables->Bank.Rows.end() ? std::string() : At->second.Next);
	const auto Air = Tables->Bank.Rows.find(Boa::AirFor(Sim)); if (Air != Tables->Bank.Rows.end()) { PlaySong(1, Air->second.Files[0], static_cast<float>(Air->second.Volume), std::string()); }
}
