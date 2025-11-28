#include "main_window.h"
#include "../adapters/model_loader.h"
#include "../adapters/csv_exporter.h"
#include "../core/section_service.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QLocale>
#include <QMouseEvent>
#include <QToolButton>
#include <QDebug>

class QtViewerAdapter : public ViewerPort {
public:
    explicit QtViewerAdapter(OpenGLViewer* viewer) : viewer_(viewer) {}

    void showMesh(const std::vector<Vertex>& v,
                  const std::vector<Face>& f) override {
        viewer_->loadModelData(v, f);
    }

    void clearPickAndSections() override {
        viewer_->clearPickAndSections();
    }

    void showPick(const Vertex* p3, const Vertex* normal) override {
        viewer_->setPickPoint(p3, normal);
    }

    void showSections(const std::vector<std::vector<Vertex>>& paths) override {
        viewer_->setSectionPaths(paths);
    }

    void setAlpha(float alpha) override {
        viewer_->setMeshAlpha(alpha);
    }

private:
    OpenGLViewer* viewer_;
};

MainWindow::LooseDoubleSpinBox::LooseDoubleSpinBox(QWidget* parent)
    : QDoubleSpinBox(parent)
{
    setKeyboardTracking(false);
    setLocale(QLocale::c());
}

QValidator::State MainWindow::LooseDoubleSpinBox::validate(QString& t, int& p) const {
    if (t.isEmpty() || t == "-" || t == "+" || t == "." || t == "-." || t == "+.")
        return QValidator::Intermediate;
    return QDoubleSpinBox::validate(t, p);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("3D Model Viewer - C++");
    setGeometry(200, 150, 1300, 800);

    setStyleSheet(R"(
QPushButton, QToolButton, QLabel, QComboBox, QDoubleSpinBox {
    font-weight: bold;
    font-size: 13px;
}
QPushButton {
    background: #FFFFFF;
    border: 1px solid #C5C7CC;
    border-radius: 6px;
    padding: 6px 14px;
}
QPushButton:hover {
    background: #E9F2FF;
    border-color: #7AB4FF;
}
QPushButton:pressed {
    background: #CFE3FF;
    border-color: #5A9AF5;
}
QToolButton {
    background: #FFFFFF;
    border: 1px solid #C7C9CD;
    border-radius: 6px;
    padding: 6px;
    min-width: 40px;
    min-height: 40px;
}
QToolButton:hover {
    background: #E6F0FF;
    border-color: #74A9FF;
}
QToolButton:pressed {
    background: #C9DDFF;
    border-color: #5C96F2;
}
QComboBox {
    background: #FFFFFF;
    border: 1px solid #CACCCE;
    border-radius: 6px;
    padding: 4px 8px;
}
QDoubleSpinBox {
    background: #FFFFFF;
    border: 1px solid #CACCCE;
    border-radius: 6px;
    padding: 2px 6px;
}
QSlider::groove:horizontal {
    background: #D1D3D6;
    height: 6px;
    border-radius: 3px;
}
QSlider::handle:horizontal {
    background: #5FA0FF;
    width: 18px;
    border-radius: 9px;
    margin: -5px 0;
}
)");

    viewer_ = new OpenGLViewer(this);
    viewer_->installEventFilter(this);

    loaderPort_   = std::make_shared<ModelLoader>();
    viewerPort_   = std::make_shared<QtViewerAdapter>(viewer_);
    sectionPort_  = std::make_shared<SectionService>();
    exporterPort_ = std::make_shared<CsvExporter>();

    ucLoad_    = std::make_unique<LoadModelUseCase>(loaderPort_, viewerPort_);
    ucPick_    = std::make_unique<PickPointUseCase>(viewerPort_);
    ucSection_ = std::make_unique<ComputeSectionUseCase>(sectionPort_, viewerPort_);
    ucExport_  = std::make_unique<ExportSectionUseCase>(exporterPort_);

    setupUI();
    connectSignals();
}

void MainWindow::setupUI()
{
    loadButton_         = new QPushButton("Load 3D Model");
    sliceButton_        = new QPushButton("Take Section");
    exportButton_       = new QPushButton("Export CSV");
    applyPointButton_   = new QPushButton("Apply Point");

    axisCombo_ = new QComboBox();
    axisCombo_->addItems({"x", "y", "z"});

    alphaSpinBox_ = new LooseDoubleSpinBox();
    alphaSpinBox_->setRange(0.0, 1.0);
    alphaSpinBox_->setValue(0.45);

    alphaSlider_ = new QSlider(Qt::Horizontal);
    alphaSlider_->setRange(0, 100);
    alphaSlider_->setValue(45);

    spaceCombo_ = new QComboBox();
    refreshSpaceCombo();

    QLabel* alphaLabel  = new QLabel("Transparency:");
    QLabel* spaceLabel  = new QLabel("Space:");
    QLabel* manualLabel = new QLabel("Point (x y z):");

    xSpinBox_ = new LooseDoubleSpinBox();
    ySpinBox_ = new LooseDoubleSpinBox();
    zSpinBox_ = new LooseDoubleSpinBox();

    for (auto* sb : {xSpinBox_, ySpinBox_, zSpinBox_}) {
        sb->setRange(-9999999, 9999999);
        sb->setDecimals(6);
        sb->setSingleStep(0.01);
    }

    btnX = new QToolButton();
    btnX->setIcon(QIcon(":/icons/view_x.png"));
    btnX->setIconSize(QSize(32, 32));
    btnX->setFixedSize(42, 42);

    btnY = new QToolButton();
    btnY->setIcon(QIcon(":/icons/view_y.png"));
    btnY->setIconSize(QSize(32, 32));
    btnY->setFixedSize(42, 42);

    btnZ = new QToolButton();
    btnZ->setIcon(QIcon(":/icons/view_z.png"));
    btnZ->setIconSize(QSize(32, 32));
    btnZ->setFixedSize(42, 42);

    camToolbar = new QHBoxLayout();
    camToolbar->addWidget(btnX);
    camToolbar->addWidget(btnY);
    camToolbar->addWidget(btnZ);

    QHBoxLayout* top = new QHBoxLayout();
    top->addWidget(loadButton_);
    top->addWidget(axisCombo_);
    top->addWidget(sliceButton_);
    top->addWidget(exportButton_);
    top->addLayout(camToolbar);

    top->addWidget(alphaLabel);
    top->addWidget(alphaSpinBox_);
    top->addWidget(alphaSlider_);

    top->addWidget(spaceLabel);
    top->addWidget(spaceCombo_);

    top->addWidget(manualLabel);
    top->addWidget(xSpinBox_);
    top->addWidget(ySpinBox_);
    top->addWidget(zSpinBox_);
    top->addWidget(applyPointButton_);

    top->addStretch();

    QWidget* toolbarWidget = new QWidget();
    toolbarWidget->setLayout(top);
    toolbarWidget->setFixedHeight(70);

    QVBoxLayout* main = new QVBoxLayout();
    main->addWidget(toolbarWidget);
    main->addWidget(viewer_);

    QWidget* central = new QWidget();
    central->setLayout(main);
    setCentralWidget(central);

    axisCombo_->setEnabled(false);
    sliceButton_->setEnabled(false);
    exportButton_->setEnabled(false);
    applyPointButton_->setEnabled(false);
    spaceCombo_->setEnabled(false);

    xSpinBox_->setEnabled(false);
    ySpinBox_->setEnabled(false);
    zSpinBox_->setEnabled(false);
}

void MainWindow::connectSignals()
{
    connect(loadButton_,  &QPushButton::clicked,
            this, &MainWindow::onLoadModel);

    connect(sliceButton_, &QPushButton::clicked,
            this, &MainWindow::onComputeSection);

    connect(exportButton_, &QPushButton::clicked,
            this, &MainWindow::onExportSection);

    connect(axisCombo_,  &QComboBox::currentTextChanged,
            this, &MainWindow::onAxisChanged);

    connect(spaceCombo_, &QComboBox::currentTextChanged,
            this, &MainWindow::onSpaceChanged);

    connect(alphaSpinBox_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onAlphaSpinChanged);

    connect(alphaSlider_, &QSlider::valueChanged,
            this, &MainWindow::onAlphaSliderChanged);

    connect(applyPointButton_, &QPushButton::clicked,
            this, &MainWindow::onApplyManualPoint);

    connect(btnX, &QToolButton::clicked, viewer_, &OpenGLViewer::setViewX);
    connect(btnY, &QToolButton::clicked, viewer_, &OpenGLViewer::setViewY);
    connect(btnZ, &QToolButton::clicked, viewer_, &OpenGLViewer::setViewZ);
}

void MainWindow::onLoadModel()
{
    viewer_->clearPickAndSections();
    pickedPoint_.reset();
    currentMeshData_.reset();

    alphaSpinBox_->blockSignals(true);
    alphaSlider_->blockSignals(true);
    alphaSpinBox_->setValue(0.45);
    alphaSlider_->setValue(45);
    viewerPort_->setAlpha(0.45f);
    alphaSpinBox_->blockSignals(false);
    alphaSlider_->blockSignals(false);

    axisCombo_->blockSignals(true);
    axisCombo_->setCurrentText("x");
    currentAxis_ = "x";
    axisCombo_->blockSignals(false);

    coordMode_ = "Normalize";
    refreshSpaceCombo();

    xSpinBox_->setValue(0.0);
    ySpinBox_->setValue(0.0);
    zSpinBox_->setValue(0.0);

    axisCombo_->setEnabled(false);
    sliceButton_->setEnabled(false);
    exportButton_->setEnabled(false);
    applyPointButton_->setEnabled(false);
    spaceCombo_->setEnabled(false);
    xSpinBox_->setEnabled(false);
    ySpinBox_->setEnabled(false);
    zSpinBox_->setEnabled(false);

    QString fp = QFileDialog::getOpenFileName(
        this, "Select 3D Model", "", "3D Models (*.stl *.obj)");

    if (fp.isEmpty())
        return;

    loadButton_->setEnabled(false);

    try {
        auto mesh = (*ucLoad_)(fp.toStdString());
        if (!mesh) {
            QMessageBox::critical(this, "Error", "Failed to load model.");
            loadButton_->setEnabled(true);
            return;
        }

        currentMeshData_ = mesh;

        refreshSpaceCombo();
        setSpinRangesFromMesh(mesh->vertices);

        axisCombo_->setEnabled(true);
        sliceButton_->setEnabled(true);
        applyPointButton_->setEnabled(true);
        spaceCombo_->setEnabled(true);
        xSpinBox_->setEnabled(true);
        ySpinBox_->setEnabled(true);
        zSpinBox_->setEnabled(true);
    }
    catch (std::exception& e) {
        QMessageBox::critical(this, "Exception", e.what());
    }

    loadButton_->setEnabled(true);
}

void MainWindow::onSpaceChanged(const QString& s)
{
    coordMode_ = s.toStdString();

    if (!pickedPoint_)
        return;

    Vertex disp = (coordMode_ == "Original")
        ? toOriginal(*pickedPoint_)
        : *pickedPoint_;

    xSpinBox_->setValue(disp[0]);
    ySpinBox_->setValue(disp[1]);
    zSpinBox_->setValue(disp[2]);
}

void MainWindow::onApplyManualPoint()
{
    Vertex p = {
        (float)xSpinBox_->value(),
        (float)ySpinBox_->value(),
        (float)zSpinBox_->value()
    };

    Vertex normalized =
        (coordMode_ == "Original") ? toNormalized(p) : p;

    pickedPoint_ = std::make_unique<Vertex>(normalized);
    (*ucPick_)(pickedPoint_.get(), nullptr);
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event)
{
    if (!currentMeshData_)
        return QMainWindow::eventFilter(obj, event);

    if (obj == viewer_ && event->type() == QEvent::MouseButtonPress) {
        QMouseEvent* me = static_cast<QMouseEvent*>(event);

        if (me->modifiers() & Qt::ControlModifier) {
            auto hit = viewer_->pickPointFromQt(me->pos());

            if (hit) {
                viewer_->setPickPoint(hit.get(), nullptr);
                pickedPoint_ = std::make_unique<Vertex>(*hit);

                Vertex disp = (coordMode_ == "Original")
                    ? toOriginal(*hit)
                    : *hit;

                xSpinBox_->setValue(disp[0]);
                ySpinBox_->setValue(disp[1]);
                zSpinBox_->setValue(disp[2]);
            }
            else {
                viewer_->setPickPoint(nullptr, nullptr);
                pickedPoint_.reset();
            }
            return true;
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::onComputeSection()
{
    if (!pickedPoint_) {
        QMessageBox::warning(this, "Warning", "Pick a point first.");
        return;
    }

    sliceButton_->setEnabled(false);

    Vertex pt = *pickedPoint_;
    if (coordMode_ == "Original")
        pt = toNormalized(pt);

    auto paths = (*ucSection_)(
        viewer_->getVertices(),
        viewer_->getFaces(),
        pt,
        currentAxis_
    );

    sliceButton_->setEnabled(true);

    if (paths.empty()) {
        QMessageBox::warning(this, "No Section",
                             "The selected point does not intersect the model.");
        return;
    }

    viewer_->setSectionPaths(paths);
    exportButton_->setEnabled(true);
}

void MainWindow::onExportSection()
{
    auto paths = viewer_->getSectionPaths();
    if (paths.empty()) {
        QMessageBox::information(this, "Info", "No section to export.");
        return;
    }

    QString fp = QFileDialog::getSaveFileName(
        this, "Save CSV", "", "CSV (*.csv)");

    if (fp.isEmpty())
        return;
    if (!fp.endsWith(".csv"))
        fp += ".csv";

    if (coordMode_ == "Original") {
        std::vector<std::vector<Vertex>> originalPaths = paths;
        for (auto& path : originalPaths)
            for (auto& v : path)
                v = toOriginal(v);

        (*ucExport_)(originalPaths, fp.toStdString());
    }
    else {
        (*ucExport_)(paths, fp.toStdString());
    }

    QMessageBox::information(this, "Success", "Export completed.");
}

Vertex MainWindow::toOriginal(const Vertex& n) const
{
    return {
        currentMeshData_->center[0] + n[0] * currentMeshData_->scale,
        currentMeshData_->center[1] + n[1] * currentMeshData_->scale,
        currentMeshData_->center[2] + n[2] * currentMeshData_->scale
    };
}

Vertex MainWindow::toNormalized(const Vertex& o) const
{
    return {
        (o[0] - currentMeshData_->center[0]) / currentMeshData_->scale,
        (o[1] - currentMeshData_->center[1]) / currentMeshData_->scale,
        (o[2] - currentMeshData_->center[2]) / currentMeshData_->scale
    };
}

void MainWindow::onAlphaSpinChanged(double v)
{
    viewerPort_->setAlpha((float)v);

    alphaSlider_->blockSignals(true);
    alphaSlider_->setValue((int)(v * 100));
    alphaSlider_->blockSignals(false);
}

void MainWindow::onAlphaSliderChanged(int v)
{
    float a = v / 100.0f;
    viewerPort_->setAlpha(a);

    alphaSpinBox_->blockSignals(true);
    alphaSpinBox_->setValue(a);
    alphaSpinBox_->blockSignals(false);
}

void MainWindow::onAxisChanged(const QString& axis)
{
    currentAxis_ = axis.toLower().toStdString();
}

void MainWindow::refreshSpaceCombo()
{
    spaceCombo_->blockSignals(true);

    spaceCombo_->clear();
    spaceCombo_->addItem("Normalize");

    if (currentMeshData_)
        spaceCombo_->addItem("Original");

    spaceCombo_->setCurrentText(QString::fromStdString(coordMode_));

    spaceCombo_->blockSignals(false);
}

void MainWindow::setSpinRangesFromMesh(const std::vector<Vertex>& v)
{
    if (v.empty())
        return;

    Vertex minV = v[0];
    Vertex maxV = v[0];

    for (const auto& vert : v) {
        minV[0] = std::min(minV[0], vert[0]);
        minV[1] = std::min(minV[1], vert[1]);
        minV[2] = std::min(minV[2], vert[2]);

        maxV[0] = std::max(maxV[0], vert[0]);
        maxV[1] = std::max(maxV[1], vert[1]);
        maxV[2] = std::max(maxV[2], vert[2]);
    }

    xSpinBox_->setRange(minV[0], maxV[0]);
    ySpinBox_->setRange(minV[1], maxV[1]);
    zSpinBox_->setRange(minV[2], maxV[2]);

    xSpinBox_->setDecimals(6);
    ySpinBox_->setDecimals(6);
    zSpinBox_->setDecimals(6);
}
