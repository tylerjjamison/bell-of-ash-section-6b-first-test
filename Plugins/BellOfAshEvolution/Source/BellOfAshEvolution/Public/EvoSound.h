#pragma once

#include "CoreMinimal.h"

// Short sounds made in code, so no audio files are needed
enum class EEvoSound : uint8 
{
	Whack, Clang, Bell,
	Stone, Wet, Bone, Bronze, Cloth,	// what was struck, in the order of Boa::ESurface
	Steel, Wood,						// what struck it
	Flood
};

namespace EvoAudio
{
	void Play(UObject* Owner, EEvoSound Kind, float Volume, float Pitch);
}
