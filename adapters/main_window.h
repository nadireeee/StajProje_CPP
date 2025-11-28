#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSlider>
#include <QLabel>
#include <QToolButton>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "../core/ports.h"
#include "../core/use_cases.h"
#include "opengl_viewer.h"

#include <memory>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private:

    /* ---- Camera Tool Buttons ---- */
    QToolButton* btnX;
    QToolButton* btnY;
    QToolButton* btnZ;

    QHBoxLayout* camToolbar;

private slots:
    void onLoadModel();
    void onComputeSection();
    void onExportSection();
    void onAxisChanged(const QString& axis);
    void onSpaceChanged(const QString& space);
    void onAlphaSpinChanged(double value);
    void onAlphaSliderChanged(int value);
    void onApplyManualPoint();

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private:

    /* ---- UI Elements ---- */
    OpenGLViewer* viewer_;
    QPushButton* loadButton_;
    QPushButton* sliceButton_;
    QPushButton* exportButton_;
    QPushButton* applyPointButton_;

    QComboBox* axisCombo_;
    QComboBox* spaceCombo_;

    QDoubleSpinBox* alphaSpinBox_;
    QSlider* alphaSlider_;

    QDoubleSpinBox* xSpinBox_;
    QDoubleSpinBox* ySpinBox_;
    QDoubleSpinBox* zSpinBox_;

    /* ---- Ports ---- */
    std::shared_ptr<ModelLoaderPort> loaderPort_;
    std::shared_ptr<ViewerPort> viewerPort_;
    std::shared_ptr<SectionComputerPort> sectionPort_;
    std::shared_ptr<SectionExporterPort> exporterPort_;

    /* ---- Use Cases ---- */
    std::unique_ptr<LoadModelUseCase> ucLoad_;
    std::unique_ptr<PickPointUseCase> ucPick_;
    std::unique_ptr<ComputeSectionUseCase> ucSection_;
    std::unique_ptr<ExportSectionUseCase> ucExport_;

    /* ---- State ---- */
    std::unique_ptr<Vertex> pickedPoint_;
    std::string currentAxis_ = "z";
    std::string coordMode_ = "Normalize";
    std::shared_ptr<MeshData> currentMeshData_;

    /* ---- Helpers ---- */
    void setupUI();
    void connectSignals();
    void refreshSpaceCombo();
    void setSpinRangesFromMesh(const std::vector<Vertex>& vertices);
    Vertex toOriginal(const Vertex& normalized) const;
    Vertex toNormalized(const Vertex& original) const;

    /* ---- Loose SpinBox ---- */
    class LooseDoubleSpinBox : public QDoubleSpinBox {
    public:
        explicit LooseDoubleSpinBox(QWidget* parent = nullptr);
        QValidator::State validate(QString& text, int& pos) const override;
    };
};

#endif // MAIN_WINDOW_H
