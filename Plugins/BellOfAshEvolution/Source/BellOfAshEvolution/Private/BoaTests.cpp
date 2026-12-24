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
	return true;
}

#endif
