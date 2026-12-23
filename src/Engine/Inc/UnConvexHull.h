// the convex pieces of a simple collision shape.
#pragma once

#include "EngineClasses.h"

void AddVertexIfNotPresent(TArray<FVector>& vertices, const FVector& vertex); // 8238ce80 adds
// 82572cb8: takes out points that are double. 0 when the rest is flat.
UBOOL EnsureHullIsValid(TArray<FVector>& vertices);
UBOOL GenerateHullData(FKConvexElem& elem);      // 82577e28, 0 when there is no hull
void GenPermutedVertexData(FKConvexElem& elem);  // 82578b28
