#pragma once

#include "ow/cg/pbr_material.h"
#include "ow/io/sceneloader.h"

// Forward declarations of the tinygltf 3 (C API) types.
struct tg3_node;
struct tg3_model;
struct tg3_accessor;
struct tg3_material;

namespace ow::cg {
class Camera;
class Object;
}  // namespace ow::cg

namespace ow::io {
class GLTFLoader : public SceneLoader {
 public:
  static std::shared_ptr<cg::Scene> load(const std::string& path);

 private:
  static std::shared_ptr<cg::Camera> load_camera(const tg3_node& node,
                                                 const tg3_model& model);
  static std::shared_ptr<cg::Object> load_object(const tg3_node& node,
                                                 const tg3_model& model);
  template <typename T>
  static std::vector<math::Vec3<T>> load_from_buffer(
      const tg3_accessor& accessor,
      const tg3_model& model);

  static std::shared_ptr<cg::PBRMaterial> load_material(
      const tg3_material& material);
};
}  // namespace ow::io