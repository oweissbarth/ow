#include "diffuse.h"
#include "hittable.h"
#include "ray.h"
#include "sampler.h"

namespace ow::cg {
bool Diffuse::scatter(const Ray& ray,
                      const HitRecord& hit,
                      math::Vec3f& attenuation,
                      Ray& scattered) const {
  math::Vec3f scatter_direction = hit.normal + random_unit_vector();
  if (scatter_direction.near_zero())
    scatter_direction = hit.normal;
  scattered = Ray(hit.pos, scatter_direction.normalized());
  attenuation = hit.material.albedo;
  return true;
}
}  // namespace ow::cg