# Cuts the animation, effects and camera code out of the Unreal game, for film.cpp and Tools/Web. Usage: cut.py <source folder>
import sys
S=sys.argv[1]; g,h,v=(open(S+f).read() for f in('/Private/BoaGame.cpp','/Public/BoaGame.h','/Private/EvoVisuals.cpp'))
def cut(t,a,b): i=t.index(a); return t[i:t.index(b,i)]
def out(n,t): open(n,'w').write(t)
out('gen_look.h',cut(g,'namespace BoaLook','ABoaPawn::ABoaPawn()'))
out('gen_members.h',cut(h,'	struct FSpike','	UPROPERTY()\n	TObjectPtr<UCameraComponent>'))
out('gen_state.h',cut(h,'	FVector HeroAt =','	int32 AutoShots'))
out('gen_funcs.h',cut(h,'	void ShedAsh(','	void Restart(')+cut(h,'	bool IsGale()','\n};'))
out('gen_fx.h',cut(v,'void AEvoFighterVisual::Animate','void AEvoFighterVisual::SetBlade')+cut(v,'bool AEvoFighterVisual::GetLamp','// ---------- Effects')+cut(v,'EvoScene::FPart& AEvoFx::Batch','void AEvoFx::Commit'))
out('gen_route.h',open(S+'/Private/BoaGameRoute.inl').read()+open(S+'/Private/BoaGameSound.inl').read())
out('gen_pawn.h',cut(g,'void ABoaPawn::ClearEffects()','// ---------- Evolving')+cut(g,'void ABoaPawn::Say(','#include "BoaGameRoute.inl"'))
