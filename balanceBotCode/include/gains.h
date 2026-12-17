#pragma once
#include <initializer_list>
#include <math.h>
#include <stdio.h>

struct Gains {
  float kp;
  float ki;
  float kd;
};

inline bool sameGains(const Gains& a, const Gains& b) {
  return a.kp == b.kp && a.ki == b.ki && a.kd == b.kd;
}

// Reads "kp,ki,kd". Returns false and leaves `out` alone unless the text is
// exactly three finite, non-negative numbers.
inline bool parseGains(const char* text, Gains& out) {
  Gains g;
  int used = 0;
  if (sscanf(text, " %f , %f , %f %n", &g.kp, &g.ki, &g.kd, &used) != 3) return false;
  if (text[used] != '\0') return false;
  for (float v : {g.kp, g.ki, g.kd}) {
    if (!isfinite(v) || v < 0) return false;
  }
  out = g;
  return true;
}
