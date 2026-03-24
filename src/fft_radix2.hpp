#pragma once

#include <algorithm>
#include <cmath>
#include <complex>

inline void fft_radix2(std::complex<float>* a, int n) {
  constexpr float kPi = 3.14159265f;
  int j = 0;
  for (int i = 1; i < n; ++i) {
    int bit = n >> 1;
    for (; (j & bit) != 0; bit >>= 1) {
      j ^= bit;
    }
    j ^= bit;
    if (i < j) std::swap(a[i], a[j]);
  }
  for (int len = 2; len <= n; len <<= 1) {
    float ang = -2.f * kPi / static_cast<float>(len);
    std::complex<float> wlen(std::cos(ang), std::sin(ang));
    for (int i = 0; i < n; i += len) {
      std::complex<float> w(1.f, 0.f);
      for (int k = 0; k < len / 2; ++k) {
        std::complex<float> u = a[i + k];
        std::complex<float> v = a[i + k + len / 2] * w;
        a[i + k] = u + v;
        a[i + k + len / 2] = u - v;
        w *= wlen;
      }
    }
  }
}
