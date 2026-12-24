#include "EvoSound.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

void EvoAudio::Play(UObject* Owner, EEvoSound Kind, float Volume, float Pitch)
{
	const float Length = Kind == EEvoSound::Whack ? 0.18f : Kind == EEvoSound::Clang ? 0.5f : 2.2f;
	constexpr int32 SampleRate = 32000;
	TArray<int16> Samples;
	Samples.SetNumZeroed(FMath::RoundToInt32(Length * SampleRate));
	for (int32 I = 0; I < Samples.Num(); ++I)
	{
		const float Time = static_cast<float>(I) / SampleRate;
		const auto Partial = [Time, Pitch](float Hz, float Decay) { return FMath::Sin(UE_TWO_PI * Hz * Pitch * Time) * FMath::Exp(-Decay * Time); };
		float Value = 0.f;
		if (Kind == EEvoSound::Whack) { Value = Partial(95.f, 22.f) * 0.8f + FMath::FRandRange(-1.f, 1.f) * FMath::Exp(-55.f * Time) * 0.6f; }
		else if (Kind == EEvoSound::Clang) { Value = Partial(1320.f, 12.f) * 0.35f + Partial(2110.f, 16.f) * 0.25f + Partial(3370.f, 24.f) * 0.2f; }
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
