// generator.h - proceduralno generisanje resivih nivoa
#pragma once
#include "levels.h"

// difficulty >= 1; veca tezina = vise ogledala, manje mete, suvisna ogledala
Level generateLevel(unsigned seed, int difficulty);
