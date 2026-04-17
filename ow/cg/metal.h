#pragma once

#include "hittable.h"
#include "material.h"
#include "ow/math/vec3.h"
#include "ray.h"
#include "sampler.h"

namespace ow::cg {
class Metal : public Material {
 public:
  bool scatter(const Ray& ray,
               const HitRecord& hit,
               math::Vec3f& attenuation,
               Ray& scattered) const override;
};
}  // namespace ow::cg
