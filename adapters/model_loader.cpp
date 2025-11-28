#include "model_loader.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <iostream>
#include <algorithm>
#include <cmath>

std::shared_ptr<MeshData> ModelLoader::load(const std::string& filePath)
{
    Assimp::Importer importer;

    const aiScene* scene = importer.ReadFile(
        filePath,
        aiProcess_Triangulate |
        aiProcess_JoinIdenticalVertices |
        aiProcess_GenNormals
    );

    if (!scene || !scene->mRootNode || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE)) {
        std::cerr << "[ERROR] Assimp: " << importer.GetErrorString() << std::endl;
        return nullptr;
    }

    auto meshData = std::make_shared<MeshData>();

    for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
        aiMesh* mesh = scene->mMeshes[m];
        unsigned int offset = static_cast<unsigned int>(meshData->vertices.size());

        for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
            aiVector3D v = mesh->mVertices[i];
            meshData->vertices.push_back({v.x, v.y, v.z});
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; ++i) {
            aiFace f = mesh->mFaces[i];
            if (f.mNumIndices == 3) {
                meshData->faces.push_back({
                    offset + f.mIndices[0],
                    offset + f.mIndices[1],
                    offset + f.mIndices[2]
                });
            }
        }
    }

    if (meshData->vertices.empty()) {
        std::cerr << "[ERROR] Empty mesh" << std::endl;
        return nullptr;
    }

    normalizeAndCenter(*meshData);
    return meshData;
}

void ModelLoader::normalizeAndCenter(MeshData& meshData)
{
    if (meshData.vertices.empty())
        return;

    Vertex minV = meshData.vertices[0];
    Vertex maxV = meshData.vertices[0];

    for (const auto& v : meshData.vertices) {
        minV[0] = std::min(minV[0], v[0]);
        minV[1] = std::min(minV[1], v[1]);
        minV[2] = std::min(minV[2], v[2]);

        maxV[0] = std::max(maxV[0], v[0]);
        maxV[1] = std::max(maxV[1], v[1]);
        maxV[2] = std::max(maxV[2], v[2]);
    }

    meshData.center = {
        (minV[0] + maxV[0]) * 0.5f,
        (minV[1] + maxV[1]) * 0.5f,
        (minV[2] + maxV[2]) * 0.5f
    };

    float dx = maxV[0] - minV[0];
    float dy = maxV[1] - minV[1];
    float dz = maxV[2] - minV[2];

    meshData.scale = std::max({dx, dy, dz});
    float half = meshData.scale * 0.5f;

    for (auto& v : meshData.vertices) {
        v[0] = (v[0] - meshData.center[0]) / half;
        v[1] = (v[1] - meshData.center[1]) / half;
        v[2] = (v[2] - meshData.center[2]) / half;
    }
}
