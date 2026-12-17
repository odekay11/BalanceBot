// Host test, no board needed:
//   c++ -std=c++17 -Iinclude test/host/test_gains.cpp -o /tmp/test_gains && /tmp/test_gains
#include <cassert>
#include <cstdio>
#include "gains.h"

int main() {
  Gains g{1, 2, 3};
  assert(parseGains("12,0,0.4", g));
  assert(g.kp == 12.0f && g.ki == 0.0f && g.kd == 0.4f);

  const char* bad[] = {"", "1,2", "1,2,3,4", "a,2,3", "1,2,3x", "-1,0,0",
                       "nan,0,0", "inf,0,0", "1e39,0,0"};
  for (const char* text : bad) {
    assert(!parseGains(text, g));
    assert(g.kp == 12.0f && g.kd == 0.4f);  // rejected input changes nothing
  }

  assert(sameGains({1, 2, 3}, {1, 2, 3}));
  assert(!sameGains({1, 2, 3}, {1.5f, 2, 3}));
  assert(!sameGains({1, 2, 3}, {1, 2.5f, 3}));
  assert(!sameGains({1, 2, 3}, {1, 2, 3.5f}));
  puts("gains: OK");
}
