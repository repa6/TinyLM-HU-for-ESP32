#pragma once
// Alapbeállítás: a panel a routertől kap címet, és a http://morzsa.local/ néven is elérhető.
// Fix címhez másold a helyi.pelda.h fájlt helyi.h néven, és írd át. A helyi.h nem kerül a Git-repóba.
#if __has_include("helyi.h")
#include "helyi.h"
#endif
#ifndef MORZSA_CIM
#define MORZSA_CIM "http://morzsa.local/"
#endif
// A válaszadás közben villogó LED lába. A legtöbb ESP32 DevKit panelen a GPIO 2. Ha nincs LED: -1.
#ifndef MORZSA_LED
#define MORZSA_LED 2
#endif
// A Wi-Fi adatai az NVS-ben vannak, így a frissítőprogram is el tudja olvasni őket.
constexpr char STORE[] = "morzsa", STORE_SSID[] = "ssid", STORE_PASS[] = "pass";
