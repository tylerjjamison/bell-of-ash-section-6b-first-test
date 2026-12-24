#pragma once

#include "CoreMinimal.h"

// Short sounds made in code, so no audio files are needed
enum class EEvoSound : uint8 { Whack, Clang, Bell };

namespace EvoAudio
{
	void Play(UObject* Owner, EEvoSound Kind, float Volume, float Pitch);
}
