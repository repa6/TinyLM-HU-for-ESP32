#pragma once
// Alapbeállítás: a panel a routertől kap címet, és a http://morzsa.local/ néven is elérhető.
// Fix címhez másold a helyi.pelda.h fájlt helyi.h néven, és írd át. A helyi.h nem kerül a Git-repóba.
#if __has_include("helyi.h")
#include "helyi.h"
#endif
#ifndef MORZSA_CIM
#define MORZSA_CIM "http://morzsa.local/"
#endif
