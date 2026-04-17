#include "ow/cg/camera.h"
#include "ow/cg/dielectric.h"
#include "ow/cg/diffuse.h"
#include "ow/cg/hittable.h"
#include "ow/cg/hittable_list.h"
#include "ow/cg/image.h"
#include "ow/cg/metal.h"
#include "ow/cg/pbr_material.h"
#include "ow/cg/ray.h"
#include "ow/cg/sampler.h"
#include "ow/cg/sphere.h"
#include "ow/math/vec3.h"
#include "ow/utils/threadpool.h"

#include <spdlog/spdlog.h>
#include <unistd.h>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>

using namespace ow;

math::Vec3f background(const cg::Ray& ray) {
  float t = 0.5 * (ray.direction.y + 1.0);
  return (1 - t) * math::Vec3f(1.0, 1.0, 1.0) + t * math::Vec3f(0.5, 0.7, 1.0);
}
namespace {
cg::Metal metalMat;
cg::Diffuse diffuseMat;
cg::Dielectric dielectricMat;

}  // namespace

math::Vec3f ray_color(const cg::Ray& ray,
                      const cg::Hittable& hitable,
                      int depth) {
  if (depth <= 0) {
    return {0, 0, 0};
  }
  cg::HitRecord record;
  bool hit = hitable.intersect(ray, record, 0.001,
                               std::numeric_limits<float>::infinity());
  if (hit) {
    math::Vec3f attenuation;
    cg::Ray scattered;
    bool scatter_result = false;
    if (record.material.metallic == 1) {
      scatter_result = metalMat.scatter(ray, record, attenuation, scattered);
    } else {
      scatter_result = diffuseMat.scatter(ray, record, attenuation, scattered);
    }
    if (scatter_result) {
      return attenuation * ray_color(scattered, hitable, depth - 1);
    }
    return {0, 0, 0};
  }
  return background(ray);
}

void trace_pixel(math::Vec3f pixel,
                 const cg::Camera& cam,
                 const int samples_per_pixel,
                 const cg::Hittable& world,
                 cg::Image<cg::PixelF32>& im) {
  math::Vec3f c;
  for (int s = 0; s < samples_per_pixel; ++s) {
    auto r = (float(pixel.x) + cg::random_float()) / im.get_width();
    auto g = (float(pixel.y) + cg::random_float()) / im.get_height();
    math::Vec3f p(r, g, 0);
    cg::Ray ray = cam.unproject(p);
    c += ray_color(ray, world, 20);
  }

  c.g = std::sqrt(c.g / float(samples_per_pixel));
  c.r = std::sqrt(c.r / float(samples_per_pixel));
  c.b = std::sqrt(c.b / float(samples_per_pixel));
  im.set(pixel.x, pixel.y, cg::PixelF32{.r = c.r, .g = c.g, .b = c.b});
}

cg::HittableList final_scene() {
  cg::HittableList world;
  cg::PBRMaterial material_ground{.albedo = math::Vec3f(0.5f, 0.5f, 0.5f),
                                  .metallic = 0,
                                  .roughness = 1.0f,
                                  .emissive = math::Vec3f(0.0f, 0.0f, 0.0f),
                                  .ior = 1.0f};
  world.add(std::make_shared<cg::Sphere>(math::Vec3f(0.0, -1000, 0), 1000,
                                         material_ground));

  for (int a = -11; a < 11; ++a) {
    for (int b = -11; b < 11; ++b) {
      float mat_random = cg::random_float();
      math::Vec3f position(a + 0.9 * cg::random_float(), 0.2,
                           b + 0.9 * cg::random_float());
      if ((position - math::Vec3f(4, 0.2, 0)).length() > 0.9) {
        cg::PBRMaterial sphere_mat;
        if (mat_random < 0.8) {
          sphere_mat = {.albedo = cg::random() * cg::random(),
                        .metallic = 0,
                        .roughness = 1.0f,
                        .emissive = math::Vec3f(0.0f, 0.0f, 0.0f),
                        .ior = 1.0f};
        } else if (mat_random < 0.95) {
          sphere_mat = {.albedo = cg::random(0.5, 1),
                        .metallic = 1,
                        .roughness = cg::random_float(0, 0.5),
                        .emissive = math::Vec3f(0.0f, 0.0f, 0.0f),
                        .ior = 1.0f};
        } else {
          sphere_mat = {.albedo = math::Vec3f(1.0f, 1.0f, 1.0f),
                        .metallic = 0,
                        .roughness = 0,
                        .emissive = math::Vec3f(0.0f, 0.0f, 0.0f),
                        .ior = 1.5f};
        }
        spdlog::debug("adding sphere");
        world.add(std::make_shared<cg::Sphere>(position, 0.2, sphere_mat));
      }
    }
  }
  cg::PBRMaterial mat1 = {.albedo = math::Vec3f(1.0f, 1.0f, 1.0f),
                          .metallic = 0,
                          .roughness = 0,
                          .emissive = math::Vec3f(0.0f, 0.0f, 0.0f),
                          .ior = 1.5f};
  world.add(std::make_shared<cg::Sphere>(math::Vec3f(0, 1, 0), 1.0, mat1));

  cg::PBRMaterial mat2 = {.albedo = math::Vec3f(0.4, 0.2, 0.1),
                          .metallic = 0,
                          .roughness = 1.0f,
                          .emissive = math::Vec3f(0.0f, 0.0f, 0.0f),
                          .ior = 1.0f};
  world.add(std::make_shared<cg::Sphere>(math::Vec3f(-4, 1, 0), 1.0, mat2));

  cg::PBRMaterial mat3 = {.albedo = math::Vec3f(0.7, 0.6, 0.5),
                          .metallic = 1,
                          .roughness = 0.0f,
                          .emissive = math::Vec3f(0.0f, 0.0f, 0.0f),
                          .ior = 1.0f};
  world.add(std::make_shared<cg::Sphere>(math::Vec3f(4, 1, 0), 1.0, mat3));

  return world;
}

int main() {
  /*const int imWidth = 600;
  const int imHeight = 400;*/
  const int imWidth = 150;
  const int imHeight = 100;

  cg::Image im(imWidth, imHeight);

  math::Vec3f cam_pos = math::Vec3f(13, 2, 3);
  math::Vec3f lookat = math::Vec3f(0, 0, 0);
  cg::Camera cam(cam_pos, lookat, math::Vec3f(0, 1, 0),
                 cg::SensorData(35.6, 23.8), cg::LensData(50, 10.0, 0.8));

  cg::HittableList world = final_scene();

  int samples_per_pixel = 500;

  utils::ThreadPool pool;

  for (int i = 0; i < imWidth; ++i) {
    for (int j = 0; j < imHeight; ++j) {
      math::Vec3f pixel(i, j, 0.f);
      auto job = [pixel, &cam, samples_per_pixel, &world, &im]() {
        trace_pixel(pixel, cam, samples_per_pixel, world, im);
      };
      pool.add_job(job);
    }
  }

  while (pool.has_work()) {
    float done = imWidth * imHeight - (float)pool.get_remaining();
    float percentage = done / (imWidth * imHeight);
    spdlog::info("{}%", percentage * 100);
    sleep(1);
  }

  pool.join();
  if (!im.savePPM("result.ppm")) {
    spdlog::error("Failed to save image");
  }
}
