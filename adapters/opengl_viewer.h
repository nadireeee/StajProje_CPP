#ifndef OPENGL_VIEWER_H
#define OPENGL_VIEWER_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <array>
#include <vector>
#include <memory>

using Vertex = std::array<float,3>;
using Face   = std::array<unsigned int,3>;

class OpenGLViewer : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT
public:
    explicit OpenGLViewer(QWidget* parent=nullptr);

    void loadModelData(const std::vector<std::array<float,3>>& verts,
                       const std::vector<std::array<unsigned int,3>>& faces);

    void setSectionPaths(const std::vector<std::vector<Vertex>>& paths);
    void setPickPoint(const Vertex* p, const Vertex* normal);
    void clearPickAndSections();

    void setMeshAlpha(float a);

    std::unique_ptr<Vertex> pickPointFromQt(const QPoint&);

    const std::vector<Vertex>& getVertices() const { return vertices_; }
    const std::vector<Face>&   getFaces()    const { return faces_; }
    const std::vector<std::vector<Vertex>>& getSectionPaths() const { return sectionPaths_; }

public slots:
    void setViewX();
    void setViewY();
    void setViewZ();

protected:
    void initializeGL() override;
    void resizeGL(int w,int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;

private:
    // ===================== Camera =====================
    float camYaw_      = 0.0f;
    float camPitch_    = 0.0f;
    float camDistance_ = 4.0f;
    Vertex camTarget_  = {0,0,0};

    QPoint lastMousePos_;   // ← TEK GEREKEN BU!

    // ===================== Model ======================
    std::vector<Vertex> vertices_;
    std::vector<Face>   faces_;
    std::vector<Vertex> normals_;

    float boundingRadius_ = 1.0f;
    float meshAlpha_      = 1.0f;
    bool  showEdges_      = true;

    // ===================== Picking ====================
    std::array<GLdouble,16> cachedModelView_;
    std::array<GLdouble,16> cachedProjection_;
    std::array<GLint,4>     cachedViewport_;

    std::unique_ptr<Vertex> pickedPoint_;
    std::unique_ptr<Vertex> pickedNormal_;
    std::vector<std::vector<Vertex>> sectionPaths_;

private:
    void drawAxes3D();
    void drawCornerAxis2D(QPainter&);

    static float  dot(const Vertex&, const Vertex&);
    static Vertex subtract(const Vertex&, const Vertex&);
    static Vertex cross(const Vertex&, const Vertex&);
    static float  length(const Vertex&);
    static Vertex normalize(const Vertex&);

    std::vector<Vertex> computeVertexNormals(
        const std::vector<Vertex>&,
        const std::vector<Face>&);

    std::pair<Vertex,Vertex> computeRayFromWindowPixels(float mx,float my);

    bool rayTriangleIntersect(
        const Vertex& orig,
        const Vertex& dir,
        const Vertex& v0,
        const Vertex& v1,
        const Vertex& v2,
        Vertex& outHit);
};

#endif
