#pragma once
#include "gains.h"

// Starts Wi-Fi and MQTT in their own task, so a slow reconnect never stalls loop().
void startNetwork();

// Copies newly received gains into `out`. Returns false if nothing new arrived.
bool takeGains(Gains& out);
