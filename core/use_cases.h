#ifndef USE_CASES_H
#define USE_CASES_H

#include "ports.h"
#include <memory>

class LoadModelUseCase {
public:
    LoadModelUseCase(std::shared_ptr<ModelLoaderPort> loader,
                     std::shared_ptr<ViewerPort> viewer);

    std::shared_ptr<MeshData> operator()(const std::string& filePath);

private:
    std::shared_ptr<ModelLoaderPort> loader_;
    std::shared_ptr<ViewerPort> viewer_;
};


class PickPointUseCase {
public:
    explicit PickPointUseCase(std::shared_ptr<ViewerPort> viewer);

    void operator()(const Vertex* p3, const Vertex* normal = nullptr);

private:
    std::shared_ptr<ViewerPort> viewer_;
};

class ComputeSectionUseCase {
public:
    ComputeSectionUseCase(std::shared_ptr<SectionComputerPort> sectioner,
                          std::shared_ptr<ViewerPort> viewer);

    std::vector<std::vector<Vertex>> operator()(
        const std::vector<Vertex>& vertices,
        const std::vector<Face>& faces,
        const Vertex& pickPoint,
        const std::string& axis);

private:
    std::shared_ptr<SectionComputerPort> sectioner_;
    std::shared_ptr<ViewerPort> viewer_;
};

class ExportSectionUseCase {
public:
    explicit ExportSectionUseCase(std::shared_ptr<SectionExporterPort> exporter);

    void operator()(const std::vector<std::vector<Vertex>>& paths,
                    const std::string& filePath);

private:
    std::shared_ptr<SectionExporterPort> exporter_;
};

#endif // USE_CASES_H
