#ifndef PORTS_H
#define PORTS_H

#include <vector>
#include <array>
#include <string>
#include <memory>

using Vertex = std::array<float, 3>;
using Face   = std::array<unsigned int, 3>;

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<Face> faces;
    Vertex center = {0.0f, 0.0f, 0.0f};
    float scale = 1.0f;
};

class ModelLoaderPort {
public:
    virtual ~ModelLoaderPort() = default;

    // Returns MeshData with normalized vertices and original center/scale
    virtual std::shared_ptr<MeshData> load(const std::string& filePath) = 0;
};

class ViewerPort {
public:
    virtual ~ViewerPort() = default;

    virtual void showMesh(const std::vector<Vertex>& vertices,
                          const std::vector<Face>& faces) = 0;

    virtual void clearPickAndSections() = 0;

    virtual void showPick(const Vertex* p3,
                          const Vertex* normal = nullptr) = 0;

    virtual void showSections(const std::vector<std::vector<Vertex>>& paths) = 0;

    virtual void setAlpha(float alpha) = 0;
};

class SectionComputerPort {
public:
    virtual ~SectionComputerPort() = default;

    virtual std::vector<std::vector<Vertex>> compute(
        const std::vector<Vertex>& vertices,
        const std::vector<Face>& faces,
        const Vertex& pickPoint,
        const std::string& axis
    ) = 0;
};

class SectionExporterPort {
public:
    virtual ~SectionExporterPort() = default;
    virtual void exportCsv(const std::vector<std::vector<Vertex>>& paths,
                           const std::string& filePath) = 0;
};

#endif // PORTS_H
