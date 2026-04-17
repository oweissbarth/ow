#pragma once

#include "material.h"
#include "ow/math/vec3.h"

namespace ow::cg {

class HitRecord;
class Ray;

class Diffuse : public Material {
 public:
  bool scatter(const Ray& ray,
               const HitRecord& hit,
               math::Vec3f& attenuation,
               Ray& scattered) const override;
};
}  // namespace ow::cg
