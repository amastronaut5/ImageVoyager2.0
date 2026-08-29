#ifndef MINIPROJ_H
#define MINIPROJ_H



#include <QtWidgets/QMainWindow>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QSlider>
#include <QtWidgets/QLabel>
#include "ui_miniproj.h"

#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <stack>
#include <string>


QT_BEGIN_NAMESPACE
namespace Ui { class miniprojClass; }
QT_END_NAMESPACE

class miniproj : public QMainWindow
{
    Q_OBJECT

public:
    miniproj(QWidget* parent = nullptr);
    ~miniproj();

private slots:
    // Existing operations
    void on_browseButton_clicked();
    void on_blurButton_clicked();
    void on_cropButton_clicked();
    void on_grayscaleButton_clicked();
    void on_HflipButton_clicked();
    void on_VflipButton_clicked();
    void on_saveButton_clicked();
    void on_saturationButton_clicked();
    void on_hueButton_clicked();
    void on_brightnessButton_clicked();
    void on_invertButton_clicked();
    void on_undoButton_clicked();
    void on_gradientButton_clicked();
    void on_redoButton_clicked();
    void updateImageInfo(const QString& filePath);

    // AI-powered operations
    void applyAutoEnhance();
    void applyBackgroundRemoval();
    void applySuperResolution();
    void applyStyleTransfer();
    void applyObjectDetection();

private:
    Ui::miniprojClass *ui;
    cv::Mat image;                     // The current working image (single source of truth)
    std::stack<cv::Mat> undoStack;     // Previous states for undo
    std::stack<cv::Mat> redoStack;     // States popped by undo, for redo

    // AI UI widgets
    QComboBox* styleCombo = nullptr;
    QComboBox* superResScaleCombo = nullptr;
    QSlider* enhanceStrengthSlider = nullptr;

    void saveCurrentState();           // Push current image to undo stack before modifying
    void displayImage(const cv::Mat& img);
    void setupAIPanel();               // Create AI feature buttons programmatically

    // AI helper methods
    cv::Mat applyCLAHE(const cv::Mat& input);
    cv::Mat autoWhiteBalance(const cv::Mat& input);
    cv::Mat boostSaturation(const cv::Mat& input, double factor);
    std::string getModelsPath();       // Returns path to resources/models/ directory
};

#endif // !MINIPROJ_H