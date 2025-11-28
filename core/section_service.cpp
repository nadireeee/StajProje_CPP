#include "section_service.h"
#include <cmath>
#include <algorithm>
#include <unordered_map>
#include <map>
#include <set>

static const float EPS = 1e-5f;

/* Vector Operations */

float SectionService::dot(const Vertex& a, const Vertex& b) {
    return a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
}

Vertex SectionService::subtract(const Vertex& a, const Vertex& b) {
    return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

Vertex SectionService::add(const Vertex& a, const Vertex& b) {
    return {a[0] + b[0], a[1] + b[1], a[2] + b[2]};
}

Vertex SectionService::scale(const Vertex& v, float s) {
    return {v[0] * s, v[1] * s, v[2] * s};
}

float SectionService::length(const Vertex& v) {
    return std::sqrt(v[0]*v[0] + v[1]*v[1] + v[2]*v[2]);
}

bool SectionService::isClose(const Vertex& a, const Vertex& b, float eps) {
    return length(subtract(a, b)) < eps;
}

/* Main API */

std::vector<std::vector<Vertex>> SectionService::compute(
    const std::vector<Vertex>& vertices,
    const std::vector<Face>& faces,
    const Vertex& pickPoint,
    const std::string& axis)
{
    Vertex normal{0, 0, 0};
    if (axis == "x") normal = {1, 0, 0};
    if (axis == "y") normal = {0, 1, 0};
    if (axis == "z") normal = {0, 0, 1};

    auto segments = intersectMeshPlane(vertices, faces, pickPoint, normal);
    return stitchSegments(segments);
}

/* Mesh–Plane Intersection */

std::vector<SectionService::Segment>
SectionService::intersectMeshPlane(
    const std::vector<Vertex>& vertices,
    const std::vector<Face>& faces,
    const Vertex& planeOrigin,
    const Vertex& planeNormal)
{
    std::vector<Segment> segments;

    for (const auto& f : faces)
    {
        Vertex v0 = vertices[f[0]];
        Vertex v1 = vertices[f[1]];
        Vertex v2 = vertices[f[2]];

        float d0 = dot(subtract(v0, planeOrigin), planeNormal);
        float d1 = dot(subtract(v1, planeOrigin), planeNormal);
        float d2 = dot(subtract(v2, planeOrigin), planeNormal);

        std::vector<Vertex> pts;

        auto interp = [&](const Vertex& a, const Vertex& b, float da, float db) {
            float t = da / (da - db);
            return add(a, scale(subtract(b, a), t));
        };

        if (std::abs(d0) < EPS) pts.push_back(v0);
        if (std::abs(d1) < EPS) pts.push_back(v1);
        if (std::abs(d2) < EPS) pts.push_back(v2);

        if ((d0 > 0 && d1 < 0) || (d0 < 0 && d1 > 0))
            pts.push_back(interp(v0, v1, d0, d1));

        if ((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0))
            pts.push_back(interp(v1, v2, d1, d2));

        if ((d2 > 0 && d0 < 0) || (d2 < 0 && d0 > 0))
            pts.push_back(interp(v2, v0, d2, d0));

        if (pts.size() == 2)
            segments.push_back({pts[0], pts[1]});
    }

    return segments;
}

/* Segment Stitching */

std::vector<std::vector<Vertex>>
SectionService::stitchSegments(const std::vector<Segment>& segs)
{
    if (segs.empty())
        return {};

    auto quant = [&](const Vertex& v) {
        long long x = llround(v[0] / EPS);
        long long y = llround(v[1] / EPS);
        long long z = llround(v[2] / EPS);
        return std::tuple<long long, long long, long long>(x, y, z);
    };

    std::map<std::tuple<long long,long long,long long>, std::vector<size_t>> adj;

    for (size_t i = 0; i < segs.size(); i++) {
        adj[quant(segs[i].a)].push_back(i);
        adj[quant(segs[i].b)].push_back(i);
    }

    std::set<size_t> unused;
    for (size_t i = 0; i < segs.size(); i++)
        unused.insert(i);

    std::vector<std::vector<Vertex>> out;

    while (!unused.empty())
    {
        size_t si = *unused.begin();
        unused.erase(si);

        std::vector<Vertex> path{ segs[si].a, segs[si].b };

        Vertex cur = segs[si].b;
        while (true)
        {
            auto it = adj.find(quant(cur));
            if (it == adj.end()) break;

            size_t next = SIZE_MAX;
            for (auto idx : it->second)
                if (unused.count(idx)) { next = idx; break; }

            if (next == SIZE_MAX) break;

            unused.erase(next);
            const auto& seg = segs[next];

            Vertex other = isClose(seg.a, cur, EPS) ? seg.b : seg.a;
            if (!isClose(other, path.back(), EPS))
                path.push_back(other);

            cur = other;
        }

        cur = segs[si].a;
        while (true)
        {
            auto it = adj.find(quant(cur));
            if (it == adj.end()) break;

            size_t next = SIZE_MAX;
            for (auto idx : it->second)
                if (unused.count(idx)) { next = idx; break; }

            if (next == SIZE_MAX) break;

            unused.erase(next);
            const auto& seg = segs[next];

            Vertex other = isClose(seg.a, cur, EPS) ? seg.b : seg.a;
            if (!isClose(other, path.front(), EPS))
                path.insert(path.begin(), other);

            cur = other;
        }

        if (path.size() >= 2)
            out.push_back(path);
    }

    return out;
}
