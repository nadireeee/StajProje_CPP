#ifndef CSV_EXPORTER_H
#define CSV_EXPORTER_H

#include "../core/ports.h"
#include <vector>
#include <string>

class CsvExporter : public SectionExporterPort {
public:
    void exportCsv(const std::vector<std::vector<Vertex>>& paths,
                   const std::string& filePath) override;
};

#endif // CSV_EXPORTER_H
