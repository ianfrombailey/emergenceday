// port: what the xdk layer and the launcher need from the host outside of graphics. every port implements this.
#pragma once

#include <cstdint>
#include <functional>

namespace port {

// runs the game on its own thread while the calling thread serves the host's event loop. returns the game's result.
int RunApp(int (*game)(int, char**), int argc, char** argv);
// the game's exit, from any thread
[[noreturn]] void ExitApp(int code);
// true once the host has asked the app to quit. the game polls it and shuts down the normal way.
bool QuitRequested();

// the buttons are xinput's bits
struct PadState {
    bool Connected;
    uint16_t Buttons;
    uint8_t LeftTrigger;
    uint8_t RightTrigger;
    int16_t LeftX;
    int16_t LeftY;
    int16_t RightX;
    int16_t RightY;
};

// pads 0 to 3. pad 0 is the keyboard together with the first controller.
void ReadPad(uint32_t index, PadState* state);
#if defined(__vita__)
// once a frame of the game, before it reads the pad: a tap shorter than the frame is not lost, and the rear touch pad rests
// while a menu is open
void BeginTick(bool menuOpen);
#endif
void SetPadVibration(uint32_t index, uint16_t left, uint16_t right);

// asks the player for a line of text. the call returns at once; done runs on any thread, with nullptr when cancelled.
void AskText(const char16_t* prompt, const char16_t* suggested, uint32_t maxLength, std::function<void(const char16_t*)> done);

// the folder holding the disc's files (default.xex, WarGame/). the host decides where it is.
const char* GameRoot();
// what the log holds goes to its file now
void FlushLogNow();
// the folder the game keeps its saves and written files in, made when missing
const char* StoragePath();
// the words after the program name, joined by spaces
const char* CommandLine();

}
