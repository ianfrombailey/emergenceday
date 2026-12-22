// script structs and native classes of GameFramework. written by tools/gen_classes.py, do not edit.
#pragma once

#include "EngineClasses.h"

class AGamePawn;
class AGamePlayerController;

class AGamePawn : public APawn
{
    DECLARE_CLASS(AGamePawn, APawn, UObject, 0x5, "GameFramework", "Game")

};

class AGamePlayerController : public APlayerController
{
    DECLARE_CLASS(AGamePlayerController, APlayerController, UObject, 0x4, "GameFramework", "Game")

};
