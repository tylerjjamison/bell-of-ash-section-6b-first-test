#pragma once
// Low-poly models in plain C++ with no Unreal types. Sculpt then turns the plain shapes into hand-pressed ash.
// Colors come from DT_Palette and settings from DT_Look. Only the shapes themselves are here.
#include <string>
#include <deque>
#include <vector>

#define EVO_PALETTE(X) \
	X(Stone) X(StoneLight) X(StoneDark) X(Shadow) X(Gold) X(Banner) X(Bell) X(Bark) X(Flame) X(FlameCore) X(Window) \
	X(Eclipse) X(EclipseDisc) X(Bone) X(Cloth) X(Dark) X(Shard) X(FoeSkin) X(FoeIron) X(FoeCloth) X(FoeEye) \
	X(Steel) X(Mail) X(Cape) X(Robe) X(RobeTrim) X(Wax) X(RedEye) X(Ash) X(AshFire) \
	X(Coat) X(CoatDark) X(Skin) X(Hat) X(Prawn) X(PrawnDark) X(Hoodie) X(HoodieDark) X(Trouser) X(Ruby) X(Leather) X(LeatherDark) X(Hair) X(PaleSkin) \
	X(Vestment) X(VestmentDark) X(GraveFire) X(Glass) X(GlassDeep) \
	X(Tide) X(TideDark) X(TideScale) X(Poncho) X(PonchoDark) X(Suit) X(Rags) X(RagsDark) X(Pallid) X(Keep) X(KeepDark) X(Bronze) X(Noir) X(NoirDark) X(Neon) X(Chrome) \
	X(HairDark) X(Fur) X(FurDark) X(Hide) X(Feast) X(Cream) X(Still) X(StillDark) X(Mask) X(Royal) X(RoyalDark) X(Silver) X(Clay) X(Field) X(FieldDark) X(Straw) \
	X(Mane) X(ManeDark) X(Pelt) X(EngineHot) X(Rust) X(Night) X(Lining) X(Moon) X(Crystal) X(CrystalLit) X(Choir) X(Sea) X(SeaDark) X(Beard) \
	X(Roast) X(Crisp) X(Linen)

#define EVO_LOOK(X) \
	X(SunIntensity) X(SunPitch) X(SunYaw) X(SkyIntensity) X(FogDensity) X(FogFalloff) X(VolumetricFog) X(FogThickness) \
	X(Bloom) X(Vignette) X(Grain) X(Fringe) X(Saturation) X(Contrast) X(LowHealthShare) X(TorchLight) X(TorchReach) \
	X(TorchFlicker) X(EmberLight) X(MoodShift) X(MoteCount) X(MoteRange) X(MoteRise) X(MoteSize) X(BannerSway) \
	X(CloakTrail) X(TrailTime) X(AuraScale) X(AuraPieces) X(AuraLight) X(AuraReach) X(SpireCount) X(EclipseSize) \
	X(EclipseDistance) X(CameraLimit) X(ClayRound) X(ClayHand) X(ClayCrease) X(AshAmount) X(AshDust) X(CrackSize) \
	X(CrackRest) X(CrackHurt) X(AshFall)

namespace EvoScene
{
	enum ESlot
	{
#define X(Name) S_##Name,
		EVO_PALETTE(X)
#undef X
		NumSlots
	};
	const char* SlotName(int Slot);

	struct FLook
	{
#define X(Name) float Name = 0.f;
		EVO_LOOK(X)
#undef X
		bool Set(const std::string& Key, float Value);
		static std::vector<std::string> Names();
	};

	struct FV3
	{
		float X = 0, Y = 0, Z = 0;
		FV3 operator+(FV3 O) const { return { X + O.X, Y + O.Y, Z + O.Z }; }
		FV3 operator-(FV3 O) const { return { X - O.X, Y - O.Y, Z - O.Z }; }
		FV3 operator*(float K) const { return { X * K, Y * K, Z * K }; }
	};
	float Dot(FV3 A, FV3 B);
	FV3 Cross(FV3 A, FV3 B);
	FV3 Unit(FV3 A);

	// Same convention as Unreal's FRotator, in degrees
	struct FTurn { float Pitch = 0, Yaw = 0, Roll = 0; };
	FV3 Rotate(FTurn R, FV3 V);
	struct FPlace { FV3 At; FTurn Turn; float Scale = 1; FV3 Apply(FV3 V) const { return Rotate(Turn, V * Scale) + At; } };

	// Triangles of one color. Winding is the one Unreal draws as the front.
	struct FPart
	{
		std::vector<FV3> Pos, Normal;
		std::vector<int> Tris;
		std::vector<FV3> Ash;	// from Sculpt: X share of ash, Y shade, Z glowing crack. Empty until then
		void Clear() { Pos.clear(); Normal.clear(); Tris.clear(); Ash.clear(); }
		void Append(const FPart& Q) { const int N = int(Pos.size()); Pos.insert(Pos.end(), Q.Pos.begin(), Q.Pos.end()); Normal.insert(Normal.end(), Q.Normal.begin(), Q.Normal.end()); for (int I : Q.Tris) Tris.push_back(N + I); }
		void Tri(FV3 A, FV3 B, FV3 C, FV3 Outward);
		void Face(const std::vector<FV3>& Loop, FV3 Outward);
		// A closed column. Bottom and top radii may differ, or be 0 for a point.
		void Prism(const FPlace& P, int Sides, float X0, float Y0, float X1, float Y1, float Height, float Spin = 0);
		void Box(const FPlace& P, FV3 Size, float TopScale = 1);	// base at the origin, rising along Z
		void Gem(FV3 At, FV3 Half, FTurn Turn);
		void Sheet(const std::vector<FV3>& Loop);					// thin, seen from both sides
		void Ring(FV3 Center, float Inner, float Outer, float From, float To, int Segments);	// flat, facing up. Angles in radians
		void Ribbon(FV3 A0, FV3 A1, FV3 B0, FV3 B1);				// one piece of a sword trail, both sides
	};

	enum class ENode { Fixed, Head, Leg, Strip, Arm, Shard, Banner, BigBell, Link, Bone, Grip, Halo, Shin, Sleeve, Off, Elbow, Tail, Fly, Gate, Belly };	// Grip is a weapon that turns in the hand, Halo a wheel that slowly turns, Fly a sword nobody holds, Belly a stomach that swells
	// Sleeve is the bent arm behind the weapon: 0 above the elbow, 1 below. Off is every other arm: 0 left, 1 and 2 a lower pair. Elbow hangs from it
	static constexpr float KneeDrop = 36, HipHeight = 72;
	// Joints of a fighter who plays filmed movements (EvoMotion.h), then the pieces of their rope and the dart on its end
	enum EBone { B_Pelvis, B_Chest, B_Head, B_UpperArmL, B_ForearmL, B_UpperArmR, B_ForearmR, B_ThighL, B_ShinL, B_ThighR, B_ShinR, B_Rope, NumRope = 28, B_Dart = B_Rope + NumRope, NumBones };
	struct FNode
	{
		ENode Kind = ENode::Fixed;
		int Parent = -1, Index = 0;
		FV3 Pivot; FTurn Rest;
		float Long = 37;	// an arm's reach from shoulder to hand
		FPart Parts[NumSlots];
		bool bCrisp = false;	// jewelry and rope: too fine to be pressed by hand, so Sculpt leaves it alone
	};
	// Nodes is a deque, so a pointer to one part stays good while more are added
	struct FModel { std::deque<FNode> Nodes; float BladeLength = 0, Grain = 0, Tall = 1; bool bJointed = false, bKnees = false; FV3 Glass{ 13.6f, 0, 54 }; };	// Grain picks where the cracks run. Glass is where a carried lamp shines, on the piece that hangs

	struct FPose { float SwingYaw = 0, SwingPitch = 0, Lean = 0, Spin = 0, Run = 0, Phase = 0, Time = 0, Trail = 0, Reach = 0, Grip = 0, GripRoll = 0; bool bBare = false; FPlace Bones[NumBones];
		bool bDodge = false; FPlace Body; FTurn Legs[2], Neck;	// a dodge moves the whole body, set by DodgePose in EvoMotion.h
		bool bAct = false; FTurn Blade, Hips; float Dart = 0;	// a weapon art made in Blender: the weapon turns by itself in the hand, and the hips against the shoulders
		float Feet[2] = {};	// how high each foot is, so a step can be heard when it comes down
		float Knees[2] = {}, Pull = 0, Elbows[3] = { 25, 25, 25 }, Tall = 1, Full = 0, Sway = 0, Ring = 0, Fly = 0; FTurn Offs[3]; };	// Pull is how far the weapon hand is drawn in, so the elbow bends
	FPlace PoseNode(const FNode& N, const FPose& P);

	void Sculpt(FModel& Model, const FLook& Look, float Detail);	// Detail is the longest edge left, in cm

	FModel BuildNameless();
	FModel BuildHollow();
	FModel BuildUnbroken();
	FModel BuildZenks();
	FModel BuildShrimp();
	FModel BuildCurseborn();
	FModel BuildCast(const std::string& Class);	// the other sixteen, in EvoCast.inl. Empty when the name is not theirs
	FModel BuildHero(const std::string& Class);	// by its row in DT_BoaClasses
	FModel BuildOssric();
	FModel BuildVesna();
	FModel BuildCorvane();
	FModel BuildGlutton();
	void AddScythe(FPart& Pole, FPart& Trim, FPart& Blade, const FPlace& Place);	// Corvane's, lying along X, held a third of the way up
	FModel BuildBoss(const std::string& Boss);	// by its row in DT_BoaBosses
	FModel BuildBellRoom(float Radius, FV3 Lantern, const std::vector<FV3>& Braziers);	// what the first boss room adds to the arena

	struct FArena { FModel Model; std::vector<FV3> Torches; FV3 Ember; };
	// Each boss's place is the same room, dressed by who was burned there
	enum class EDress { Bells, Lanterns, Bones };
	EDress FindDress(const char* Name);	// Bells when the name is unknown
	FArena BuildArena(float Radius, FV3 Ember, const FLook& Look, EDress Dress = EDress::Bells, bool bWayIn = false);	// bWayIn leaves the far end of the passage open
	// ---------- The way to the warden, in centimetres round the middle of his court. Built from DT_BoaMap ----------
	struct FYard { std::string Name; float X0 = 0, Y0 = 0, X1 = 0, Y1 = 0; std::string Look; };	// Look is the column of DT_BoaMap
	struct FMark { std::string Kind; float X = 0, Y = 0, R = 0; };	// Kind is the start of the row's name: Tomb, Tree, Pillar, Gate, Bell, Ember or Note
	struct FWorld { FModel Model; std::vector<FV3> Torches, Embers; };
	FWorld BuildWorld(const std::vector<FYard>& Yards, const std::vector<FMark>& Marks);
	FModel BuildFoe(const std::string& Name);	// by the Model column of DT_BoaFoes. Jailer too
	FTurn SunTurn(const FLook& Look);
	void AddFlame(FPart& Outer, FPart& Core, FV3 At, float Size, float Time, float Seed);
	// Orbiting pieces around a fighter. Style: 0 calm rings (Stillness), 1 fast slivers (Wind), 2 rising embers (Fire)
	void AddAura(FPart& Out, int Style, FV3 Feet, int Pieces, float Time);
}
