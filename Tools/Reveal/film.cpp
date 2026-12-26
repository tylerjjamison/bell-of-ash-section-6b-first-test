// Films the real fight outside Unreal. make.sh cuts the animation, effects and camera code out of BoaGame.cpp and
// EvoVisuals.cpp, and this file runs it: a playtester plays, and every frame's poses, effects and camera are written down.
// film log=1 class=Zenks tester=Veteran seed=20 to=60 lists what happens in a fight, to find good moments for edit.py.
#include "shim.h"
class UObject{};
#include "load.h"
#include "EvoMotion.h"
#include "BoaSound.h"
using namespace EvoScene;
struct FPal{FLinearColor Colors[NumSlots];float Glow[NumSlots]={};};
struct FBoaMovesRow{double WindUp,Active,Recover;float SweepStart,SweepEnd,LiftStart,LiftEnd,Lean,Thrust;};
static double Now=0; struct FSnd{double T;int Kind;float V,P;}; static std::vector<FSnd> Snds;
struct FPlayed{std::string File;float V,P,Range;FVector At;};static std::vector<FPlayed>Played;static std::string Songs[2],SongNext;static float SongLoud[2]; // recordings the page plays
namespace EvoAudio{template<class O>void Play(O*,EEvoSound K,float V,float P){Snds.push_back({Now,int(K),V,P});}}
static float Lin(int c){float s=c/255.f;return s<=.04045f?s/12.92f:std::pow((s+.055f)/1.055f,2.4f);}
static FLinearColor Hex(const std::string&h){int v=int(std::strtol(h.c_str(),0,16));return{Lin(v>>16&255),Lin(v>>8&255),Lin(v&255)};}
struct FSpellRow{FString Title,Look;};
struct FTables{FName HeroRow;Boa::FSoundBank Bank;std::string WeaponSound,BossSound;std::vector<std::string>FoeSounds;std::map<std::string,std::string>Places;FString MapTitle(const std::string&K)const{auto f=Places.find(K);return FString(f==Places.end()?K:f->second);}FGait Gait;std::vector<FSpellRow>Signs;const FSpellRow&SpellRow(const Boa::FSign&S)const{static const FSpellRow None;for(size_t i=0;i<Signs.size();++i)if(Fight.Signs[i].Name==S.Name)return Signs[i];return None;}const FLinearColor&SpellColor(const Boa::FSign&S)const{return PC[int(S.Power)];}FString SpellLook(const Boa::FSign&S)const{return SpellRow(S).Look;}EDress Dress=EDress::Bells;Boa::FConfig Fight;FLook Look;FPal Palette;FBoaMovesRow Moves[4];struct{float RestYaw,RestPitch;}Weapon;struct{FString Title,Short,Line;}Hero;struct{FString Title,Line,Phase2,Phase3,Won;}Boss;FLinearColor BossColor;std::map<std::string,std::string>Words,Fus;FRow Pow[8];FLinearColor PC[8];
 const FLinearColor&PowerColor(Boa::EPrinciple p)const{return PC[int(p)];}FString Say(const char*k)const{return FString(Words.at(k));}
 FString ArtName(const Boa::FSim&S,Boa::EArt A)const{if(A==Boa::EArt::Sign)return Signs.at(size_t(S.Held().Sign)).Title;auto a=S.C.Principle,b=S.Second();if(A==Boa::EArt::Fused){if(a>b)std::swap(a,b);return Fus.at(std::string(Boa::PowerName(a))+Boa::PowerName(b));}return Pow[int(S.Lead({A,S.Held().Which}))].at("Art");}
 FString SpellName(Boa::EPrinciple P)const{return Pow[int(P)].at("Art");}
 FString FormName(const Boa::FSim&S)const{if(!S.Stage())return Hero.Title;return S.Second()==S.C.Principle?FString("True "+Hero.Short.S):FString(Pow[int(S.Second())].at("Adjective")+" "+Hero.Short.S);}
 struct FAir{float Glow,Rate,Life,Size,Low,High,Wide,Rise,Drift;}Aura{};FLinearColor AuraColor;
 void Load(const std::string&D,const std::string&C,int L,const std::string&Bs,bool bMap=false){HeroRow=FName(C.c_str());for(auto&r:Csv(D+"/DT_BoaPlaces.csv"))if(r["---"]==Bs)Dress=FindDress(r["Dress"].c_str());Fight=LoadBoa(D,L,C,Bs,bMap);for(auto&r:Csv(D+"/DT_BoaMap.csv"))if(r["Kind"]=="Area")Places[r["---"]]=r["Title"];for(auto&r:Csv(D+"/DT_BoaFoes.csv"))FoeSounds.push_back(r["Sound"]);for(auto&r:Csv(D+"/DT_BoaSounds.csv")){Boa::FSound S;S.Files=Boa::FSoundBank::Split(r["Files"]);auto Q=[&](const char*k){return std::atof(r.at(k).c_str());};S.Volume=Q("Volume");S.Low=Q("PitchLow");S.High=Q("PitchHigh");S.Cooldown=Q("Cooldown");S.Range=Q("Range");S.bLoop=r["bLoop"]=="true";S.Next=r["Next"];Bank.Rows[r["---"]]=S;}for(auto&r:Csv(D+"/DT_BoaBosses.csv"))if(r["---"]==Bs){Boss.Title=r["Title"];Boss.Line=r["Line"];Boss.Phase2=r["Phase2"];Boss.Phase3=r["Phase3"];Boss.Won=r["Won"];BossSound=r["Sound"];BossColor=Hex(r["ColorHex"]);}auto N=[](FRow&r,const char*k){return float(std::atof(r.at(k).c_str()));};
  for(auto&r:Csv(D+"/DT_Look.csv"))Look.Set(r["---"],N(r,"Value"));for(auto&r:Csv(D+"/DT_Palette.csv"))for(int i=0;i<NumSlots;++i)if(r["---"]==SlotName(i)){Palette.Colors[i]=Hex(r["ColorHex"]);Palette.Glow[i]=N(r,"Glow");}
  for(auto&r:Csv(D+"/DT_BoaText.csv"))Words[r["---"]]=r["Text"];for(auto&r:Csv(D+"/DT_BoaFusions.csv"))Fus[r["---"]]=r["Title"];int i=0;for(auto&r:Csv(D+"/DT_BoaPowers.csv")){Boa::EPrinciple p;Boa::FindPower(r["---"],p);Pow[int(p)]=r;PC[int(p)]=Hex(r["ColorHex"]);}
  for(auto&G:Fight.Signs)for(const char*F:{"/DT_BoaSpells.csv","/DT_BoaArts.csv"})for(auto&r:Csv(D+F))if(r["---"]==G.Name)Signs.push_back({r["Title"],r["Look"]});
  for(auto&r:Csv(D+"/DT_BoaAuras.csv"))if(r["---"]==C){Aura={N(r,"Glow"),N(r,"Rate"),N(r,"Life"),N(r,"Size"),N(r,"Low"),N(r,"High"),N(r,"Wide"),N(r,"Rise"),N(r,"Drift")};AuraColor=Hex(r["ColorHex"]);}
  for(auto&r:Csv(D+"/DT_BoaGaits.csv"))if(r["---"]==C)Gait={N(r,"Stride"),N(r,"Knee"),N(r,"Bob"),N(r,"Sway"),N(r,"Twist"),N(r,"Lean"),N(r,"Arm"),N(r,"Elbow"),N(r,"Cadence"),N(r,"Phase"),N(r,"Head"),N(r,"Breath"),N(r,"Pace"),N(r,"Twitch"),N(r,"Stoop"),N(r,"Hover")};
  std::string W;for(auto&r:Csv(D+"/DT_BoaClasses.csv"))if(r["---"]==C){W=r["Weapon"];Hero.Title=r["Title"];Hero.Short=r["Short"];Hero.Line=r["Line"];}for(auto&r:Csv(D+"/DT_BoaWeapons.csv"))if(r["---"]==W){Weapon.RestYaw=N(r,"RestYaw");Weapon.RestPitch=N(r,"RestPitch");WeaponSound=r["Sound"];}
  for(auto&r:Csv(D+"/DT_BoaMoves.csv"))if(r["---"].rfind(W,0)==0)Moves[i++]={N(r,"WindUp"),N(r,"Active"),N(r,"Recover"),N(r,"SweepStart"),N(r,"SweepEnd"),N(r,"LiftStart"),N(r,"LiftEnd"),N(r,"Lean"),N(r,"Thrust")};}
};
static FV3 FromWorld(const FVector&V){FV3 o;o.X=float(V.X);o.Y=float(V.Y);o.Z=float(V.Z);return o;}
struct AEvoFx{struct FBatch{FLinearColor Color;float Glow;FPart Part;};struct FSpark{FV3 At,Velocity;float Age=0,Life=1,Size=1,Glow=0,Turn=0;FLinearColor Color;};TArray<FBatch>Batches;int32 Used=0;TArray<FSpark>Sparks;
 FPart&Batch(const FLinearColor&Color,float Glow);void Burst(const FVector&,const FVector&,int32,float,float,float,float,const FLinearColor&,float);void StepSparks(float);void DrawMotes(const FVector&,const FLook&,const FLinearColor&,float,float);};
struct AEvoFighterVisual{FModel Model;FPal Colors;FVector LastLocation;float Speed=0,FacingYaw=0,Clock=0,Phase=0,SinceStep=1;int32 Planted=-1,Standing=0;bool bAir=false;float Pace()const{return Speed;}bool bPlaced=false,bHidden=false;FPose LastPose;FCue Cue;FDodgeCue Dodge;FActCue Act;FGait Gait;FStance Stance;float Fly=0;FMover Mover;float Grip=0,GripRoll=0,Full=0;bool bBare=false;bool IsJointed()const{return Model.bJointed;}FLinearColor Tint,Blade;float Amount=0,Heat=0,BladeGlow=-1;
 void Animate(const FVector&,float,float,float,float,float,float,float,float=0,float=0);void GetBlade(FV3&,FV3&)const;bool GetLamp(FV3&)const;void ApplyPose(const FPose&p){LastPose=p;}void SetActorLocationAndRotation(FVector,FRotator){}void SetActorHiddenInGame(bool b){bHidden=b;}void SetTint(FLinearColor c,float a){Tint=c;Amount=a;}void SetHeat(float h){Heat=h;}void SetBlade(FLinearColor c,float g){Blade=c;BladeGlow=g;}};
struct FPostProcessSettings{float BloomIntensity=0,VignetteIntensity=0,FilmGrainIntensity=0,SceneFringeIntensity=0;FVector4 ColorGain,ColorSaturation,ColorContrast;};
struct FCam{FVector Eye;FRotator Rot{0,0,0};float Fov=60;FPostProcessSettings PostProcessSettings;void SetWorldLocationAndRotation(FVector e,FRotator r){Eye=e;Rot=r;}void SetFieldOfView(float f){Fov=f;}};
struct FLight{float Intensity=0;FLinearColor C;FVector At;void SetWorldLocation(FVector a){At=a;}void SetRelativeLocation(FVector){}void SetLightColor(FLinearColor c){C=c;}void SetIntensity(float i){Intensity=i;}};
struct AActor{void SetActorLocationAndRotation(FVector,FRotator){}void SetActorHiddenInGame(bool){}};
struct FActorVis:AEvoFighterVisual{};
#include "gen_look.h"
class ABoaPawn{public:
	FTables* Tables; Boa::FSim Sim; FString MessageText,BannerText,BannerSub; FLinearColor BannerColor; float MessageAge=99,BannerAge=99; Boa::FTester Tester; bool bBuildArena=true,bTouch=false;
	void OnCombatMoment(FName,FVector){}
#include "gen_members.h"
	FCam*Camera;FLight*MagicLight,*LampLight;AEvoFx*Fx;AEvoFighterVisual*Hero,*Foe;AActor*HeroCustom=nullptr,*FoeCustom=nullptr;TArray<AEvoFighterVisual*>Crowd;
	TArray<FSpike>Spikes;TArray<FCrack>Cracks;TArray<FRise>Rises;TArray<FTrail>Trail;TArray<FPulse>Pulses;TArray<FSlash>Slashes;std::vector<FV3>Fires;
#include "gen_state.h"
	void RefreshMagic();void ClearEffects();
#include "gen_funcs.h"
};
#include "gen_fx.h"
#include "gen_route.h"
void ABoaPawn::PlayFile(const std::string&F,float V,float P,float R,const FVector&At){Played.push_back({F,V,P,R,At});}
void ABoaPawn::PlaySong(int32 L,const std::string&F,float V,const std::string&N){Songs[L]=F;SongLoud[L]=V;if(!L)SongNext=N;}
#include "gen_pawn.h"
static void Put(FILE*f,const FModel&M,const char*name,bool&first){ // geometry in three.js space, one mesh per node and slot
 for(size_t i=0;i<M.Nodes.size();++i)for(int s=0;s<NumSlots;++s){auto&p=M.Nodes[i].Parts[s];if(p.Tris.empty())continue;static std::vector<float>b;b.clear();bool a=!p.Ash.empty();for(int t:p.Tris){auto v=p.Pos[size_t(t)],n=p.Normal[size_t(t)];FV3 h=a?p.Ash[size_t(t)]:FV3{0,1,0};for(float x:{v.Y/100,v.Z/100,-v.X/100,n.Y,n.Z,-n.X,h.X,h.Y,h.Z})b.push_back(x);}
  extern FILE*Geo;long at=ftell(Geo)/4;fwrite(b.data(),4,b.size(),Geo);fprintf(f,"%s{\"m\":\"%s\",\"n\":%zu,\"s\":\"%s\",\"at\":%ld,\"v\":%zu,\"k\":%d}",first?"":",",name,i,SlotName(s),at,p.Tris.size(),int(M.Nodes[i].Kind));first=false;}
}
FILE*Geo;
static std::vector<FPlace> dummy;
static void Mats(std::string&o,const FModel&M,FPlace W,const FPose&P,bool moving){char b[260];bool f=true;o+="[";for(size_t i=0;i<M.Nodes.size();++i){if(moving&&M.Nodes[i].Kind!=ENode::Banner&&M.Nodes[i].Kind!=ENode::BigBell&&M.Nodes[i].Kind!=ENode::Gate)continue;auto A=[&](FV3 v){int k=int(i);while(k>=0){v=PoseNode(M.Nodes[size_t(k)],P).Apply(v);k=M.Nodes[size_t(k)].Parent;}return W.Apply(v);};FV3 O=A({0,0,0}),X=A({0,1,0})-O,Y=A({0,0,1})-O,Z=A({-1,0,0})-O;
  auto c=[](FV3 v,float d){return FV3{v.Y/d,v.Z/d,-v.X/d};};X=c(X,1);Y=c(Y,1);Z=c(Z,1);O=c(O,100);snprintf(b,260,"%s%zu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f",f?"":",",i,X.X,X.Y,X.Z,Y.X,Y.Y,Y.Z,Z.X,Z.Y,Z.Z,O.X,O.Y,O.Z);f=false;o+=b;}o+="]";}
static const char*EV[]={"Swing","Land","Hit","Parry","Block","GuardBreak","Hurt","Roll","Drink","Heal","Cast","Breath","Shot","ShotGone","BossSwing","Slam","Toll","PostureBreak","Riposte","Hush","Phase","Wake","Died","Respawn","Won","NoFocus","NoFlask","Gale","Backstab","Cinder","Sun","Rage","Tide","Rime","Cut","Fused","NoLife","OneArt","Slip","Evolved","Baited","Burned","Flare","Lob","Bomb","Vanish","Appear","Dark","Relit","Plant","Bone","Hurl","Catch","Requiem","Choir","GraveOut","Sink","Emerge","Drained","Flood","CrawlIn","CrawlOut","Heart","Wall","BossWall","FlaskFound","Sign","Ward","Undying","Echo","Charge","Found","Gorged","Perfect","Rally","Essence","NoArt","ArtBeat","Stance","Braced","Deflected","Shielded","FoeWake","FoeDown","Alarm","Bell","Lit","Level","End","Inhale","Ate","Serve","Course","SpitUp","Misfire","Choke","Rewound"};
int main(int c,char**v){
 std::map<std::string,std::string>A;for(int i=1;i<c;++i){std::string s=v[i];auto q=s.find('=');A[s.substr(0,q)]=s.substr(q+1);}
 auto G=[&](const char*k,const char*d){return A.count(k)?A[k]:std::string(d);}; const std::string D=G("data",std::getenv("BOA_DATA")?std::getenv("BOA_DATA"):"Data");auto F=[&](const char*k,double d){return A.count(k)?std::atof(A[k].c_str()):d;};
 FTables Tab;Tab.Load(D,G("class","Unbroken"),int(F("level",1)),G("boss","Ossric"));
 const float R=840;std::vector<FV3>Br;for(double a:Boa::Braziers)Br.push_back({float(cos(a)*(R-56)),float(sin(a)*(R-56)),0});
 ABoaPawn Pw;Pw.Tables=&Tab;Pw.Sim.C=Tab.Fight;for(auto&r:Br){(void)r;}
 std::stringstream ps(G("path",""));std::string one;while(std::getline(ps,one,'+')){Boa::EPrinciple p;if(!Boa::FindPower(one,p)){fprintf(stderr,"power?\n");return 2;}Pw.Sim.C.Path.push_back({p});}
 if(!Pw.Sim.C.Path.empty())Pw.Sim.Chosen=G("art","Fused")=="Second"?Boa::EArt::Second:G("art","Fused")=="Own"?Boa::EArt::Own:Boa::EArt::Fused;
 FV3 Lan=BoaLook::Scene(BoaLook::At(Pw.Sim.C.T.StartX-45,Boa::Room.Y-62));
 if(A.count("geo")){Geo=fopen((A["geo"]+".bin").c_str(),"wb");FILE*f=fopen((A["geo"]+".json").c_str(),"w");bool first=true;fprintf(f,"{\"meshes\":[");FArena Ar=BuildArena(R,Lan,Tab.Look,Tab.Dress);Sculpt(Ar.Model,Tab.Look,150);Put(f,Ar.Model,"arena",first);FModel B=BuildBellRoom(R,Lan,Br);Sculpt(B,Tab.Look,30);Put(f,B,"room",first);FModel a;for(const std::string&w:RowNames(D+"/DT_BoaClasses.csv")){a=BuildHero(w);Sculpt(a,Tab.Look,4.5f);Put(f,a,w.c_str(),first);}a=BuildOssric();Sculpt(a,Tab.Look,9);Put(f,a,"Ossric",first);a=BuildVesna();Sculpt(a,Tab.Look,4.5f);Put(f,a,"Vesna",first);a=BuildCorvane();Sculpt(a,Tab.Look,9);Put(f,a,"Corvane",first);a=BuildGlutton();Sculpt(a,Tab.Look,9);Put(f,a,"Glutton",first);
  std::string m;Mats(m,Ar.Model,{},FPose(),false);fprintf(f,"],\"arena\":%s",m.c_str());m="";Mats(m,B,{},FPose(),false);fprintf(f,",\"room\":%s,\"torches\":[",m.c_str());for(size_t i=0;i<Ar.Torches.size();++i)fprintf(f,"%s[%f,%f,%f]",i?",":"",Ar.Torches[i].X,Ar.Torches[i].Y,Ar.Torches[i].Z);auto S=Rotate(SunTurn(Tab.Look),{1,0,0});fprintf(f,"],\"lantern\":[%f,%f],\"fires\":[",Lan.X,Lan.Y);for(size_t i=0;i<Br.size();++i)fprintf(f,"%s[%f,%f]",i?",":"",Br[i].X,Br[i].Y);fprintf(f,"],\"sun\":[%f,%f,%f],\"pal\":{",S.X,S.Y,S.Z);for(int i=0;i<NumSlots;++i)fprintf(f,"%s\"%s\":[%f,%f,%f,%f]",i?",":"",SlotName(i),Tab.Palette.Colors[i].R,Tab.Palette.Colors[i].G,Tab.Palette.Colors[i].B,Tab.Palette.Glow[i]);fprintf(f,"}}");fclose(f);fclose(Geo);return 0;}
 FCam Cam;FLight Lt,Lm;AEvoFx Fx;AEvoFighterVisual He,Os;He.Model=BuildHero(G("class","Unbroken"));Os.Model=BuildBoss(G("boss","Ossric"));Pw.Camera=&Cam;Pw.MagicLight=&Lt;Pw.LampLight=&Lm;Pw.Fx=&Fx;Pw.Hero=&He;He.Gait=Tab.Gait;Pw.Foe=&Os;
 Pw.RefreshMagic();Pw.Sim.Reset(unsigned(F("seed",1)));if(A.count("x")){Pw.Sim.P.X+=F("x",0);Pw.Sim.P.Y+=F("y",0);}if(A.count("alone"))Pw.Sim.C.T.WakeX=1e9;Pw.HeroAt=Pw.HeroWas=BoaLook::At(Pw.Sim.P.X,Pw.Sim.P.Y);Pw.BossAt=Pw.BossWas=BoaLook::At(Pw.Sim.B.X,Pw.Sim.B.Y);FMath::S=unsigned(F("seed",1))*77+5;
 Boa::FPersona Per;bool bIdle=G("tester","Veteran")=="none";for(auto&r:Csv(D+"/DT_BoaTesters.csv"))if(r["---"]==G("tester","Veteran")){
#define X(N) Per.N=std::atof(r.at(#N).c_str());
 BOA_TESTER(X)
#undef X
 }Pw.Tester.Begin(Per,unsigned(F("seed",1))*7919+13);
 if(A.count("magic"))Per.Magic=F("magic",1);if(A.count("shoot"))Per.Shoot=F("shoot",0);Pw.Tester.Who=Per;
 const bool bLog=A.count("log");const double T0=F("from",0),T1=F("to",3),Fps=F("fps",30),Slow=F("slow",1),S0=F("s0",1e9),S1=F("s1",1e9),Speed=F("speed",1);
 FILE*js=nullptr,*bin=nullptr;if(!bLog){js=fopen((A["out"]+".json").c_str(),"w");bin=fopen((A["out"]+".bin").c_str(),"wb");fprintf(js,"{\"class\":\"%s\",\"boss\":\"%s\",\"title\":\"%s\",\"frames\":[",G("class","Unbroken").c_str(),G("boss","Ossric").c_str(),*Tab.Boss.Title);}
 FArena Ar;FModel Room;if(!bLog){Ar=BuildArena(R,Lan,Tab.Look,Tab.Dress);Room=BuildBellRoom(R,Lan,Br);}
 const std::string Acts=G("act","");size_t ActN=0;double ActAt=.5; // tester=none act=LLLH.M presses these buttons in turn
 double t=0,Film=0;int n=0;FVector Anchor;float AFace=0;bool bAnchor=false;const double End=bLog?F("to",90):T1;std::vector<std::pair<double,FSnd>>Heard;
 while(t<End){const bool On=!bLog&&t>=T0-1e-6;double sp=!On?(1.0):(t>=S0&&t<S1?Slow:Speed);float Dt=float((On?1/Fps:1/60.)*sp);t+=Dt;Now=t;size_t s0=Snds.size();
  Pw.Clock+=Dt;Pw.MessageAge+=Dt;Pw.BannerAge+=Dt;Pw.Accumulator+=Dt;
  while(Pw.Accumulator>=Boa::Step){Pw.Accumulator-=float(Boa::Step);Pw.HeroWas=BoaLook::At(Pw.Sim.P.X,Pw.Sim.P.Y);Pw.BossWas=BoaLook::At(Pw.Sim.B.X,Pw.Sim.B.Y);if(!bIdle)Pw.Tester.Play(Pw.Sim);else if(!Acts.empty()&&Pw.Sim.Now>=ActAt){auto&S=Pw.Sim;char k=Acts[ActN%Acts.size()];if(k=='.'){++ActN;ActAt=S.Now+.5;}else if(S.P.State==Boa::EPlayer::Idle||(k=='L'&&S.P.State==Boa::EPlayer::Light&&S.P.T>S.Move().WindUp+S.Move().Active)){++ActN;S.P.Stamina=99;S.Press(k=='H'?Boa::EAct::Heavy:k=='M'?Boa::EAct::Magic:k=='R'?Boa::EAct::Roll:Boa::EAct::Light);ActAt=S.Now+.05;}}Pw.Sim.Tick();if(!bIdle)Pw.Tester.Watch(Pw.Sim);
   if(bLog)for(auto&e:Pw.Sim.Events){std::string k=EV[int(e.Kind)];if(k!="Swing"&&k!="BossSwing"&&k!="Land"&&k!="Drink"&&k!="Cast"){auto&S=Pw.Sim;printf("%.2f %s%s hp%.0f boss%.0f p%d d%.0f %s\n",t,k.c_str(),e.bBig?"!":"",S.P.HP,100*S.B.HP/std::max(1.,S.B.MaxHP),S.B.Phase,std::hypot(S.P.X-S.B.X,S.P.Y-S.B.Y),S.Strike()?S.Strike()->Name.c_str():"");}}
   Pw.HandleEvents();}
  const float K=Pw.Accumulator/float(Boa::Step);Pw.HeroAt=FMath::Lerp(Pw.HeroWas,BoaLook::At(Pw.Sim.P.X,Pw.Sim.P.Y),K);Pw.BossAt=FMath::Lerp(Pw.BossWas,BoaLook::At(Pw.Sim.B.X,Pw.Sim.B.Y),K);
  Fx.Used=0;const float Mv=Pw.Sim.Stop>0?0.f:Dt;Pw.ShowHero(Mv);Pw.ShowBoss(Mv*(Pw.Sim.P.Breath>0?float(Pw.Sim.C.T.BreathSlow):1.f));Pw.ShowWorld(Dt);Pw.ShowLamp(Dt);Pw.ShowTells();Pw.ShowMagic(Dt);Pw.ShowGround(Dt);
  {FPart O,C;for(size_t i=0;i<Br.size();++i){FV3 f=Br[i];f.Z=108;AddFlame(O,C,f,46,Pw.Clock,float(i)*4);}for(size_t i=0;i<Ar.Torches.size();++i)AddFlame(O,C,Ar.Torches[i],34,Pw.Clock,float(i)*3);AddFlame(O,C,{Lan.X,Lan.Y,8},62,Pw.Clock,9);Fx.Batch(BoaLook::Ember,8)=O;Fx.Batch(FLinearColor(1,.65f,.25f),14)=C;}
  Fx.DrawMotes(Pw.HeroAt,Tab.Look,FMath::Lerp(BoaLook::Ember,BoaLook::Stillness,Pw.Calm),5,Pw.Clock);Fx.StepSparks(Mv);Pw.UpdateCamera(Dt);
  if(!On)continue;
  for(size_t i=s0;i<Snds.size();++i)Heard.push_back({Film,Snds[i]});Film+=1/Fps;
  FVector Eye=Cam.Eye,To;float Fv=Cam.Fov;{double p=Cam.Rot.Pitch/57.29578,y=Cam.Rot.Yaw/57.29578;To=Eye+FVector(cos(p)*cos(y),cos(p)*sin(y),sin(p))*400;}
  if(A.count("cam")){std::stringstream s(A["cam"]);std::string who;std::getline(s,who,',');std::vector<double>q;while(std::getline(s,one,','))q.push_back(std::atof(one.c_str()));FVector Sub=who=="boss"?Pw.BossAt:who=="mid"?(Pw.BossAt+Pw.HeroAt)*.5:Pw.HeroAt;if(who=="hand"){FPlace W;W.At=FromWorld(He.LastLocation);W.Turn.Yaw=He.FacingYaw;FV3 h=W.Apply(PoseNode(He.Model.Nodes[0],He.LastPose).Apply(He.LastPose.Bones[B_ForearmR].Apply({1,0,33})));Sub=FVector(h.X,h.Y,h.Z);}if(!bAnchor){bAnchor=true;Anchor=Sub;AFace=float((who=="boss"?Pw.Sim.B.Face:Pw.Sim.P.Face));}Anchor=Anchor+(Sub-Anchor)*.12;
   double total=std::max(.01,(T1-T0)),u=(t-T0)/total;auto L=[&](size_t i){return q[i]+(q[i+1]-q[i])*u;};double a=AFace+L(0)/57.29578,d=L(2),h=L(4),z=L(6);Eye=Anchor+FVector(cos(a)*d,sin(a)*d,h);To=Anchor+FVector(0,0,z);Fv=float(L(8));Eye+=FMath::VRand()*(Pw.Shake*.35);}
  auto&S=Pw.Sim;std::string o;char b[900];snprintf(b,900,"%s{\"t\":%.3f,\"eye\":[%.2f,%.2f,%.2f],\"to\":[%.2f,%.2f,%.2f],\"fov\":%.2f,\"flash\":%.3f,\"dread\":%.3f,\"calm\":%.3f,\"gloom\":%.3f,\"lamp\":[%.2f,%.1f,%.1f,%.1f],\"light\":[%.2f,%.3f,%.3f,%.3f],\"hero\":[%.1f,%.1f],",n?",":"",t,Eye.X,Eye.Y,Eye.Z,To.X,To.Y,To.Z,Fv,Pw.Flash,Pw.Dread,Pw.Calm,Pw.Gloom,Lm.Intensity,Lm.At.X,Lm.At.Y,Lm.At.Z,Lt.Intensity,Lt.C.R,Lt.C.G,Lt.C.B,Pw.HeroAt.X,Pw.HeroAt.Y);o+=b;
  auto PC=Tab.PowerColor(S.Lead());snprintf(b,900,"\"hud\":{\"hp\":%.4f,\"hps\":%.4f,\"hw\":%.1f,\"st\":%.4f,\"sw\":%.1f,\"fo\":%.4f,\"fw\":%.1f,\"form\":\"%s\",\"art\":\"%s\",\"ac\":[%.3f,%.3f,%.3f],\"can\":%d,\"boss\":%d,\"bh\":%.4f,\"bs\":%.4f,\"po\":%.4f,\"fl\":%d,\"lock\":%d,\"msg\":\"%s\",\"ma\":%.3f,\"ban\":\"%s\",\"ba\":%.3f},",S.P.HP/S.MaxHP(),S.P.HPShown/S.MaxHP(),S.MaxHP()*3.6,S.P.Stamina/S.MaxStamina(),S.MaxStamina()*3.6,S.P.Focus/S.MaxFocus(),S.MaxFocus()*3.3,*Tab.FormName(S),*Tab.ArtName(S,S.Chosen),PC.R,PC.G,PC.B,S.P.Focus>=S.ArtCost(),S.B.bActive&&S.B.bAlive,S.B.HP/std::max(1.,S.B.MaxHP),S.B.HPShown/std::max(1.,S.B.MaxHP),S.B.State==Boa::EBoss::Broken?1:S.B.Posture/100,S.P.Flasks,S.bLock,*Pw.MessageText,Pw.MessageAge,*Pw.BannerText,Pw.BannerAge);o+=b;
  for(int w=0;w<2;++w){auto&M=w?Os:He;FPlace P;P.At=BoaLook::Scene(M.LastLocation);P.Turn.Yaw=M.FacingYaw;snprintf(b,900,"\"%s\":{\"hide\":%d,\"tint\":[%.3f,%.3f,%.3f,%.3f],\"heat\":%.3f,\"blade\":[%.3f,%.3f,%.3f,%.3f],\"m\":",w?"boss":"me",M.bHidden,M.Tint.R,M.Tint.G,M.Tint.B,M.Amount,M.Heat,M.Blade.R,M.Blade.G,M.Blade.B,M.BladeGlow);o+=b;Mats(o,M.Model,P,M.LastPose,false);o+="},";}
  FPose Q;Q.Time=Pw.Clock;Q.Trail=Tab.Look.BannerSway;o+="\"arena\":";Mats(o,Ar.Model,{},Q,true);o+=",\"room\":";Mats(o,Room,{},Q,true);o+=",\"fx\":[";bool f1=true;
  for(int i=0;i<Fx.Used;++i){auto&B=Fx.Batches[i];if(B.Part.Tris.empty())continue;std::vector<float>g;for(int k:B.Part.Tris){auto p=B.Part.Pos[size_t(k)];g.push_back(p.Y/100);g.push_back(p.Z/100);g.push_back(-p.X/100);}long at=ftell(bin)/4;fwrite(g.data(),4,g.size(),bin);snprintf(b,900,"%s[%ld,%zu,%.4f,%.4f,%.4f,%.2f]",f1?"":",",at,g.size()/3,B.Color.R,B.Color.G,B.Color.B,B.Glow);f1=false;o+=b;}
  o+="]}\n";fputs(o.c_str(),js);++n;}
 if(js){fprintf(js,"],\"snd\":[");for(size_t i=0;i<Heard.size();++i)fprintf(js,"%s[%.3f,%d,%.3f,%.3f]",i?",":"",Heard[i].first,Heard[i].second.Kind,Heard[i].second.V,Heard[i].second.P);fprintf(js,"]}");fclose(js);fclose(bin);fprintf(stderr,"%s %d frames\n",A["out"].c_str(),n);}
}
