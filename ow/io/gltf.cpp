#include "ow/cg/mesh.h"


#include "ow/cg/pbr_material.h"
#include "ow/math/mat4.h"
#include "ow/math/quaternion.h"
#include "tinygltf_pch.h"

#include "gltf.h"
#include "ow/cg/camera.h"
#include "ow/cg/object.h"
#include "ow/cg/scene.h"
#include "ow/math/vec3.h"
#include <cstdint>
#include <memory>
#include <spdlog/spdlog.h>



namespace ow::io {

std::shared_ptr<cg::Scene> GLTFLoader::load(const std::string& path){

    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err;
    std::string warn;

    

    bool loaded;
    if(path.ends_with(".gltf")) {
        loaded = loader.LoadASCIIFromFile(&model, &err, &warn, path);
    } else if(path.ends_with(".glb")) {
        loaded = loader.LoadBinaryFromFile(&model, &err, &warn, path); // for binary glTF(.glb)
    } else {
        return {};
    }

    if(!loaded) {
        spdlog::error("{}", err);
        return std::shared_ptr<cg::Scene>{};
    }


    auto gltf_scene = model.scenes[model.defaultScene];

    std::shared_ptr<cg::Scene> scene = std::make_shared<cg::Scene>(gltf_scene.name);


    for(int node_id: gltf_scene.nodes){
        auto node = model.nodes[node_id];
        if(node.camera != -1){
            auto camera = load_camera(node, model);
            scene->add_camera(camera);
            continue;
        }

        if(node.mesh != -1){
            auto object = load_object(node, model);
            scene->add_object(object);
            continue;
        }
    }

    return scene;
}

std::shared_ptr<cg::Camera> GLTFLoader::load_camera(const tinygltf::Node &node, const tinygltf::Model& model){
    auto gltf_cam = model.cameras[node.camera];

    math::Vec3f pos(node.translation[0], node.translation[1], node.translation[2]);
    math::Vec3f lookAt(math::Vec3f(0,0,1));
    math::Vec3f up(0,0,1);

    cg::SensorData sensor;
    cg::LensData lens;

    return std::make_shared<cg::Camera>(pos, lookAt, up, sensor, lens);
}

std::shared_ptr<cg::Object> GLTFLoader::load_object(const tinygltf::Node &node, const tinygltf::Model& model){
    auto gltf_object = model.meshes[node.mesh];


    math::Mat4f transform;
    if(!node.matrix.empty()){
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
    }else{
        math::Mat4f translation = math::Mat4f::identity();
        if(!node.translation.empty()){
            translation(3, 0) = node.translation[0];
            translation(3, 1) = node.translation[1];
            translation(3, 2) = node.translation[2];
        }

        math::Mat4f rotation = math::Mat4f::identity();
        if(!node.rotation.empty()){
            math::Quaternionf q(node.rotation[0], node.rotation[1], node.rotation[2], node.rotation[3]);
            rotation = q.toMat4();
        }

        math::Mat4f scale = math::Mat4f::identity();
        if(!node.scale.empty()){
            scale(0, 0) = node.scale[0];
            scale(1, 1) = node.scale[1];
            scale(2, 2) = node.scale[2];
        }
        transform = translation * rotation * scale;
    }

    math::Vec3f pos(0,0,0);
    if(!node.translation.empty()){
        pos = math::Vec3f(node.translation[0], node.translation[1], node.translation[2]);
    }

    std::shared_ptr<cg::Object> object = std::make_shared<cg::Object>();
    object->name = node.name;

    object->transform = transform;

    std::vector<std::shared_ptr<cg::Mesh>> meshes;

    for(auto prim: gltf_object.primitives){

        std::vector<math::Vec3f> vertices;
        std::vector<math::Vec3f> normals;
        std::vector<math::Vec3<short>> faces;

        vertices = load_from_buffer<float>(model.accessors[prim.attributes["POSITION"]], model);
        spdlog::info("loaded {} vertices", vertices.size());
        normals = load_from_buffer<float>(model.accessors[prim.attributes["NORMAL"]], model);
        spdlog::info("loaded {} normals", normals.size());
        faces = load_from_buffer<short>(model.accessors[prim.indices], model);
        spdlog::info("loaded {} faces", faces.size());

        std::shared_ptr mesh = std::make_shared<cg::Mesh>();
        mesh->vertices = vertices;
        mesh->normals = normals;
        mesh->faces = faces;
        if(prim.material != -1)
        {
            mesh->material = load_material(model.materials[prim.material]);
        }else{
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
std::vector<math::Vec3<T>> GLTFLoader::load_from_buffer(const tinygltf::Accessor& accessor, const tinygltf::Model &model){
    size_t numberOfElements = accessor.count * 3;
    size_t numberOfVectors = accessor.count;
    if(accessor.type == TINYGLTF_TYPE_SCALAR){
        numberOfElements = accessor.count;
        numberOfVectors = accessor.count / 3;
    }
    std::vector<math::Vec3<T>> data;
    data.reserve(numberOfVectors);

    auto buffer_view = model.bufferViews[accessor.bufferView]; 

    auto buffer = model.buffers[buffer_view.buffer];

    uint8_t* raw_byte_buffer = reinterpret_cast<uint8_t*>(buffer.data.data()) + accessor.byteOffset + buffer_view.byteOffset;

    T* raw_element_buffer = reinterpret_cast<T*>(raw_byte_buffer);

    std::span<T> b = std::span(raw_element_buffer, numberOfElements);
    
    for(auto i = 0; i < numberOfVectors; i++){
        math::Vec3<T> v(b[3*i], b[3*i+1], b[3*i+2]);
        // spdlog::debug("{}", v);
        data.push_back(v);
    }
    return data;

}

std::shared_ptr<cg::PBRMaterial> GLTFLoader::load_material(const tinygltf::Material& material){
    auto result = std::make_shared<cg::PBRMaterial>();
    if(material.pbrMetallicRoughness.baseColorFactor.size() == 4){
        auto albedo = material.pbrMetallicRoughness.baseColorFactor;
        result->albedo = {static_cast<float>(albedo[0]), static_cast<float>(albedo[1]), static_cast<float>(albedo[2])};
    }
    if(material.pbrMetallicRoughness.metallicRoughnessTexture.index >= 0){
        spdlog::warn("Metallic roughness textures not supported yet");
        result->roughness = 0.5;
        result->metallic = 0;

    }else{
        result->roughness = material.pbrMetallicRoughness.roughnessFactor;
        result->metallic = material.pbrMetallicRoughness.metallicFactor;
    }

    if(material.emissiveFactor.size() == 3){
        auto emission = material.emissiveFactor;
        result->emissive = {static_cast<float>(emission[0]), static_cast<float>(emission[1]), static_cast<float>(emission[2])};
    }
    return result;
}
}