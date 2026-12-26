// The Unreal game's fight, animation, effects and camera, playable in a browser. Reuses Tools/Reveal/film.cpp, which runs the
// code cut out of BoaGame.cpp and EvoVisuals.cpp. page.js calls the functions marked OUT and draws what they return.
#include "shim.h"
#include "tables.h"	// the CSV tables as text, made by build.sh
namespace std { struct BoaTable : istringstream { explicit BoaTable(const string& Path) : istringstream(BoaTables(Path)) {} }; }
#define ifstream BoaTable
#define main FilmMain
#include "film.cpp"
#undef main
#include "BoaTouch.h"
#define OUT(Name) extern "C" __attribute__((export_name(#Name)))

static const std::vector<std::string>& Heroes() { static const std::vector<std::string> All = RowNames("/DT_BoaClasses.csv"); return All; }
static const char* const Foes[] = { "Ossric", "Vesna", "Corvane", "Jailer", "Glutton" };
static const float RoomWide = 840;

struct FGame
{
	FTables Tab; ABoaPawn Pw; FCam Cam; FLight Spell, Lamp; AEvoFx Fx; AEvoFighterVisual Hero, Foe;
	AEvoFighterVisual Folk[16];	// bodies for the enemies of the road
	FArena Arena; FModel Room; FWorld World; std::vector<FV3> Fires; FV3 Lantern; int ClassAt = 0; bool bMap = false; std::string Heard;
	bool bWatched = false; int BossAt = 0, Deaths = 0, Wins = 0;
	std::string By;	// what hurt you last, for the advice after a death
	double WonTime = 0; int WonHits = 0, WonParries = 0, WonFlasks = 0;
};
static FGame* G = nullptr;
static Boa::FTouchPad Touch;
static std::vector<Boa::FFinger> Fingers(Boa::FTouchPad::Fingers);
static std::vector<float> Mat, Glows, Solids;	// matrices, then x y z r g b for each corner of the glowing and the solid effects
static std::vector<int> Kinds;
static std::string Text;
static bool bTouch = false, bBank = false;
static float Wide = 1920, Margin = 0;

static std::string Quote(const char* S) { std::string O = "\""; for (; *S; ++S) { if (*S == '"' || *S == '\\') { O += '\\'; } O += *S; } return O + "\""; }
static void Add(const char* Format, ...) { char B[900]; va_list A; va_start(A, Format); vsnprintf(B, sizeof B, Format, A); va_end(A); Text += B; }
static FV3 LanternAt(const Boa::FConfig& C) { return BoaLook::Scene(BoaLook::At(C.T.StartX - 45, Boa::Room.Y - 62)); }
static std::vector<FV3> FiresAt() { std::vector<FV3> O; for (double A : Boa::Braziers) { O.push_back({ float(std::cos(A) * (RoomWide - 56)), float(std::sin(A) * (RoomWide - 56)), 0 }); } return O; }

// ---------- Starting ----------
// Journey is Ember, Essence, the four raised abilities, the bell, the warden beaten. With bMap the whole road is there.
static Boa::FJourney Carried;
OUT(journey) void Journey(int Ember, int Essence, int Vigor, int Endurance, int Strength, int Intelligence, int Bell, int Won, int Luck, int Faith, int Still, int Deeds) { Carried = Boa::FJourney(); Carried.Ember = Ember; Carried.Essence = Essence; Carried.Up[0] = Vigor; Carried.Up[1] = Endurance; Carried.Up[2] = Strength; Carried.Up[3] = Intelligence; Carried.Up[4] = Luck; Carried.Up[5] = Faith; Carried.Up[6] = Still; Carried.bBell = Bell != 0; Carried.bWon = Won != 0; Carried.Deeds = Deeds; }
// The page says so when it holds the recordings
static std::vector<Boa::FEvolution> CarriedPath; static int CarriedDrop[3];
OUT(clearPath) void ClearPath() { CarriedPath.clear(); }
OUT(addPath) void AddPath(int Power, int Vow, int Gift) { CarriedPath.push_back({ static_cast<Boa::EPrinciple>(Power), Vow != 0, Gift != 0 }); }
OUT(drop) void Drop(int Count, int X, int Y) { CarriedDrop[0] = Count; CarriedDrop[1] = X; CarriedDrop[2] = Y; }
// What a journey holds besides its numbers: the powers taken, and what lies where you fell
OUT(kept) const char* Kept()
{
	const Boa::FSim& S = G->Pw.Sim; Text = "{\"path\":["; for (size_t I = 0; I < S.C.Path.size(); ++I) { Add("%s[%d,%d,%d]", I ? "," : "", int(S.C.Path[I].Power), S.C.Path[I].bVow, S.C.Path[I].bGift); }
	Add("],\"points\":%d,\"found\":%d,\"brew\":%d,\"drop\":[%d,%.0f,%.0f]}", S.Points, S.FlasksFound, S.Brew, S.Dropped, S.DropX, S.DropY); return Text.c_str();
}
OUT(bank) void Bank(int On) { bBank = On != 0; if (G) { G->Tab.Bank.bOn = bBank; } }
// Tester is a row of DT_BoaTesters counted from 0, or -1 for a person. Keep holds on to the evolutions you have.
OUT(start) void Start(int Class, int Boss, int Level, int Build, int Tester, int Points, int Keep, unsigned Seed, int Map)
{
	std::vector<Boa::FEvolution> Path; Boa::EArt Chosen = Boa::EArt::Own; Boa::EPrinciple GiftOf = Boa::EPrinciple::Anger; bool bGift = false, bTook = false; int Falls = 0, Found = 0, Brew = 0; Boa::EPrinciple Free = Boa::EPrinciple::Stillness; int Signed = 0;
	if (G && Keep) { Free = G->Pw.Sim.Free; Signed = G->Pw.Sim.Signed; if (G->BossAt == Boss) { Falls = G->Pw.Sim.Falls; } const auto& S = G->Pw.Sim; Path = S.C.Path; Chosen = S.Chosen; Points = S.Points; bGift = S.bBossGift; GiftOf = S.GiftOf; Found = S.FlasksFound; Brew = S.Brew; bTook = G->BossAt == Boss && !S.bFlask; }
	delete G; G = new FGame(); G->BossAt = Boss; G->ClassAt = Class; G->bMap = Map != 0; Snds.clear(); Played.clear(); Songs[0] = Songs[1] = "";
	FTables& Tab = G->Tab; Tab.Load("", Heroes()[size_t(Class)], Level, Foes[Boss], Map != 0); Tab.Bank.bOn = bBank;
	FRow Extra = Csv("/DT_BoaBuilds.csv").at(size_t(Build)); const auto N = [&](const char* K) { return std::atof(Extra.at(K).c_str()); };
	Tab.Fight.Vigor += N("Vigor"); Tab.Fight.Endurance += N("Endurance"); Tab.Fight.Strength += N("Strength"); Tab.Fight.Intelligence += N("Intelligence"); Tab.Fight.Luck += N("Luck"); Tab.Fight.Faith += N("Faith"); Tab.Fight.Still += N("Stillness");
	ABoaPawn& Pw = G->Pw; Pw.Tables = &Tab; Pw.Sim.C = Tab.Fight; Pw.Sim.C.Path = Path; Pw.Sim.C.bBook = true; Pw.Sim.Chosen = Chosen; Pw.Sim.Free = Free; Pw.Sim.Signed = Signed; Pw.Sim.Falls = Falls; Pw.Sim.Points = Points; Pw.Sim.bBossGift = bGift; Pw.Sim.GiftOf = GiftOf;
	G->Lantern = LanternAt(Tab.Fight); G->Fires = FiresAt(); G->Arena = BuildArena(RoomWide, G->Lantern, Tab.Look, Tab.Dress, Map != 0); G->Room = BuildBellRoom(RoomWide, G->Lantern, G->Fires);
	if (Map)
	{
		const Boa::FMap& M = Tab.Fight.Map; std::vector<FYard> Yards; std::vector<FMark> Marks;
		for (const auto& A : M.Areas) { const FVector L = BoaLook::At(A.X0, A.Y0), H = BoaLook::At(A.X1, A.Y1); Yards.push_back({ A.Name, float(L.X), float(L.Y), float(H.X), float(H.Y) }); }
		const auto Mark = [&](const Boa::FSpot& S) { const FVector P = BoaLook::At(S.X, S.Y); Marks.push_back({ S.Name, float(P.X), float(P.Y), float(S.R * BoaLook::Scale) }); };
		for (const auto* L : { &M.Blocks, &M.Embers, &M.Notes, &M.Tales }) { for (const auto& One : *L) { Mark(One); } } { Boa::FSpot Iron; Iron.Name = "Gate"; Iron.X = M.GateX; Iron.Y = Boa::Room.Y + 10; Mark(Iron); }
		G->World = BuildWorld(Yards, Marks); Pw.Torches = G->World.Torches; int Kind = 0, Of = 0;
		for (AEvoFighterVisual& V : G->Folk) { V.Model = BuildFoe(ABoaPawn::FoeModel(Kind)); Pw.Crowd.Add(&V); if (++Of >= CrowdOf[Kind]) { ++Kind; Of = 0; } }
		if (!Keep) { Pw.Sim.Resume(Carried); Pw.Sim.C.Path = CarriedPath; for (int I = 0; I < 3; ++I) { Pw.Sim.Owed(); } } Pw.Sim.Dropped = CarriedDrop[0]; Pw.Sim.DropX = CarriedDrop[1]; Pw.Sim.DropY = CarriedDrop[2];
	}
	for (FModel* M : { &G->Arena.Model, &G->Room }) { for (auto& Node : M->Nodes) { for (auto& Part : Node.Parts) { Part.Clear(); } } }
	G->Hero.Model = BuildHero(Heroes()[size_t(Class)]); G->Foe.Model = BuildBoss(Foes[Boss]);
	Pw.Camera = &G->Cam; Pw.MagicLight = &G->Spell; Pw.LampLight = &G->Lamp; Pw.Fx = &G->Fx; Pw.Hero = &G->Hero; G->Hero.Gait = Tab.Gait; Pw.Foe = &G->Foe; Pw.bTouch = bTouch;
	Pw.Sim.FlasksFound = Found; Pw.Sim.Brew = Brew; Pw.RefreshMagic(); Pw.Sim.Reset(Seed); if (bTook) { Pw.Sim.bFlask = false; } FMath::S = Seed * 77 + 5;
	Pw.HeroAt = Pw.HeroWas = BoaLook::At(Pw.Sim.P.X, Pw.Sim.P.Y); Pw.BossAt = Pw.BossWas = BoaLook::At(Pw.Sim.B.X, Pw.Sim.B.Y);
	Touch.Clear();
	if (Tester >= 0)
	{
		G->bWatched = true; Boa::FPersona Who; FRow R = Csv("/DT_BoaTesters.csv").at(size_t(Tester));
#define X(Name) Who.Name = std::atof(R.at(#Name).c_str());
		BOA_TESTER(X)
#undef X
		Pw.Tester.Begin(Who, Seed * 7919 + 13);
	}
	else { Pw.Banner(Tab.Boss.Title, Tab.Boss.Line, Tab.BossColor); }
}

// Flasks found and brewed, kept with a journey
OUT(carry) void Carry(int Found, int Brew) { Boa::FSim& S = G->Pw.Sim; S.FlasksFound = Found; S.Brew = Brew; S.P.Flasks = S.MaxFlasks(); S.bFlask = S.bFlask && Found < S.C.T.FlaskFindMost; }

// ---------- Shapes ----------
// 0 arena, 1 bell room, 100 on fighters, 200 on bosses. Coarse above 1 makes simpler shapes for slower machines.
static FModel Shape;
OUT(shape) const char* MakeShape(int Which, float Coarse)
{
	const FTables& Tab = G->Tab; Shape = FModel();
	if (Which == 0) { Shape = BuildArena(RoomWide, G->Lantern, Tab.Look, Tab.Dress, G->bMap).Model; Sculpt(Shape, Tab.Look, 150 * Coarse); }
	else if (Which == 1) { Shape = BuildBellRoom(RoomWide, G->Lantern, G->Fires); Sculpt(Shape, Tab.Look, 30); }
	else if (Which == 2) { Shape = G->World.Model; Sculpt(Shape, Tab.Look, 150 * Coarse); }
	else if (Which >= 300) { Shape = BuildFoe(ABoaPawn::FoeModel(Which - 300)); Sculpt(Shape, Tab.Look, 6.f * Coarse); }
	else if (Which < 200) { Shape = BuildHero(Heroes()[size_t(Which - 100)]); Sculpt(Shape, Tab.Look, 4.5f * Coarse); }
	else { Shape = BuildBoss(Foes[Which - 200]); Sculpt(Shape, Tab.Look, (Which == 201 ? 4.5f : 9.f) * Coarse); }
	Text = "[";
	for (size_t I = 0; I < Shape.Nodes.size(); ++I)
	{
		for (int S = 0; S < NumSlots; ++S)
		{
			FPart& P = Shape.Nodes[I].Parts[S]; if (P.Tris.empty()) { continue; }
			for (auto* List : { &P.Pos, &P.Normal }) { const float K = List == &P.Pos ? 0.01f : 1.f; for (FV3& V : *List) { V = { V.Y * K, V.Z * K, -V.X * K }; } }
			if (P.Ash.size() != P.Pos.size()) { P.Ash.assign(P.Pos.size(), FV3{ 0, 1, 0 }); }
			Add("%s[%zu,\"%s\",%zu,%zu,%zu,%zu,%zu,%zu]", Text.size() > 1 ? "," : "", I, SlotName(S), P.Pos.size(), size_t(P.Pos.data()), size_t(P.Normal.data()), size_t(P.Ash.data()), P.Tris.size(), size_t(P.Tris.data()));
		}
	}
	Text += "]"; return Text.c_str();
}
// The joints of a fighter, for a body that is hung on them: kind, index, parent, and where each starts
float Bare = 0;
OUT(bare) void Hall(int On) { Bare = float(On); }
OUT(rig) const char* Rig(int Hero)
{
	const FModel M = BuildHero(Heroes()[size_t(Hero)]); Text = "{\"joints\":["; for (size_t I = 0; I < M.Nodes.size(); ++I) { const FNode& N = M.Nodes[I]; Add("%s[%d,%d,%d,%.1f,%.1f,%.1f,%.1f]", I ? "," : "", int(N.Kind), N.Index, N.Parent, N.Pivot.X, N.Pivot.Y, N.Pivot.Z, N.Long); }
	Add("],\"blade\":%.1f,\"tall\":%.3f}", M.BladeLength, M.Tall); return Text.c_str();
}
OUT(shapeDone) void ShapeDone() { Shape = FModel(); }
OUT(scene) const char* Scene()
{
	Text = "{\"torches\":["; const auto& T = G->Arena.Torches;
	for (size_t I = 0; I < T.size(); ++I) { Add("%s[%f,%f,%f]", I ? "," : "", T[I].X, T[I].Y, T[I].Z); }
	Text += "],\"road\":["; for (size_t I = 0; I < G->World.Torches.size(); ++I) { const FV3& P = G->World.Torches[I]; Add("%s[%f,%f,%f]", I ? "," : "", P.X, P.Y, P.Z); }
	Text += "],\"fires\":["; for (size_t I = 0; I < G->Fires.size(); ++I) { Add("%s[%f,%f]", I ? "," : "", G->Fires[I].X, G->Fires[I].Y); }
	const FV3 S = Rotate(SunTurn(G->Tab.Look), { 1, 0, 0 }); Add("],\"lantern\":[%f,%f],\"sun\":[%f,%f,%f],\"pal\":{", G->Lantern.X, G->Lantern.Y, S.X, S.Y, S.Z);
	for (int I = 0; I < NumSlots; ++I) { const auto& C = G->Tab.Palette.Colors[I]; Add("%s\"%s\":[%f,%f,%f,%f]", I ? "," : "", SlotName(I), C.R, C.G, C.B, G->Tab.Palette.Glow[I]); }
	Text += "}}"; return Text.c_str();
}

// ---------- Controls ----------
static unsigned Shown(bool bPlaying)
{
	using Boa::Bit; using Boa::ETouch;
	const Boa::FSim& S = G->Pw.Sim; if (!bPlaying || G->bWatched) { return 0; }
	unsigned Out = Boa::FightTouches & ~Bit(ETouch::Switch);	// the page draws the spell book itself
	if (S.NearLantern()) { Out |= Bit(ETouch::Rest) | Bit(ETouch::Evolve) | Bit(ETouch::Class); }
	return Out;
}
OUT(finger) void Finger(int I, int Down, float X, float Y) { if (I >= 0 && I < Boa::FTouchPad::Fingers) { Fingers[size_t(I)] = { Down != 0, X, Y }; if (Down) { bTouch = true; } } }
OUT(touching) void Touching(int On) { bTouch = On != 0; if (G) { G->Pw.bTouch = bTouch; } }
// Holds: 1 guard, 2 dodge, 4 heavy. Presses: 1 light, 2 heavy, 4 magic, 8 second power, 16 shoot, 32 flask, 64 lock, 128 rest, 256 switch, 512 turn round.
// The answer says which menu a touch asked for: 1 evolve, 2 change fighter.
static float Since = 0;	// seconds since fingers were last read
OUT(input) int Input(float Ahead, float Side, float Yaw, float Pitch, unsigned Holds, unsigned Presses, float ScreenWide, float ScreenMargin)
{
	using Boa::ETouch; using Boa::EAct;
	ABoaPawn& Pw = G->Pw; Boa::FSim& S = Pw.Sim; Wide = ScreenWide; Margin = ScreenMargin;
	Touch.Step(Fingers, Wide, Margin, Shown(true), true, Since); Since = 0;
	if (G->bWatched) { return 0; }
	Pw.Yaw += Yaw + Touch.Yaw; Pw.Pitch = FMath::Clamp(Pw.Pitch + Pitch + Touch.Pitch, 0.06f, 1.1f);
	Ahead += Touch.Ahead; Side += Touch.Side;
	S.MoveX = FMath::Cos(Pw.Yaw) * Ahead - FMath::Sin(Pw.Yaw) * Side; S.MoveY = FMath::Sin(Pw.Yaw) * Ahead + FMath::Cos(Pw.Yaw) * Side;
	S.Guard((Holds & 1) || Touch.Held(ETouch::Guard)); S.Dodge((Holds & 2) || Touch.Held(ETouch::Roll));
	S.HoldHeavy((Holds & 4) || Touch.Held(ETouch::Heavy));
	const auto Hit = [&](unsigned Bit, ETouch Which) { return (Presses & Bit) || Touch.Pressed(Which); };
	if (Hit(1, ETouch::Light)) { S.Press(EAct::Light); } if (Hit(2, ETouch::Heavy)) { S.Press(EAct::Heavy); }
	if (Hit(4, ETouch::Magic)) { S.Press(EAct::Magic); } if (Hit(8, ETouch::Magic2)) { S.Press(EAct::Magic2); }
	if (Hit(16, ETouch::Shoot)) { S.Press(EAct::Shot); } if (Hit(32, ETouch::Flask)) { S.Press(EAct::Flask); }
	if (Hit(64, ETouch::Lock)) { S.ToggleLock(); }
	if (Hit(128, ETouch::Rest) && S.Rest()) { Pw.bCameraPlaced = false; Pw.HandleEvents(); }
	if (Presses & 1024) { S.Press(EAct::Art); }
	if (Presses & 512) { Pw.Yaw += UE_PI; S.bLock = false; }
	if (Hit(256, ETouch::Switch)) { S.PickNext(); Pw.RefreshMagic(); }
	return Touch.Pressed(ETouch::Evolve) ? 1 : Touch.Pressed(ETouch::Class) ? 2 : 0;
}
// What is in reach: 1 an ember, 2 the bell, 3 an inscription
OUT(use) int Use() { ABoaPawn& Pw = G->Pw; if (G->bWatched) { return 0; } const Boa::EUse U = Pw.Sim.Use(); Pw.HandleEvents(); return int(U); }
// The people of the road: what is said to them, and a world that waits while they talk
OUT(tale) int Tale(int To) { const int Done = G->Pw.Sim.Answer(Boa::EAnswer(To)); G->Pw.HandleEvents(); return Done; }
static bool bHeld = false; OUT(hold) void Hold(int On) { bHeld = On != 0; }
OUT(raise) int Raise(int Stat) { const int Done = G->Pw.Sim.LevelUp(Stat); G->Pw.HandleEvents(); return Done; }
// Casts a page of the book, counted from 0, or only takes it in hand
OUT(spell) void Spell(int I, int Cast)
{
	ABoaPawn& Pw = G->Pw; const auto Book = Pw.Sim.Book(); if (G->bWatched || I < 0 || size_t(I) >= Book.size()) { return; }
	Pw.Sim.Pick(Book[size_t(I)]); if (Cast) { Pw.Sim.Press(Boa::EAct::Magic); } Pw.RefreshMagic();
}
OUT(letGo) void LetGo() { G->Pw.Sim.ReleaseAll(); G->Pw.Sim.MoveX = G->Pw.Sim.MoveY = 0; Touch.Clear(); for (auto& F : Fingers) { F.bDown = false; } }

// Jumps a boss to a later phase, for checking pictures
OUT(phase) void Phase(int To) { Boa::FBoss& B = G->Pw.Sim.B; B.Phase = To; B.bPending = true; B.HP = B.MaxHP * (To == 3 ? .33 : .66); B.State = Boa::EBoss::Rest; B.T = 0; B.Rest = 1; }

// ---------- Evolving ----------
// Only the checks use this: stand somewhere, look somewhere
OUT(put) void Put(float X, float Y, float Yaw, float HP) { ABoaPawn& Pw = G->Pw; Pw.Sim.P.X = X; Pw.Sim.P.Y = Y; if (HP > 0) { Pw.Sim.P.HP = HP; } if (Yaw > -90) { Pw.Yaw = Yaw; Pw.Sim.P.Face = Yaw; Pw.bCameraPlaced = false; } }
OUT(evolution) const char* Evolution()
{
	const Boa::FSim& S = G->Pw.Sim; Text = "{"; Add("\"own\":%d,\"second\":%d,\"stage\":%d,\"points\":%d,\"near\":%d,\"form\":", int(S.C.Principle), int(S.Second()), S.Stage(), S.Points, S.NearLantern());
	Text += Quote(*G->Tab.FormName(S)) + ",\"powers\":[";
	for (int I = 0; I < Boa::Powers; ++I) { const auto P = static_cast<Boa::EPrinciple>(I); Add("%s{\"id\":\"%s\",\"has\":%d,\"now\":%.3f,\"next\":%.3f,\"may\":%d,\"vow\":%d,\"gap\":%d}", I ? "," : "", Boa::PowerName(P), S.Has(P), S.Has(P) ? S.Power(P) : 0., S.Peek(P, false), S.MayEvolve(P), S.MayVow(P), Boa::RingGap(S.C.Principle, P)); }
	Text += "]}"; return Text.c_str();
}
OUT(evolve) int Evolve(int Power, int Vow)
{
	ABoaPawn& Pw = G->Pw; if (!Pw.Sim.Evolve(static_cast<Boa::EPrinciple>(Power), Vow != 0)) { return 0; }
	Pw.RefreshMagic(); Pw.Banner(G->Tab.FormName(Pw.Sim), G->Tab.ArtName(Pw.Sim, Boa::EArt::Fused), Pw.Magic); Pw.HandleEvents(); return 1;
}
OUT(forget) void Forget() { G->Pw.Sim.Forget(); G->Pw.RefreshMagic(); }

// ---------- One frame ----------
static void Place(const FModel& M, FPlace W, const FPose& P, bool bMovingOnly)
{
	if (P.bAct && !M.bJointed)	// how the hips turn against the shoulders. Only the Blender bodies can show it
	{
		const FPlace Body = PoseNode(M.Nodes[0], P); const auto Way = [&](FV3 V) { return Rotate(W.Turn, Rotate(Body.Turn, Rotate(P.Hips, V))); }; const FV3 X = Way({ 0, 1, 0 }), Y = Way({ 0, 0, 1 }), Z = Way({ -1, 0, 0 });
		Mat.push_back(999); for (const FV3& V : { X, Y, Z, FV3() }) { Mat.push_back(V.Y); Mat.push_back(V.Z); Mat.push_back(-V.X); }
	}
	for (size_t I = 0; I < M.Nodes.size(); ++I)
	{
		if (bMovingOnly && M.Nodes[I].Kind != ENode::Banner && M.Nodes[I].Kind != ENode::BigBell && M.Nodes[I].Kind != ENode::Gate) { continue; }
		const auto At = [&](FV3 V) { for (int K = int(I); K >= 0; K = M.Nodes[size_t(K)].Parent) { V = PoseNode(M.Nodes[size_t(K)], P).Apply(V); } return W.Apply(V); };
		const FV3 O = At({ 0, 0, 0 }), X = At({ 0, 1, 0 }) - O, Y = At({ 0, 0, 1 }) - O, Z = At({ -1, 0, 0 }) - O;
		Mat.push_back(float(I)); for (const FV3& V : { X, Y, Z }) { Mat.push_back(V.Y); Mat.push_back(V.Z); Mat.push_back(-V.X); }
		Mat.push_back(O.Y / 100); Mat.push_back(O.Z / 100); Mat.push_back(-O.X / 100);
	}
}
OUT(still) const float* Still(int Which) { Mat.clear(); Place(Which == 2 ? G->World.Model : Which ? G->Room : G->Arena.Model, {}, FPose(), false); return Mat.data(); }
OUT(matrixCount) int MatrixCount() { return int(Mat.size()); }
OUT(matrices) const float* Matrices() { return Mat.data(); }
OUT(glowCount) int GlowCount() { return int(Glows.size()); }
OUT(glows) const float* GlowData() { return Glows.data(); }
OUT(solidCount) int SolidCount() { return int(Solids.size()); }
OUT(solids) const float* SolidData() { return Solids.data(); }

OUT(frame) const char* Frame(float Dt, float Aspect, int bPlaying)
{
	ABoaPawn& Pw = G->Pw; Boa::FSim& S = Pw.Sim; FTables& Tab = G->Tab; AEvoFx& Fx = G->Fx;
	Since += Dt; Pw.Aspect = Aspect; Pw.Clock += Dt; Pw.MessageAge += Dt; Pw.BannerAge += Dt; Pw.Accumulator += Dt; Snds.clear(); Kinds.clear(); if (bHeld) { Pw.Accumulator = 0; }
	while (Pw.Accumulator >= Boa::Step)
	{
		Pw.Accumulator -= float(Boa::Step); Pw.HeroWas = BoaLook::At(S.P.X, S.P.Y); Pw.BossWas = BoaLook::At(S.B.X, S.B.Y);
		if (G->bWatched) { Pw.Tester.Play(S); } S.Tick(); if (G->bWatched) { Pw.Tester.Watch(S); }
		for (const auto& E : S.Events)
		{
			Kinds.push_back(int(E.Kind)); if (E.Kind == Boa::EEvent::Died) { ++G->Deaths; }
			if (E.Kind == Boa::EEvent::Hurt || E.Kind == Boa::EEvent::GuardBreak) { const auto* K = S.Strike(); G->By = *S.Cause ? S.Cause : K ? (K->bParryable ? "gold" : "red") : "ring"; } else if (E.Kind == Boa::EEvent::Burned) { G->By = *S.Cause ? S.Cause : "fire"; }
			if (E.Kind == Boa::EEvent::Won) { ++G->Wins; G->WonTime = S.B.FightTime; G->WonHits = S.B.HitsTaken; G->WonParries = S.B.Parries; G->WonFlasks = S.B.FlasksUsed; }
		}
		Pw.HandleEvents();
	}
	for (int I = 0; I < Pw.Bodies.Num(); ++I) { if (Pw.Bodies[I].Foe >= int(S.Foes.size())) { Pw.Bodies[I] = {}; } }
	const float K = Pw.Accumulator / float(Boa::Step); Pw.HeroAt = FMath::Lerp(Pw.HeroWas, BoaLook::At(S.P.X, S.P.Y), K); Pw.BossAt = FMath::Lerp(Pw.BossWas, BoaLook::At(S.B.X, S.B.Y), K);
	Fx.Used = 0; const float Moving = S.Stop > 0 ? 0.f : Dt;
	Pw.ShowHero(Moving); Pw.ShowBoss(Moving * (S.P.Breath > 0 ? float(S.C.T.BreathSlow) : 1.f)); Pw.ShowLamp(Dt); if (G->bMap) { Pw.ShowFoes(Moving); } Pw.ShowTells(); Pw.ShowMagic(Dt); Pw.ShowGround(Dt); Pw.ShowWorld(Dt); Pw.HearAll();
	{
		FPart Outer, Core;
		if (Bare <= 0) for (size_t I = 0; I < G->Fires.size(); ++I) { FV3 F = G->Fires[I]; F.Z = 108; AddFlame(Outer, Core, F, 46, Pw.Clock, float(I) * 4); }
		if (Bare <= 0) for (size_t I = 0; I < G->Arena.Torches.size(); ++I) { AddFlame(Outer, Core, G->Arena.Torches[I], 34, Pw.Clock, float(I) * 3); }
		if (Bare <= 0) AddFlame(Outer, Core, { G->Lantern.X, G->Lantern.Y, 8 }, 62, Pw.Clock, 9);
		Fx.Batch(BoaLook::Ember, 8) = Outer; Fx.Batch(FLinearColor(1, .65f, .25f), 14) = Core;
	}
	Fx.DrawMotes(Pw.HeroAt, Tab.Look, FMath::Lerp(BoaLook::Ember, BoaLook::Stillness, Pw.Calm), 5, Pw.Clock); Fx.StepSparks(Moving); Pw.UpdateCamera(Dt);

	Mat.clear(); Glows.clear(); Solids.clear(); size_t Ends[5];
	int Slot = 0; for (AEvoFighterVisual* V : { &G->Hero, &G->Foe }) { FPlace P; P.At = BoaLook::Scene(V->LastLocation); P.Turn.Yaw = V->FacingYaw; Place(V->Model, P, V->LastPose, false); Ends[Slot++] = Mat.size(); }
	FPose Q; Q.Time = Pw.Clock; Q.Trail = Tab.Look.BannerSway; Place(G->Arena.Model, {}, Q, true); Ends[2] = Mat.size(); Place(G->Room, {}, Q, true); Ends[3] = Mat.size(); if (G->bMap) { FPose L = Pw.LandPose; L.Trail = Q.Trail; Place(G->World.Model, {}, L, true); } Ends[4] = Mat.size(); size_t FolkEnds[16] = {};
	if (G->bMap) { for (int I = 0; I < 16; ++I) { AEvoFighterVisual& V = G->Folk[I]; if (!V.bHidden) { FPlace P; P.At = BoaLook::Scene(V.LastLocation); P.Turn.Yaw = V.FacingYaw; Place(V.Model, P, V.LastPose, false); } FolkEnds[I] = Mat.size(); } }
	for (int I = 0; I < Fx.Used; ++I)
	{
		const auto& B = Fx.Batches[I]; const float L = B.Glow > 0 ? B.Glow : 1; auto& To = B.Glow > 0 ? Glows : Solids;
		for (int V : B.Part.Tris) { const FV3& P = B.Part.Pos[size_t(V)]; for (float F : { P.Y / 100, P.Z / 100, -P.X / 100, B.Color.R * L, B.Color.G * L, B.Color.B * L }) { To.push_back(F); } }
	}

	const double Pt = G->Cam.Rot.Pitch / 57.29578, Yw = G->Cam.Rot.Yaw / 57.29578; const FVector E = G->Cam.Eye, To = E + FVector(std::cos(Pt) * std::cos(Yw), std::cos(Pt) * std::sin(Yw), std::sin(Pt)) * 400;
	Text = "{"; Add("\"ends\":[%zu,%zu,%zu,%zu,%zu],\"eye\":[%.2f,%.2f,%.2f],\"to\":[%.2f,%.2f,%.2f],\"fov\":%.2f,\"flash\":%.3f,\"dread\":%.3f,\"calm\":%.3f,\"gloom\":%.3f,", Ends[0], Ends[1], Ends[2], Ends[3], Ends[4], E.X, E.Y, E.Z, To.X, To.Y, To.Z, G->Cam.Fov, Pw.Flash, Pw.Dread, Pw.Calm, Pw.Gloom);
	const FLight &L = G->Spell, &M = G->Lamp;
	Add("\"light\":[%.2f,%.3f,%.3f,%.3f],\"lamp\":[%.2f,%.1f,%.1f,%.1f],\"hero\":[%.1f,%.1f],\"foe\":[%.1f,%.1f],\"face\":%.3f,", L.Intensity, L.C.R, L.C.G, L.C.B, M.Intensity, M.At.X, M.At.Y, M.At.Z, Pw.HeroAt.X, Pw.HeroAt.Y, Pw.BossAt.X, Pw.BossAt.Y, S.P.Face);
	const auto PC = Tab.PowerColor(S.Lead());
	Add("\"hp\":%.4f,\"hps\":%.4f,\"hw\":%.1f,\"st\":%.4f,\"sw\":%.1f,\"fo\":%.4f,\"fw\":%.1f,\"ac\":[%.3f,%.3f,%.3f],\"can\":%d,", S.P.HP / S.MaxHP(), S.P.HPShown / S.MaxHP(), S.MaxHP() * 3.6, S.P.Stamina / S.MaxStamina(), S.MaxStamina() * 3.6, S.P.Focus / S.MaxFocus(), S.MaxFocus() * 3.3, PC.R, PC.G, PC.B, S.CanCast(S.Held()));
	Add("\"boss\":%d,\"alive\":%d,\"bh\":%.4f,\"bs\":%.4f,\"po\":%.4f,\"ph\":%d,\"fl\":%d,\"lock\":%d,\"near\":%d,\"pts\":%d,\"stage\":%d,\"dead\":%d,", S.B.bActive && S.B.bAlive, S.B.bAlive, S.B.HP / std::max(1., S.B.MaxHP), S.B.HPShown / std::max(1., S.B.MaxHP), S.B.State == Boa::EBoss::Broken ? 1 : S.B.Posture / 100, S.B.Phase, S.P.Flasks, S.bLock, S.NearLantern(), S.Points, S.Stage(), S.P.State == Boa::EPlayer::Dead);
	Add("\"rally\":%.4f,\"charge\":%.3f,", (S.P.HP + S.P.Rally) / S.MaxHP(), S.Charged());
	Add("\"found\":%d,\"brew\":%d,", S.FlasksFound, S.Brew);
	Add("\"wins\":%d,\"deaths\":%d,\"time\":%.2f,\"won\":[%.2f,%d,%d,%d],\"ma\":%.3f,\"ba\":%.3f,", G->Wins, G->Deaths, S.B.FightTime, G->WonTime, G->WonHits, G->WonParries, G->WonFlasks, Pw.MessageAge, Pw.BannerAge);
	Text += "\"form\":" + Quote(*Tab.FormName(S)) + ",\"art\":" + Quote(*Tab.ArtName(S, S.Held().Art)) + ",\"title\":" + Quote(*Tab.Boss.Title) + ",\"ate\":" + Quote(S.B.Eaten == Boa::NoFood ? "" : *Pw.FoodTitle(S.B.Eaten)) + ",\"msg\":" + Quote(*Pw.MessageText) + ",\"ban\":" + Quote(*Pw.BannerText) + ",\"sub\":" + Quote(*Pw.BannerSub);
	Add(",\"bc\":[%.3f,%.3f,%.3f]", Pw.BannerColor.R, Pw.BannerColor.G, Pw.BannerColor.B);
	Text += ",\"book\":["; { bool bFirstPage = true; const auto H = S.Held(); for (const auto& Page : S.Book()) { const bool bSign = Page.Art == Boa::EArt::Sign; Add("%s[%d,%d,%d,%.0f,%d]", bFirstPage ? "" : ",", Page.Art == Boa::EArt::Fused ? 8 : int(S.Lead(Page)), S.CanCast(Page), Page.Art == H.Art && (H.Art != Boa::EArt::Free || Page.Which == H.Which) && (!bSign || Page.Sign == H.Sign), S.Cost(Page), bSign ? int(S.C.Signs[size_t(Page.Sign)].Kind) : -1); bFirstPage = false; } }
	Add("],\"falls\":%d,\"mercy\":%.2f,\"by\":\"%s\",\"fused\":", S.Falls, S.Mercy(), G->By.c_str()); Text += Quote(S.Stage() ? *Tab.ArtName(S, Boa::EArt::Fused) : "");
	Slot = 0; for (AEvoFighterVisual* V : { &G->Hero, &G->Foe }) { Add(",\"%s\":{\"hide\":%d,\"tint\":[%.3f,%.3f,%.3f,%.3f],\"heat\":%.3f,\"blade\":[%.3f,%.3f,%.3f,%.3f]}", Slot++ ? "him" : "me", V->bHidden, V->Tint.R, V->Tint.G, V->Tint.B, V->Amount, V->Heat, V->Blade.R, V->Blade.G, V->Blade.B, V->BladeGlow); }
	if (G->bMap)
	{
		// The road: where you are, what is in reach, and everyone near you
		const Boa::FJourney& J = S.J; const FVector DropAt = BoaLook::At(S.DropX, S.DropY), LockAt = Pw.LockedAt();
		Add(",\"tale\":%d,\"j\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d],\"level\":%d,\"cost\":%d,\"use\":%d,\"drop\":[%d,%.1f,%.1f],\"area\":%s,\"aa\":%.2f,\"awake\":%d", int(S.TaleNow()), J.Ember, J.Essence, J.Up[0], J.Up[1], J.Up[2], J.Up[3], J.bBell, J.bWon, J.bEnd, J.Up[4], J.Up[5], J.Up[6], J.Deeds, J.Level(), J.Cost(), S.EmberNear() >= 0 ? 1 : S.BellNear() ? 2 : S.TaleNow() != Boa::ETale::None && S.TaleNow() != Boa::ETale::Betrayal ? 4 : S.NoteNear() >= 0 ? 3 : 0, S.Dropped, DropAt.X, DropAt.Y, Quote(*Pw.AreaTitle).c_str(), Pw.AreaAge, Boa::FoesAwake(S));
		Add(",\"bf\":%.3f", S.B.Face); Add(",\"at\":[%.0f,%.0f],\"stats\":[%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f],\"lk\":[%.1f,%.1f,%.0f],\"folk\":[", S.P.X, S.P.Y, S.C.Vigor, S.C.Endurance, S.C.Strength, S.C.Intelligence, S.C.Luck, S.C.Faith, S.C.Still, LockAt.X, LockAt.Y, Pw.LockedTall());
		for (int I = 0; I < Pw.Crowd.Num(); ++I)
		{
			const AEvoFighterVisual& V = G->Folk[I]; const int Who = I < Pw.Bodies.Num() ? Pw.Bodies[I].Foe : -1; const Boa::FBoss* F = Who >= 0 ? &S.Foes[size_t(Who)] : nullptr;
			Add("%s[%d,%zu,%.2f,%.2f,%.2f,%.2f,%.2f,%.1f,%.1f,%.3f,%d,%.3f]", I ? "," : "", Pw.Bodies.Num() ? Pw.Bodies[I].Kind : 0, FolkEnds[I], V.Tint.R, V.Tint.G, V.Tint.B, V.Amount, V.Heat, F ? Pw.Bodies[I].At.X : 0., F ? Pw.Bodies[I].At.Y : 0., F && F->bAlive ? F->HP / std::max(1., F->MaxHP) : 0., F && F->bAlive && F->bActive, F ? F->HPShown / std::max(1., F->MaxHP) : 0.);
		}
		Text += "]";
	}
	Add(",\"artName\":%s", S.C.WeaponArt >= 0 ? Quote(*Tab.Signs[size_t(S.C.WeaponArt)].Title).c_str() : "\"\"");
	Text += ",\"cue\":["; for (size_t I = 0; I < Played.size(); ++I) { const FPlayed& P = Played[I]; Add("%s[\"%s\",%.3f,%.3f,%.0f,%.1f,%.1f]", I ? "," : "", P.File.c_str(), P.V, P.P, P.Range, P.At.X, P.At.Y); } Played.clear();
	Add("],\"song\":[\"%s\",%.3f,\"%s\"],\"air\":[\"%s\",%.3f]", Songs[0].c_str(), SongLoud[0], SongNext.c_str(), Songs[1].c_str(), SongLoud[1]);
	Text += ",\"ev\":["; for (size_t I = 0; I < Kinds.size(); ++I) { Add("%s\"%s\"", I ? "," : "", EV[Kinds[I]]); }
	Text += "],\"snd\":["; for (size_t I = 0; I < Snds.size(); ++I) { Add("%s[%d,%.3f,%.3f]", I ? "," : "", Snds[I].Kind, Snds[I].V, Snds[I].P); }
	Text += "],\"pad\":["; const unsigned Now = bTouch ? Shown(bPlaying != 0) : 0; bool bFirst = true;
	for (int I = 0; I < Boa::Touches; ++I) { const auto B = static_cast<Boa::ETouch>(I); if (Now & Boa::Bit(B)) { const auto P = Boa::FTouchPad::Spot(B, Wide, Margin); Add("%s[%d,%.0f,%.0f,%.0f,%d]", bFirst ? "" : ",", I, P.X, P.Y, P.R, Touch.Held(B)); bFirst = false; } }
	Text += "]"; if (bTouch && Touch.bStick) { Add(",\"stick\":[%.0f,%.0f,%.0f,%.0f]", Touch.StickX, Touch.StickY, Touch.KnobX, Touch.KnobY); }
	Text += "}"; return Text.c_str();
}

// Built without C++ exceptions, so a failed allocation stops the game
extern "C" void* __cxa_allocate_exception(size_t) { std::abort(); }
extern "C" void __cxa_throw(void*, void*, void*) { std::abort(); }
