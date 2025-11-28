#include "csv_exporter.h"
#include <fstream>
#include <iomanip>
#include <iostream>

/**
 * @brief Exports section paths to a CSV file.
 *
 * This function writes all paths (each path is a polyline consisting of vertices)
 * into a CSV file with columns x, y, and z. Each path is separated by an empty line.
 * @param filePath  Output CSV file path.
 */
void CsvExporter::exportCsv(const std::vector<std::vector<Vertex>>& paths,
                            const std::string& filePath)
{
    // Attempt to open the output CSV file
    std::ofstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Failed to open CSV file: " << filePath << std::endl;
        return;
    }

    // Write floating-point values with fixed precision
    file << std::fixed << std::setprecision(6);

    // Write CSV header
    file << "x,y,z\n";

    // Iterate through each path
    for (size_t i = 0; i < paths.size(); ++i) {
        const auto& path = paths[i];

        // Write each vertex in the path
        for (const auto& point : path) {
            file << point[0] << "," << point[1] << "," << point[2] << "\n";
        }

        // Add an empty line between paths (but not after the last one)
        if (i + 1 < paths.size()) {
            file << "\n";
        }
    }

    file.close();
    std::cout << "[OK] CSV export completed: " << filePath << std::endl;
}
