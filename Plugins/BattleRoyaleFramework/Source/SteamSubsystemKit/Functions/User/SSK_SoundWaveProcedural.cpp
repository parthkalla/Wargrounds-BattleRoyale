// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_SoundWaveProcedural.h"

void USSK_SoundWaveProcedural::SSK_QueueAudio(const TArray<uint8>& AudioData)
{
	ResetAudio();
	if (AudioData.Num() > 0 && AudioData.GetData())
	{
		QueueAudio(AudioData.GetData(), AudioData.Num());
	}
}