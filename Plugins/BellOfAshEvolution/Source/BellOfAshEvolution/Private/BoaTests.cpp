#include "BoaTables.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Run in the editor under Tools > Session Frontend > Automation, or let Build-Mac.command run it
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoaSliceTest, "BellOfAsh.Slice", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBoaSliceTest::RunTest(const FString& Parameters)
{
	UBoaTables* Tables = NewObject<UBoaTables>();
	const bool bLoaded = Tables->LoadFight(TEXT("Unbroken"), TEXT("Normal"));
	for (const FString& Problem : Tables->Problems) { AddError(Problem); }
	if (!TestTrue(TEXT("Tables load"), bLoaded)) { return false; }

	Boa::FSim Sim;
	Sim.C = Tables->Fight;
	Sim.Reset(7);
	const auto Run = [&Sim](int32 Steps) { for (int32 I = 0; I < Steps; ++I) { Sim.Tick(); } };
	TestTrue(TEXT("The Unbroken has 128 health"), FMath::Abs(static_cast<float>(Sim.P.HP) - 128.f) < 0.01f);
	Sim.Press(Boa::EAct::Light); Run(1);
	TestTrue(TEXT("A light attack costs 18 stamina"), FMath::Abs(static_cast<float>(Sim.P.Stamina) - 72.f) < 0.01f);
	Run(120);
	Sim.MoveX = 1.0; Run(90); Sim.MoveX = 0.0;
	TestTrue(TEXT("Ossric wakes"), Sim.B.bActive);
	Sim.ToggleLock();
	TestTrue(TEXT("Lock-on holds"), Sim.bLock);
	// Stand and parry until one lands
	bool bParried = false;
	for (int32 I = 0; I < 60 * 60 && !bParried && Sim.P.State != Boa::EPlayer::Dead; ++I)
	{
		const Boa::FStrike* Strike = Sim.Strike();
		const double Left = Strike ? Sim.StrikeWindUp() - Sim.B.T : 9.0;
		Sim.Guard(Strike && Strike->bParryable && Left < 0.1 && Left > -0.2);
		Sim.Tick();
		bParried = Sim.B.Parries > 0;
	}
	TestTrue(TEXT("A well-timed guard parries"), bParried);

	// Every class loads with its own weapon and moves
	for (const TCHAR* Class : { TEXT("Unbroken"), TEXT("Zenks"), TEXT("Shrimp"), TEXT("Curseborn"), TEXT("Squirrel"), TEXT("Fourswarm") })
	{
		UBoaTables* Each = NewObject<UBoaTables>();
		TestTrue(*FString::Printf(TEXT("%s loads"), Class), Each->LoadFight(Class, TEXT("Normal")));
		TestTrue(*FString::Printf(TEXT("%s has their own spells"), Class), Each->Fight.Spells.size() > 0);
		TestTrue(*FString::Printf(TEXT("%s has their own dodges"), Class), Each->Fight.Dodges[0].Fast > 0.0);
		for (const FString& Problem : Each->Problems) { AddError(Problem); }
	}

	// The road to the Jailer loads whole: everyone on it, the bell, and the lock on the gate
	UBoaTables* Road = NewObject<UBoaTables>();
	const bool bWay = Road->LoadFight(TEXT("Unbroken"), TEXT("Normal"), TEXT("Fresh"), TEXT("Jailer"), true);
	for (const FString& Problem : Road->Problems) { AddError(Problem); }
	if (!TestTrue(TEXT("The road loads"), bWay)) { return false; }
	TestTrue(TEXT("The road has people, embers, notes and a bell"), Road->Fight.Foes.size() == 8 && Road->Fight.Map.Spawns.size() > 20 && Road->Fight.Map.Embers.size() == 2 && Road->Fight.Map.Notes.size() > 0 && Road->Fight.Map.Bell.X != 0.0);
	Boa::FSim Walk;
	Walk.C = Road->Fight;
	Walk.Reset(7);
	TestTrue(TEXT("You wake at the first ember"), Walk.EmberNear() == 0);
	const double Began = Walk.P.X;
	Walk.MoveX = 1.0; for (int32 I = 0; I < 60; ++I) { Walk.Tick(); }
	TestTrue(TEXT("And can walk away from it"), Walk.P.X > Began + 20.0);

	// Vesna loads, wakes and can be fought to an end
	UBoaTables* Lamp = NewObject<UBoaTables>();
	const bool bVesna = Lamp->LoadFight(TEXT("Unbroken"), TEXT("Normal"), TEXT("Fresh"), TEXT("Vesna"));
	for (const FString& Problem : Lamp->Problems) { AddError(Problem); }
	if (!TestTrue(TEXT("Vesna loads"), bVesna)) { return false; }
	TestTrue(TEXT("Vesna has her own numbers"), Lamp->Fight.Foe == Boa::EFoe::Vesna && Lamp->Fight.T.BossRadius == 17.0 && Lamp->Fight.Gift == Boa::EPrinciple::Fire);
	TestTrue(TEXT("Every boss is a table row"), Lamp->RowNames(TEXT("BoaBosses")).Num() == 5);
	Boa::FSim Dusk;
	Dusk.C = Lamp->Fight;
	Dusk.Reset(3);
	Boa::FTester Second;
	Second.Begin(Lamp->Persona(TEXT("Veteran")), 5);
	bool bEnded = false;
	for (int32 I = 0; I < 60 * 600 && !bEnded; ++I)
	{
		Second.Play(Dusk); Dusk.Tick(); Second.Watch(Dusk);
		for (const Boa::FEvent& E : Dusk.Events) { bEnded |= E.Kind == Boa::EEvent::Won || E.Kind == Boa::EEvent::Died; }
		Dusk.Events.clear();
	}
	TestTrue(TEXT("The Veteran finishes the fight with Vesna"), bEnded);

	// Corvane loads, wakes and can be fought to an end
	UBoaTables* Tomb = NewObject<UBoaTables>();
	const bool bCorvane = Tomb->LoadFight(TEXT("Unbroken"), TEXT("Normal"), TEXT("Fresh"), TEXT("Corvane"));
	for (const FString& Problem : Tomb->Problems) { AddError(Problem); }
	if (!TestTrue(TEXT("Corvane loads"), bCorvane)) { return false; }
	TestTrue(TEXT("Corvane has his own numbers"), Tomb->Fight.Foe == Boa::EFoe::Corvane && Tomb->Fight.T.BossRadius == 26.0 && Tomb->Fight.Gift == Boa::EPrinciple::Cold);
	Boa::FSim Grave;
	Grave.C = Tomb->Fight;
	Grave.Reset(3);
	Boa::FTester Third;
	Third.Begin(Tomb->Persona(TEXT("Veteran")), 5);
	bool bBuried = false;
	for (int32 I = 0; I < 60 * 600 && !bBuried; ++I)
	{
		Third.Play(Grave); Grave.Tick(); Third.Watch(Grave);
		for (const Boa::FEvent& E : Grave.Events) { bBuried |= E.Kind == Boa::EEvent::Won || E.Kind == Boa::EEvent::Died; }
		Grave.Events.clear();
	}
	TestTrue(TEXT("The Veteran finishes the fight with Corvane"), bBuried);

	// The Oracle loads, wakes and can be fought to an end
	UBoaTables* Table = NewObject<UBoaTables>();
	const bool bOracle = Table->LoadFight(TEXT("Unbroken"), TEXT("Normal"), TEXT("Fresh"), TEXT("Glutton"));
	for (const FString& Problem : Table->Problems) { AddError(Problem); }
	if (!TestTrue(TEXT("The Oracle loads"), bOracle)) { return false; }
	TestTrue(TEXT("The Oracle has his own numbers"), Table->Fight.Foe == Boa::EFoe::Oracle && Table->Fight.T.BossRadius == 34.0 && Table->Fight.Gift == Boa::EPrinciple::Heat);
	Boa::FSim Feast;
	Feast.C = Table->Fight;
	Feast.Reset(3);
	Boa::FTester Fourth;
	Fourth.Begin(Table->Persona(TEXT("Veteran")), 5);
	bool bFed = false;
	for (int32 I = 0; I < 60 * 600 && !bFed; ++I)
	{
		Fourth.Play(Feast); Feast.Tick(); Fourth.Watch(Feast);
		for (const Boa::FEvent& E : Feast.Events) { bFed |= E.Kind == Boa::EEvent::Won || E.Kind == Boa::EEvent::Died; }
		Feast.Events.clear();
	}
	TestTrue(TEXT("The Veteran finishes the fight with the Oracle"), bFed);

	// The pirate: lighter, quicker, and his magic moves him
	const bool bPirate = Tables->LoadFight(TEXT("Zenks"), TEXT("Normal"));
	for (const FString& Problem : Tables->Problems) { AddError(Problem); }
	if (!TestTrue(TEXT("The Zenks Pirate loads"), bPirate)) { return false; }
	Boa::FSim Wind;
	Wind.C = Tables->Fight;
	Wind.Reset(7);
	const double From = Wind.P.X;
	Wind.Press(Boa::EAct::Magic); Wind.Tick();
	TestTrue(TEXT("Nothing can touch him during Gale Step"), Wind.P.bSafe);
	for (int32 I = 0; I < 30; ++I) { Wind.Tick(); }
	TestTrue(TEXT("Gale Step carries him about five metres"), Wind.P.X - From > 230.0 && Wind.P.X - From < 280.0);

	// Evolving at the lantern: a second power, then a fused spell
	Boa::FSim Evolved;
	Evolved.C = Tables->Fight;
	Evolved.Reset(7);
	Evolved.Points = 2;
	TestTrue(TEXT("Wind and Water stand one step apart"), Boa::RingGap(Boa::EPrinciple::Wind, Boa::EPrinciple::Water) == 1);
	TestTrue(TEXT("A second power can be taken"), Evolved.Evolve(Boa::EPrinciple::Cold, false));
	TestTrue(TEXT("It starts weaker than your own"), Evolved.Power(Boa::EPrinciple::Cold) < 1.0 && Evolved.Power(Boa::EPrinciple::Wind) > 0.99);
	TestTrue(TEXT("A third power cannot"), !Evolved.Evolve(Boa::EPrinciple::Fire, false));
	TestTrue(TEXT("Wind and Cold fuse into Blizzard"), Tables->ArtName(Evolved, Boa::EArt::Fused) == TEXT("Blizzard"));
	Evolved.P.Focus = 100.0;
	Evolved.Press(Boa::EAct::Magic);
	bool bRime = false;
	for (int32 I = 0; I < 40; ++I) { Evolved.Tick(); for (const Boa::FEvent& E : Evolved.Events) { bRime |= E.Kind == Boa::EEvent::Rime; } Evolved.Events.clear(); }
	TestTrue(TEXT("Blizzard dashes, then bursts with frost"), bRime && Evolved.P.X - From > 200.0);

	// A playtester can finish a fight without getting stuck
	Boa::FTester Tester;
	Tester.Begin(Tables->Persona(TEXT("Veteran")), 5);
	Wind.Reset(9);
	bool bOver = false;
	for (int32 I = 0; I < 60 * 600 && !bOver; ++I)
	{
		Tester.Play(Wind); Wind.Tick(); Tester.Watch(Wind);
		for (const Boa::FEvent& E : Wind.Events) { bOver |= E.Kind == Boa::EEvent::Won || E.Kind == Boa::EEvent::Died; }
		Wind.Events.clear();
	}
	TestTrue(TEXT("The Veteran finishes a fight"), bOver);
	return true;
}

#endif
