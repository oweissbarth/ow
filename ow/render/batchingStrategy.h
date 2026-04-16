#pragma once

#include "ow/cg/mesh.h"
#include "ow/render/batch.h"


namespace ow::render{

class BatchingStrategy{
    public:
        virtual void add_mesh(const cg::Mesh& mesh, math::Mat4f transform) = 0;
        virtual std::vector<Batch> get_batches() = 0;
};

class NoBatchingStrategy: public BatchingStrategy{
    public:
        virtual void add_mesh(const cg::Mesh& mesh, math::Mat4f transform) override;
        virtual std::vector<Batch> get_batches() override;
    private:
        std::vector<std::pair<cg::Mesh, math::Mat4f>> m_meshes;
};

}