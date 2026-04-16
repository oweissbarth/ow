#pragma once

#include "type_concepts.h"

#include <iostream>

namespace ow::math {
template <Numeric T>
class Vec4 {
 public:
  Vec4(const T x, const T y, const T z, const T w) : x(x), y(y), z(z), w(w) {};
  Vec4() : x(0), y(0), z(0), w(0) {};

  template <Numeric T2>
  explicit Vec4(const Vec4<T2> other)
      : x(other.x), y(other.y), z(other.z), w(other.w) {};

  union {
    T x, r;
  };
  union {
    T y, g;
  };
  union {
    T z, b;
  };
  union {
    T w, a;
  };
};

template <Numeric T>
std::ostream& operator<<(std::ostream& os, const Vec4<T>& v);

using Vec4f = Vec4<float>;
using Vec4i = Vec4<int>;
using Vec4s = Vec4<short>;
using Vec4ui = Vec4<uint>;
}  // namespace ow::math