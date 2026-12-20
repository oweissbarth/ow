#include "ow/cg/mesh.h"

#include "ow/cg/pbr_material.h"
#include "ow/math/mat4.h"
#include "ow/math/quaternion.h"

#include <tiny_gltf_v3.h>

#include <spdlog/spdlog.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <span>
#include <string_view>
#include "gltf.h"
#include "ow/cg/camera.h"
#include "ow/cg/object.h"
#include "ow/cg/scene.h"
#include "ow/math/vec3.h"

namespace ow::io {

namespace {

// tinygltf 3 is built without filesystem support, so provide the callbacks
// it needs to read the main file and external buffers.
int32_t read_file(uint8_t** out_data,
                  uint64_t* out_size,
                  const char* path,
                  uint32_t /*path_len*/,
                  void* /*user_data*/) {
  std::FILE* file = std::fopen(path, "rb");
  if (file == nullptr) {
    return 0;
  }
  std::fseek(file, 0, SEEK_END);
  long size = std::ftell(file);
  std::fseek(file, 0, SEEK_SET);
  if (size < 0) {
    std::fclose(file);
    return 0;
  }
  auto* data = static_cast<uint8_t*>(std::malloc(static_cast<size_t>(size)));
  if (data == nullptr) {
    std::fclose(file);
    return 0;
  }
  size_t read = std::fread(data, 1, static_cast<size_t>(size), file);
  std::fclose(file);
  if (read != static_cast<size_t>(size)) {
    std::free(data);
    return 0;
  }
  *out_data = data;
  *out_size = static_cast<uint64_t>(size);
  return 1;
}

void free_file(uint8_t* data,
               uint64_t /*size*/,
               void* /*user_data*/) {
  std::free(data);
}

int32_t file_exists(const char* path,
                    uint32_t /*path_len*/,
                    void* /*user_data*/) {
  std::FILE* file = std::fopen(path, "rb");
  if (file == nullptr) {
    return 0;
  }
  std::fclose(file);
  return 1;
}

// Returns the accessor index of the named attribute or -1 if not present.
int32_t find_attribute(const tg3_primitive& primitive, const char* name) {
  for (uint32_t i = 0; i < primitive.attributes_count; i++) {
    if (tg3_str_equals_cstr(primitive.attributes[i].key, name) != 0) {
      return primitive.attributes[i].value;
    }
  }
  return -1;
}

std::string to_string(tg3_str str) {
  if (str.data == nullptr) {
    return {};
  }
  return {str.data, str.len};
}

}  // namespace

std::shared_ptr<cg::Scene> GLTFLoader::load(const std::string& path) {
  if (!path.ends_with(".gltf") && !path.ends_with(".glb")) {
    return {};
  }

  tinygltf3::Model model;
  tinygltf3::ErrorStack errors;

  tg3_parse_options options;
  tg3_parse_options_init(&options);
  options.images_as_is = 1;  // textures are not used by the loader (yet)
  options.fs.read_file = read_file;
  options.fs.free_file = free_file;
  options.fs.file_exists = file_exists;

  tg3_error_code result =
      tinygltf3::parse_file(model, errors, path.c_str(), &options);

  for (uint32_t i = 0; i < errors.count(); i++) {
    const tg3_error_entry* entry = errors.entry(i);
    if (entry->severity == TG3_SEVERITY_ERROR) {
      spdlog::error("{}", entry->message);
    } else if (entry->severity == TG3_SEVERITY_WARNING) {
      spdlog::warn("{}", entry->message);
    }
  }

  if (result != TG3_OK || errors.has_error()) {
    return std::shared_ptr<cg::Scene>{};
  }

  if (model->scenes_count == 0) {
    spdlog::error("{} does not contain a scene", path);
    return std::shared_ptr<cg::Scene>{};
  }

  // The default scene is optional. Fall back to the first one.
  const int32_t scene_index = model->default_scene >= 0 ? model->default_scene : 0;
  const tg3_scene& gltf_scene = model->scenes[scene_index];

  std::shared_ptr<cg::Scene> scene =
      std::make_shared<cg::Scene>(to_string(gltf_scene.name));

  for (uint32_t i = 0; i < gltf_scene.nodes_count; i++) {
    const tg3_node& node = model->nodes[gltf_scene.nodes[i]];
    if (node.camera != -1) {
      auto camera = load_camera(node, *model.get());
      scene->add_camera(camera);
      continue;
    }

    if (node.mesh != -1) {
      auto object = load_object(node, *model.get());
      scene->add_object(object);
      continue;
    }
  }

  return scene;
}

std::shared_ptr<cg::Camera> GLTFLoader::load_camera(
    const tg3_node& node,
    const tg3_model& model) {
  math::Vec3f pos(node.translation[0], node.translation[1],
                  node.translation[2]);
  math::Vec3f lookAt(math::Vec3f(0, 0, 1));
  math::Vec3f up(0, 0, 1);

  cg::SensorData sensor;
  cg::LensData lens;

  return std::make_shared<cg::Camera>(pos, lookAt, up, sensor, lens);
}

std::shared_ptr<cg::Object> GLTFLoader::load_object(
    const tg3_node& node,
    const tg3_model& model) {
  const tg3_mesh& gltf_object = model.meshes[node.mesh];

  math::Mat4f transform;
  if (node.has_matrix != 0) {
    transform(0, 0) = node.matrix[0];
    transform(0, 1) = node.matrix[1];
    transform(0, 2) = node.matrix[2];
    transform(0, 3) = node.matrix[3];
    transform(1, 0) = node.matrix[4];
    transform(1, 1) = node.matrix[5];
    transform(1, 2) = node.matrix[6];
    transform(1, 3) = node.matrix[7];
    transform(2, 0) = node.matrix[8];
    transform(2, 1) = node.matrix[9];
    transform(2, 2) = node.matrix[10];
    transform(2, 3) = node.matrix[11];
    transform(3, 0) = node.matrix[12];
    transform(3, 1) = node.matrix[13];
    transform(3, 2) = node.matrix[14];
    transform(3, 3) = node.matrix[15];
  } else {
    // tinygltf 3 fills in the glTF defaults (identity) for absent properties.
    math::Mat4f translation = math::Mat4f::identity();
    translation(3, 0) = node.translation[0];
    translation(3, 1) = node.translation[1];
    translation(3, 2) = node.translation[2];

    // glTF stores (x, y, z, w); math::Quaternion takes (w, x, y, z).
    math::Quaternionf q(node.rotation[3], node.rotation[0], node.rotation[1],
                        node.rotation[2]);
    math::Mat4f rotation = q.toMat4();

    math::Mat4f scale = math::Mat4f::identity();
    scale(0, 0) = node.scale[0];
    scale(1, 1) = node.scale[1];
    scale(2, 2) = node.scale[2];

    transform = translation * rotation * scale;
  }

  std::shared_ptr<cg::Object> object = std::make_shared<cg::Object>();
  object->name = to_string(node.name);

  object->transform = transform;

  std::vector<std::shared_ptr<cg::Mesh>> meshes;

  for (uint32_t prim_index = 0; prim_index < gltf_object.primitives_count;
       prim_index++) {
    const tg3_primitive& prim = gltf_object.primitives[prim_index];
    std::vector<math::Vec3f> vertices;
    std::vector<math::Vec3f> normals;
    std::vector<math::Vec3<short>> faces;

    const int32_t position_accessor = find_attribute(prim, "POSITION");
    const int32_t normal_accessor = find_attribute(prim, "NORMAL");
    if (position_accessor < 0 || normal_accessor < 0 || prim.indices < 0) {
      spdlog::warn(
          "Skipping primitive without POSITION, NORMAL or indices in '{}'",
          to_string(node.name));
      continue;
    }

    vertices =
        load_from_buffer<float>(model.accessors[position_accessor], model);
    spdlog::info("loaded {} vertices", vertices.size());
    normals = load_from_buffer<float>(model.accessors[normal_accessor], model);
    spdlog::info("loaded {} normals", normals.size());
    faces = load_from_buffer<short>(model.accessors[prim.indices], model);
    spdlog::info("loaded {} faces", faces.size());

    std::shared_ptr mesh = std::make_shared<cg::Mesh>();
    mesh->vertices = vertices;
    mesh->normals = normals;
    mesh->faces = faces;
    if (prim.material != -1) {
      mesh->material = load_material(model.materials[prim.material]);
    } else {
      // default material
      mesh->material = std::make_shared<cg::PBRMaterial>();
      mesh->material->albedo = {.6f, .6f, .6f};
    }

    meshes.push_back(mesh);
  }
  object->meshes = meshes;

  return object;
}

template <typename T>
std::vector<math::Vec3<T>> GLTFLoader::load_from_buffer(
    const tg3_accessor& accessor,
    const tg3_model& model) {
  size_t numberOfElements = accessor.count * 3;
  size_t numberOfVectors = accessor.count;
  if (accessor.type == TG3_TYPE_SCALAR) {
    numberOfElements = accessor.count;
    numberOfVectors = accessor.count / 3;
  }
  std::vector<math::Vec3<T>> data;
  data.reserve(numberOfVectors);

  const tg3_buffer_view& buffer_view = model.buffer_views[accessor.buffer_view];

  const tg3_buffer& buffer = model.buffers[buffer_view.buffer];

  const uint8_t* raw_byte_buffer =
      buffer.data.data + accessor.byte_offset + buffer_view.byte_offset;

  const T* raw_element_buffer = reinterpret_cast<const T*>(raw_byte_buffer);

  std::span<const T> b = std::span(raw_element_buffer, numberOfElements);

  for (auto i = 0; i < numberOfVectors; i++) {
    math::Vec3<T> v(b[3 * i], b[3 * i + 1], b[3 * i + 2]);
    // spdlog::debug("{}", v);
    data.push_back(v);
  }
  return data;
}

std::shared_ptr<cg::PBRMaterial> GLTFLoader::load_material(
    const tg3_material& material) {
  auto result = std::make_shared<cg::PBRMaterial>();
  const tg3_pbr_metallic_roughness& pbr = material.pbr_metallic_roughness;
  result->albedo = {static_cast<float>(pbr.base_color_factor[0]),
                    static_cast<float>(pbr.base_color_factor[1]),
                    static_cast<float>(pbr.base_color_factor[2])};
  if (pbr.metallic_roughness_texture.index >= 0) {
    spdlog::warn("Metallic roughness textures not supported yet");
    result->roughness = 0.5;
    result->metallic = 0;

  } else {
    result->roughness = pbr.roughness_factor;
    result->metallic = pbr.metallic_factor;
  }

  result->emissive = {static_cast<float>(material.emissive_factor[0]),
                      static_cast<float>(material.emissive_factor[1]),
                      static_cast<float>(material.emissive_factor[2])};
  return result;
}
}  // namespace ow::io