#include "ow/render/batchingStrategy.h"
#include "ow/math/mat4.h"
#include <vector>


namespace ow::render {
void NoBatchingStrategy::add_mesh(const cg::Mesh &mesh, math::Mat4f transform){
    m_meshes.emplace_back(mesh, transform);
}

std::vector<Batch> NoBatchingStrategy::get_batches(){
    std::vector<Batch> batches;
    
    for(const auto& [mesh, transform]: m_meshes){
        Batch b;
        b.mesh = mesh;
        b.modelMatrix = transform;
        batches.push_back(b);
    }
    return batches;
}
}