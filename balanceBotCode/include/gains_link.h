#pragma once
#include "gains.h"

// Loads the gains saved in flash, then starts Wi-Fi and MQTT in their own task,
// so a slow reconnect never stalls loop().
void startNetwork();

// Copies gains loaded at boot or changed by the broker into `out`.
// Returns false if there is nothing new.
bool takeGains(Gains& out);
