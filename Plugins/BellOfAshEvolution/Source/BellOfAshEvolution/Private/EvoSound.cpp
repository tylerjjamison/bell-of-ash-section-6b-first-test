#include "EvoSound.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

void EvoAudio::Play(UObject* Owner, EEvoSound Kind, float Volume, float Pitch)
{
	static const float Lengths[] = { 0.18f, 0.5f, 2.2f, 0.17f, 0.36f, 0.15f, 1.1f, 0.17f, 0.36f, 0.17f, 3.2f };
	const float Length = Lengths[static_cast<int32>(Kind)];
	float Low = 0.f;	// noise with the hiss taken off
	constexpr int32 SampleRate = 32000;
	TArray<int16> Samples;
	Samples.SetNumZeroed(FMath::RoundToInt32(Length * SampleRate));
	for (int32 I = 0; I < Samples.Num(); ++I)
	{
		const float Time = static_cast<float>(I) / SampleRate;
		const auto Partial = [Time, Pitch](float Hz, float Decay) { return FMath::Sin(UE_TWO_PI * Hz * Pitch * Time) * FMath::Exp(-Decay * Time); };
		const auto Noise = [Time](float Decay) { return FMath::FRandRange(-1.f, 1.f) * FMath::Exp(-Decay * Time); };
		float Value = 0.f;
		Low += (FMath::FRandRange(-1.f, 1.f) - Low) * (Kind == EEvoSound::Flood ? 0.035f : 0.2f);
		if (Kind == EEvoSound::Whack) { Value = Partial(95.f, 22.f) * 0.8f + FMath::FRandRange(-1.f, 1.f) * FMath::Exp(-55.f * Time) * 0.6f; }
		else if (Kind == EEvoSound::Clang) { Value = Partial(1320.f, 12.f) * 0.35f + Partial(2110.f, 16.f) * 0.25f + Partial(3370.f, 24.f) * 0.2f; }
		else if (Kind == EEvoSound::Stone) { Value = Partial(210.f, 38.f) * 0.45f + Partial(520.f, 60.f) * 0.25f + Noise(70.f) * 0.6f; }
		else if (Kind == EEvoSound::Wet) { Value = Partial(130.f, 26.f) * 0.4f + Low * FMath::Exp(-13.f * Time) * 1.5f + Noise(60.f) * 0.2f; }
		else if (Kind == EEvoSound::Bone) { Value = Partial(640.f, 34.f) * 0.4f + Partial(1110.f, 48.f) * 0.3f + Noise(120.f) * 0.4f; }
		else if (Kind == EEvoSound::Bronze) { Value = Partial(196.f, 3.4f) * 0.3f + Partial(392.f, 4.4f) * 0.2f + Partial(531.f, 6.f) * 0.18f + Partial(1180.f, 14.f) * 0.18f + Noise(90.f) * 0.3f; }
		else if (Kind == EEvoSound::Cloth) { Value = Partial(82.f, 30.f) * 0.6f + Low * FMath::Exp(-30.f * Time) * 1.1f; }
		else if (Kind == EEvoSound::Steel) { Value = Partial(1870.f, 15.f) * 0.3f + Partial(2930.f, 22.f) * 0.22f + Partial(4410.f, 32.f) * 0.14f + Noise(140.f) * 0.3f; }
		else if (Kind == EEvoSound::Wood) { Value = Partial(310.f, 30.f) * 0.5f + Partial(720.f, 46.f) * 0.3f + Noise(110.f) * 0.3f; }
		else if (Kind == EEvoSound::Flood) { Value = (Low * 4.f + FMath::Sin(UE_TWO_PI * 41.f * Time) * 0.18f) * FMath::Sin(UE_PI * Time / Length); }
		else { Value = Partial(110.f, 1.6f) * 0.4f + Partial(220.f, 2.f) * 0.3f + Partial(262.f, 2.6f) * 0.2f + Partial(440.f, 4.f) * 0.12f; }
		const float FadeOut = FMath::Min(1.f, (Length - Time) * 40.f);
		Samples[I] = static_cast<int16>(FMath::Clamp(Value * FadeOut, -1.f, 1.f) * 30000.f);
	}
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(Owner);
	Wave->SetSampleRate(SampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = INDEFINITELY_LOOPING_DURATION;
	Wave->bLooping = false;
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
	if (UAudioComponent* Audio = UGameplayStatics::SpawnSound2D(Owner, Wave, Volume)) { Audio->StopDelayed(Length + 0.1f); }
}
