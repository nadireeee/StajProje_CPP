#define _USE_MATH_DEFINES
#include <cmath>
#include <QVector3D>
#include <QMatrix4x4>

#include "opengl_viewer.h"
#include <QOpenGLContext>
#include <QPainter>
#include <QFont>
#include <GL/glu.h>
#include <algorithm>
#include <QPen>
#include <QMouseEvent>
#include <QWheelEvent>


/* ======================================================
   Constructor
====================================================== */
OpenGLViewer::OpenGLViewer(QWidget *parent)
    : QOpenGLWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);

    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setProfile(QSurfaceFormat::CompatibilityProfile);
    format.setVersion(2, 1);
    format.setDepthBufferSize(24);
    format.setSamples(4);
    setFormat(format);
}

void OpenGLViewer::initializeGL() {
    initializeOpenGLFunctions();

    glEnable(GL_MULTISAMPLE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // Yumuşak VERSUS arka plan rengi
    glClearColor(0.10f, 0.12f, 0.14f, 1.0f);

    glEnable(GL_LIGHTING);

    // --- Işık 0: yukarıdan gelen beyaz ışık ---
    glEnable(GL_LIGHT0);
    GLfloat amb0[] = {0.20f, 0.20f, 0.22f, 1.f};
    GLfloat dif0[] = {0.85f, 0.85f, 0.90f, 1.f};
    GLfloat pos0[] = {0.f, 5.f, 10.f, 1.f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb0);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, dif0);
    glLightfv(GL_LIGHT0, GL_POSITION, pos0);

    // --- Işık 1: sağ çaprazdan hafif mavi ışık ---
    glEnable(GL_LIGHT1);
    GLfloat amb1[] = {0.05f, 0.08f, 0.10f, 1.f};
    GLfloat dif1[] = {0.25f, 0.40f, 0.70f, 1.f};
    GLfloat pos1[] = {6.f, -3.f, 8.f, 1.f};
    glLightfv(GL_LIGHT1, GL_AMBIENT, amb1);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, dif1);
    glLightfv(GL_LIGHT1, GL_POSITION, pos1);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glShadeModel(GL_SMOOTH);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void OpenGLViewer::resizeGL(int w,int h){
    float dpr = devicePixelRatioF();
    glViewport(0,0,int(w*dpr),int(h*dpr));

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    float aspect = h > 0 ? float(w) / float(h) : 1.f;
    gluPerspective(45.0, aspect, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
}
void OpenGLViewer::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // -----------------------------------
    // CAMERA
    // -----------------------------------
    float cx = camTarget_[0] + camDistance_ * cosf(camPitch_) * sinf(camYaw_);
    float cy = camTarget_[1] + camDistance_ * sinf(camPitch_);
    float cz = camTarget_[2] + camDistance_ * cosf(camPitch_) * cosf(camYaw_);

    gluLookAt(
        cx, cy, cz,
        camTarget_[0], camTarget_[1], camTarget_[2],
        0, 1, 0
    );

    // Cache matrices for picking
    glGetDoublev(GL_MODELVIEW_MATRIX,  cachedModelView_.data());
    glGetDoublev(GL_PROJECTION_MATRIX, cachedProjection_.data());
    glGetIntegerv(GL_VIEWPORT,         cachedViewport_.data());

    // -----------------------------------
    // WORLD AXES
    // -----------------------------------
    drawAxes3D();

    // -----------------------------------
    // DRAW MODEL
    // -----------------------------------
    if (!vertices_.empty())
    {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);

        bool transparent = (meshAlpha_ < 0.999f);

        if (transparent)
        {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
        }
        else
        {
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);
        }

        glEnable(GL_LIGHTING);
        glColor4f(1, 1, 1, meshAlpha_);

        // triangles
        glBegin(GL_TRIANGLES);
        for (auto& f : faces_)
        {
            for (int k = 0; k < 3; k++)
            {
                unsigned idx = f[k];
                glNormal3fv(normals_[idx].data());
                glVertex3fv(vertices_[idx].data());
            }
        }
        glEnd();

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        // wireframe edges
        if (showEdges_)
        {
            glDisable(GL_LIGHTING);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

            glLineWidth(0.8f);
            glColor4f(0.25f, 0.25f, 0.3f, 0.55f);

            glBegin(GL_LINES);
            for (auto& f : faces_)
            {
                glVertex3fv(vertices_[f[0]].data());
                glVertex3fv(vertices_[f[1]].data());

                glVertex3fv(vertices_[f[1]].data());
                glVertex3fv(vertices_[f[2]].data());

                glVertex3fv(vertices_[f[2]].data());
                glVertex3fv(vertices_[f[0]].data());
            }
            glEnd();

            glDisable(GL_BLEND);
            glEnable(GL_LIGHTING);
        }
    }

    // -----------------------------------
    // SECTION LINES
    // -----------------------------------
    glDisable(GL_LIGHTING);

    for (auto& path : sectionPaths_)
    {
        if (path.size() < 2) continue;

        glLineWidth(3.f);
        glBegin(GL_LINE_STRIP);
        for (size_t i = 0; i < path.size(); i++)
        {
            float t = float(i) / (path.size() - 1);
            glColor3f(1.f, 0.9f - t * 0.35f, 0.f);
            glVertex3fv(path[i].data());
        }
        glEnd();
    }

    // -----------------------------------
    // PICKED POINT
    // -----------------------------------
    if (pickedPoint_)
    {
        glDisable(GL_LIGHTING);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1.f, 0.45f, 0.f, 0.4f);
        glPointSize(22);

        glBegin(GL_POINTS);
        glVertex3fv(pickedPoint_->data());
        glEnd();

        glColor3f(1.f, 0.9f, 0.2f);
        glPointSize(12);
        glBegin(GL_POINTS);
        glVertex3fv(pickedPoint_->data());
        glEnd();

        glEnable(GL_DEPTH_TEST);
    }

    // -----------------------------------
    // IMPORTANT: RESET GL STATE BEFORE PAINTER
    // -----------------------------------
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_LIGHTING);
    glLoadIdentity();          // 🔥 EN ÖNEMLİ SATIR (GL dönüşümü sıfırla)

    // -----------------------------------
    // 2D CORNER AXIS (painter)
    // -----------------------------------
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    drawCornerAxis2D(painter);

    glEnable(GL_DEPTH_TEST);
}

void OpenGLViewer::setViewX() {
    camYaw_   = 1.5707963f;   // +90 deg (Y ekseni sağ)
    camPitch_ = 0.0f;
    update();
}

void OpenGLViewer::setViewY() {
    camYaw_   = 0.0f;
    camPitch_ = -1.5707963f;  // -90 deg (üstten bakış)
    update();
}

void OpenGLViewer::setViewZ() {
    camYaw_   = 0.0f;
    camPitch_ = 0.0f;
    update();
}

void OpenGLViewer::mousePressEvent(QMouseEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier)
    {
        event->ignore();    // eventFilter’a akacak
        return;
    }

    lastMousePos_ = event->pos();
    event->accept();
}

void OpenGLViewer::mouseMoveEvent(QMouseEvent* e)
{
    if ((e->buttons() & Qt::LeftButton) &&
        !(e->modifiers() & Qt::ControlModifier))
    {
        float dx = e->x() - lastMousePos_.x();
        float dy = e->y() - lastMousePos_.y();

        camYaw_   += dx * 0.01f;
        camPitch_ += dy * 0.01f;

        camPitch_ = std::clamp(camPitch_, -1.5f, 1.5f);
    }

    lastMousePos_ = e->pos();
    update();
}

void OpenGLViewer::wheelEvent(QWheelEvent* e)
{
    float delta = e->angleDelta().y() / 120.0f;
    camDistance_ *= (1.0f - delta * 0.12f);

    if (camDistance_ < 0.01f)
        camDistance_ = 0.01f;

    update();
}

void OpenGLViewer::loadModelData(
    const std::vector<Vertex>& verts,
    const std::vector<Face>& faces)
{
    vertices_ = verts;
    faces_    = faces;

    normals_ = computeVertexNormals(vertices_, faces);

    // 1) bounding box
    Vertex minv = vertices_[0];
    Vertex maxv = vertices_[0];

    for (auto& v : vertices_) {
        for (int i = 0; i < 3; i++) {
            minv[i] = std::min(minv[i], v[i]);
            maxv[i] = std::max(maxv[i], v[i]);
        }
    }

    // 2) sadece görüntü için bounding radius hesapla
    boundingRadius_ = 0.f;
    for (auto& v : vertices_) {
        float d = std::sqrt(v[0]*v[0] + v[1]*v[1] + v[2]*v[2]);
        boundingRadius_ = std::max(boundingRadius_, d);
    }

    // 3) Kamera reset
    camTarget_  = {0.f, 0.f, 0.f};
    camYaw_     = 0.f;
    camPitch_   = 0.f;
    camDistance_ = boundingRadius_ * 2.5f;

    update();
}


void OpenGLViewer::setSectionPaths(const std::vector<std::vector<Vertex>>& paths)
{
    sectionPaths_ = paths;
    update();
}

void OpenGLViewer::setPickPoint(const Vertex* p, const Vertex* normal)
{
    if (p)  pickedPoint_  = std::make_unique<Vertex>(*p);
    else   pickedPoint_.reset();

    if (normal) pickedNormal_ = std::make_unique<Vertex>(*normal);
    else        pickedNormal_.reset();

    update();
}

void OpenGLViewer::clearPickAndSections()
{
    pickedPoint_.reset();
    pickedNormal_.reset();
    sectionPaths_.clear();
    update();
}

void OpenGLViewer::setMeshAlpha(float a)
{
    meshAlpha_ = std::max(0.f, std::min(1.f, a));
    update();
}
/* ======================================================
   PICKING RAY → TRIANGLE INTERSECT
====================================================== */
bool OpenGLViewer::rayTriangleIntersect(
    const Vertex& orig,
    const Vertex& dir,
    const Vertex& v0,
    const Vertex& v1,
    const Vertex& v2,
    Vertex& outHit)
{
    const float EPS = 1e-8f;

    Vertex e1 = subtract(v1, v0);
    Vertex e2 = subtract(v2, v0);

    Vertex h = {
        dir[1]*e2[2] - dir[2]*e2[1],
        dir[2]*e2[0] - dir[0]*e2[2],
        dir[0]*e2[1] - dir[1]*e2[0]
    };

    float a = dot(e1, h);
    if (fabs(a) < EPS) return false;

    float f = 1.f / a;

    Vertex s = subtract(orig, v0);
    float u = f * dot(s, h);
    if (u < 0.f || u > 1.f) return false;

    Vertex q = {
        s[1]*e1[2] - s[2]*e1[1],
        s[2]*e1[0] - s[0]*e1[2],
        s[0]*e1[1] - s[1]*e1[0]
    };

    float v = f * dot(dir, q);
    if (v < 0.f || (u + v) > 1.f) return false;

    float t = f * dot(e2, q);
    if (t > EPS)
    {
        outHit = {
            orig[0] + dir[0]*t,
            orig[1] + dir[1]*t,
            orig[2] + dir[2]*t
        };
        return true;
    }

    return false;
}

std::unique_ptr<Vertex> OpenGLViewer::pickPointFromQt(const QPoint& pos)
{
    makeCurrent();
    float mx = pos.x() * devicePixelRatioF();
    float my = (height() - pos.y()) * devicePixelRatioF();

    auto [rayOrig, rayDir] = computeRayFromWindowPixels(mx, my);

    float best = 1e9;
    Vertex bestHit;

    for (auto& f : faces_) {
        Vertex a = vertices_[f[0]];
        Vertex b = vertices_[f[1]];
        Vertex c = vertices_[f[2]];

        Vertex hit;
        if (rayTriangleIntersect(rayOrig, rayDir, a, b, c, hit)) {
            float d = length(subtract(hit, rayOrig));
            if (d < best) {
                best = d;
                bestHit = hit;
            }
        }
    }

    if (best < 1e9)
        return std::make_unique<Vertex>(bestHit);

    return nullptr;
}

/* ======================================================
   COMPUTE RAY (WINDOW → WORLD)
====================================================== */
std::pair<Vertex, Vertex> OpenGLViewer::computeRayFromWindowPixels(float mx, float my)
{
    GLdouble mv[16], pr[16];
    GLint vp[4];

    memcpy(mv,  cachedModelView_.data(),   sizeof(mv));
    memcpy(pr,  cachedProjection_.data(),  sizeof(pr));
    memcpy(vp,  cachedViewport_.data(),    sizeof(vp));

    GLdouble nx, ny, nz;
    GLdouble fx, fy, fz;

    gluUnProject(mx, my, 0.0, mv, pr, vp, &nx, &ny, &nz);
    gluUnProject(mx, my, 1.0, mv, pr, vp, &fx, &fy, &fz);

    Vertex orig{ float(nx), float(ny), float(nz) };
    Vertex dir { float(fx-nx), float(fy-ny), float(fz-nz) };
    dir = normalize(dir);

    return {orig, dir};
}

/* ======================================================
   NORMAL COMPUTATION
====================================================== */
std::vector<Vertex> OpenGLViewer::computeVertexNormals(
    const std::vector<Vertex>& verts,
    const std::vector<Face>& faces)
{
    std::vector<Vertex> normals(verts.size(), {0,0,0});

    for (auto& fc : faces)
    {
        Vertex v0 = verts[fc[0]];
        Vertex v1 = verts[fc[1]];
        Vertex v2 = verts[fc[2]];

        Vertex e1 = subtract(v1, v0);
        Vertex e2 = subtract(v2, v0);

        Vertex n = cross(e1, e2);

        normals[fc[0]][0] += n[0];
        normals[fc[0]][1] += n[1];
        normals[fc[0]][2] += n[2];

        normals[fc[1]][0] += n[0];
        normals[fc[1]][1] += n[1];
        normals[fc[1]][2] += n[2];

        normals[fc[2]][0] += n[0];
        normals[fc[2]][1] += n[1];
        normals[fc[2]][2] += n[2];
    }

    for (auto& n : normals)
        n = normalize(n);

    return normals;
}

/* ======================================================
   MATH HELPERS
====================================================== */
float OpenGLViewer::dot(const Vertex& a, const Vertex& b)
{
    return a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
}

Vertex OpenGLViewer::subtract(const Vertex& a, const Vertex& b)
{
    return { a[0]-b[0], a[1]-b[1], a[2]-b[2] };
}

Vertex OpenGLViewer::cross(const Vertex& a, const Vertex& b)
{
    return {
        a[1]*b[2] - a[2]*b[1],
        a[2]*b[0] - a[0]*b[2],
        a[0]*b[1] - a[1]*b[0]
    };
}

float OpenGLViewer::length(const Vertex& v)
{
    return std::sqrt(v[0]*v[0] + v[1]*v[1] + v[2]*v[2]);
}

Vertex OpenGLViewer::normalize(const Vertex& v)
{
    float L = length(v);
    if (L < 1e-6f) return v;
    return { v[0]/L, v[1]/L, v[2]/L };
}
void OpenGLViewer::drawCornerAxis2D(QPainter& p)
{
    p.save();

    // =============================
    // SABİT PANEL KONUMU
    // =============================
    int panelSize = 90;
    int margin = 12;

    QRectF box(
        margin,
        this->height() - panelSize - margin,
        panelSize,
        panelSize
    );

    // =============================
    // BACKGROUND: MODERN GLASS PANEL
    // =============================
    QLinearGradient bg(box.topLeft(), box.bottomRight());
    bg.setColorAt(0, QColor(30, 32, 35, 220));   // üst -> koyu gri
    bg.setColorAt(1, QColor(18, 19, 21, 200));   // alt -> daha koyu

    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(bg);
    p.setPen(QPen(QColor(255, 255, 255, 40), 1.2));   // ince beyaz çizgi
    p.drawRoundedRect(box, 12, 12);                   // yumuşak köşeler

    // =============================
    // CAMERA ROTATION MATRİSİ
    // =============================
    QMatrix4x4 rot;
    rot.rotate(-camYaw_   * 180.0f / M_PI, 0, 1, 0);
    rot.rotate(-camPitch_ * 180.0f / M_PI, 1, 0, 0);

    QVector3D ax = rot * QVector3D(1,0,0);
    QVector3D ay = rot * QVector3D(0,1,0);
    QVector3D az = rot * QVector3D(0,0,1);

    QPointF center(box.center());

    // =============================
    // AXIS ÇİZİM FONKSİYONU
    // =============================
    auto drawAxis = [&](QVector3D v, QColor c, QString label)
    {
        QPointF end(
            center.x() + v.x() * 28,
            center.y() - v.y() * 28
        );

        // ==== Glow Effect ====
        QRadialGradient glow(end, 14);
        glow.setColorAt(0.0, QColor(c.red(), c.green(), c.blue(), 170));
        glow.setColorAt(1.0, QColor(0,0,0,0));
        p.setBrush(glow);
        p.setPen(Qt::NoPen);
        p.drawEllipse(end, 6, 6);

        // ==== Gradient Line ====
        QLinearGradient lg(center, end);
        lg.setColorAt(0, QColor(c.red(), c.green(), c.blue(), 180));
        lg.setColorAt(1, QColor(c.red(), c.green(), c.blue(), 255));

        p.setPen(QPen(lg, 3));
        p.drawLine(center, end);

        // ==== Label (X, Y, Z) ====
        p.setPen(c);
        QFont f("Segoe UI", 10, QFont::Bold);
        p.setFont(f);
        p.drawText(end + QPointF(6, 6), label);
    };

    // =============================
    // AXES DRAW
    // =============================
    drawAxis(ax, QColor(255,70,70),   "X");   // kırmızı
    drawAxis(ay, QColor(60,220,130),  "Y");   // yeşil
    drawAxis(az, QColor(90,150,255),  "Z");   // mavi

    p.restore();
}

void OpenGLViewer::drawAxes3D()
{
    glDisable(GL_LIGHTING);
    glLineWidth(2.f);

    float L = boundingRadius_ * 1.3f;

    glBegin(GL_LINES);

    // X Axis
    glColor3f(1,0,0);
    glVertex3f(0,0,0);
    glVertex3f(L,0,0);

    // Y Axis
    glColor3f(0,1,0);
    glVertex3f(0,0,0);
    glVertex3f(0,L,0);

    // Z Axis
    glColor3f(0,0,1);
    glVertex3f(0,0,0);
    glVertex3f(0,0,L);

    glEnd();

    glEnable(GL_LIGHTING);
}
