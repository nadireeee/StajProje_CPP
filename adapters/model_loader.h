#ifndef MODEL_LOADER_H
#define MODEL_LOADER_H

#include "../core/ports.h"
#include <string>
#include <memory>

class ModelLoader : public ModelLoaderPort {
public:
    std::shared_ptr<MeshData> load(const std::string& filePath) override;

private:
    static void normalizeAndCenter(MeshData& meshData);
};

#endif // MODEL_LOADER_H
