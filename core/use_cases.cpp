#include "use_cases.h"

/* Load Model */

LoadModelUseCase::LoadModelUseCase(
    std::shared_ptr<ModelLoaderPort> loader,
    std::shared_ptr<ViewerPort> viewer)
    : loader_(loader), viewer_(viewer) {}

std::shared_ptr<MeshData>
LoadModelUseCase::operator()(const std::string& filePath)
{
    auto meshData = loader_->load(filePath);
    if (meshData) {
        viewer_->showMesh(meshData->vertices, meshData->faces);
        viewer_->clearPickAndSections();
    }
    return meshData;
}

/* Pick Point */

PickPointUseCase::PickPointUseCase(std::shared_ptr<ViewerPort> viewer)
    : viewer_(viewer) {}

void PickPointUseCase::operator()(const Vertex* p3, const Vertex* normal)
{
    viewer_->showPick(p3, normal);
}

/* Compute Section */

ComputeSectionUseCase::ComputeSectionUseCase(
    std::shared_ptr<SectionComputerPort> sectioner,
    std::shared_ptr<ViewerPort> viewer)
    : sectioner_(sectioner), viewer_(viewer) {}

std::vector<std::vector<Vertex>>
ComputeSectionUseCase::operator()(
    const std::vector<Vertex>& vertices,
    const std::vector<Face>& faces,
    const Vertex& pickPoint,
    const std::string& axis)
{
    auto paths = sectioner_->compute(vertices, faces, pickPoint, axis);
    viewer_->showSections(paths);
    return paths;
}

/* Export CSV */

ExportSectionUseCase::ExportSectionUseCase(
    std::shared_ptr<SectionExporterPort> exporter)
    : exporter_(exporter) {}

void ExportSectionUseCase::operator()(
    const std::vector<std::vector<Vertex>>& paths,
    const std::string& filePath)
{
    exporter_->exportCsv(paths, filePath);
}
