#ifndef SECTION_SERVICE_H
#define SECTION_SERVICE_H

#include "ports.h"
#include <vector>
#include <map>
#include <tuple>
class SectionService : public SectionComputerPort {
public:

    // Compute polylines of section at a pick point with axis normal
    std::vector<std::vector<Vertex>> compute(
        const std::vector<Vertex>& vertices,
        const std::vector<Face>& faces,
        const Vertex& pickPoint,
        const std::string& axis) override;

private:
    struct Segment {
        Vertex a;
        Vertex b;
    };
    // Mesh-plane intersection
    std::vector<Segment> intersectMeshPlane(
        const std::vector<Vertex>& vertices,
        const std::vector<Face>& faces,
        const Vertex& planeOrigin,
        const Vertex& planeNormal);


    // Segment stitching

    std::vector<std::vector<Vertex>> stitchSegments(
        const std::vector<Segment>& segments);


    // Math helpers

    static float dot(const Vertex& a, const Vertex& b);
    static Vertex subtract(const Vertex& a, const Vertex& b);
    static Vertex add(const Vertex& a, const Vertex& b);
    static Vertex scale(const Vertex& v, float s);
    static float length(const Vertex& v);

    // Tolerant point comparison (Python EPS = 1e-5)
    static bool isClose(const Vertex& a, const Vertex& b, float eps = 1e-5f);
};

#endif // SECTION_SERVICE_H
