// the sound output the game's mixer feeds. every port implements this.
#pragma once

namespace port {

// fills frames of interleaved stereo float. called on the host's audio thread.
using AudioRender = void (*)(float* samples, int frames, void* user);

// the rate the output takes, asked before the first voice: the wanted one or 48000 (vita)
int PickAudioRate(int wanted);
bool StartAudio(int sampleRate, AudioRender render, void* user);
// what the game's mixer did since the last call, as a line for the log. false when it mixed nothing
bool DescribeAudio(char* text, unsigned size);
void StopAudio();
// how often the output had nothing to play since the last call
unsigned TakeAudioGaps();

}
