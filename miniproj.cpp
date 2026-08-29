#include "miniproj.h"
#include "ui_miniproj.h"
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QApplication>
#include <QFileInfo>
#include <QDir>
#include <QCoreApplication>
#include <algorithm>
#include <fstream>

miniproj::miniproj(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::miniprojClass)
{
    ui->setupUi(this);
    QPixmap bkgnd(":/miniproj/images (2).jpeg");
    bkgnd = bkgnd.scaled(this->size(), Qt::IgnoreAspectRatio);
    QPalette palette;
    palette.setBrush(QPalette::Window, bkgnd);
    this->setPalette(palette);

    // Create the AI features panel
    setupAIPanel();
}

miniproj::~miniproj()
{
        delete ui;
}

// ============================================================================
// AI Panel Setup — creates buttons and controls programmatically
// ============================================================================
void miniproj::setupAIPanel()
{
    // --- AI Features Group Box ---
    QGroupBox* aiGroup = new QGroupBox("✨ AI Features", ui->centralWidget);
    aiGroup->setGeometry(QRect(1540, 590, 350, 400));
    aiGroup->setStyleSheet(
        "QGroupBox {"
        "  color: #00ff88;"
        "  font-size: 14pt;"
        "  font-weight: bold;"
        "  border: 2px solid #00ff88;"
        "  border-radius: 10px;"
        "  margin-top: 10px;"
        "  padding-top: 15px;"
        "}"
        "QGroupBox::title {"
        "  subcontrol-origin: margin;"
        "  left: 15px;"
        "  padding: 0 8px;"
        "}"
    );

    QString btnStyle =
        "QPushButton {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "    stop:0 #6C3BAA, stop:1 #3B8BBA);"
        "  color: white;"
        "  border: none;"
        "  border-radius: 6px;"
        "  padding: 8px 12px;"
        "  font-size: 10pt;"
        "  font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "    stop:0 #8B5ACF, stop:1 #4DA8D9);"
        "}"
        "QPushButton:pressed {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "    stop:0 #5A2D8C, stop:1 #2D6E9C);"
        "}";

    // Auto-Enhance button + strength slider
    QPushButton* autoEnhBtn = new QPushButton("🔮 Smart Auto-Enhance", aiGroup);
    autoEnhBtn->setGeometry(10, 35, 220, 36);
    autoEnhBtn->setStyleSheet(btnStyle);
    connect(autoEnhBtn, &QPushButton::clicked, this, &miniproj::applyAutoEnhance);

    enhanceStrengthSlider = new QSlider(Qt::Horizontal, aiGroup);
    enhanceStrengthSlider->setGeometry(235, 35, 100, 36);
    enhanceStrengthSlider->setRange(10, 100);
    enhanceStrengthSlider->setValue(80);
    enhanceStrengthSlider->setToolTip("Enhance Strength");

    // Background Removal button
    QPushButton* bgRemBtn = new QPushButton("🎭 Remove Background", aiGroup);
    bgRemBtn->setGeometry(10, 85, 325, 36);
    bgRemBtn->setStyleSheet(btnStyle);
    connect(bgRemBtn, &QPushButton::clicked, this, &miniproj::applyBackgroundRemoval);

    // Style Transfer button + style selector
    QPushButton* styleBtn = new QPushButton("🎨 Style Transfer", aiGroup);
    styleBtn->setGeometry(10, 135, 170, 36);
    styleBtn->setStyleSheet(btnStyle);
    connect(styleBtn, &QPushButton::clicked, this, &miniproj::applyStyleTransfer);

    styleCombo = new QComboBox(aiGroup);
    styleCombo->setGeometry(185, 135, 150, 36);
    styleCombo->addItem("Candy");
    styleCombo->addItem("Mosaic");
    styleCombo->addItem("Starry Night");
    styleCombo->addItem("Feathers");
    styleCombo->addItem("The Scream");
    styleCombo->addItem("Udnie");
    styleCombo->setStyleSheet(
        "QComboBox { background: #2a2a3d; color: white; border: 1px solid #6C3BAA;"
        "  border-radius: 4px; padding: 4px; font-size: 9pt; }"
        "QComboBox::drop-down { border: none; }"
        "QComboBox QAbstractItemView { background: #2a2a3d; color: white;"
        "  selection-background-color: #6C3BAA; }"
    );

    // Super Resolution button + scale selector
    QPushButton* superResBtn = new QPushButton("🔍 Super Resolution", aiGroup);
    superResBtn->setGeometry(10, 185, 170, 36);
    superResBtn->setStyleSheet(btnStyle);
    connect(superResBtn, &QPushButton::clicked, this, &miniproj::applySuperResolution);

    superResScaleCombo = new QComboBox(aiGroup);
    superResScaleCombo->setGeometry(185, 185, 150, 36);
    superResScaleCombo->addItem("2x Upscale", 2);
    superResScaleCombo->addItem("3x Upscale", 3);
    superResScaleCombo->addItem("4x Upscale", 4);
    superResScaleCombo->setStyleSheet(
        "QComboBox { background: #2a2a3d; color: white; border: 1px solid #6C3BAA;"
        "  border-radius: 4px; padding: 4px; font-size: 9pt; }"
        "QComboBox::drop-down { border: none; }"
        "QComboBox QAbstractItemView { background: #2a2a3d; color: white;"
        "  selection-background-color: #6C3BAA; }"
    );

    // Object Detection button
    QPushButton* objDetBtn = new QPushButton("🎯 Detect Objects", aiGroup);
    objDetBtn->setGeometry(10, 235, 325, 36);
    objDetBtn->setStyleSheet(btnStyle);
    connect(objDetBtn, &QPushButton::clicked, this, &miniproj::applyObjectDetection);

    // Info label
    QLabel* infoLabel = new QLabel(
        "<span style='color:#888; font-size:8pt;'>"
        "Auto-Enhance works immediately!<br>"
        "Other AI features need model files in<br>"
        "<b>resources/models/</b> folder."
        "</span>", aiGroup);
    infoLabel->setGeometry(10, 285, 325, 60);

    aiGroup->show();
}

// ============================================================================
// Display — handles 1-channel (grayscale), 3-channel (BGR), and 4-channel (BGRA)
// ============================================================================
void miniproj::displayImage(const cv::Mat& img) {
    if (img.empty()) return;

    QImage qImg;
    if (img.channels() == 1) {
        // Grayscale
        qImg = QImage(img.data, img.cols, img.rows,
                       static_cast<int>(img.step), QImage::Format_Grayscale8);
    }
    else if (img.channels() == 3) {
        // BGR → RGB swap for Qt
        qImg = QImage(img.data, img.cols, img.rows,
                       static_cast<int>(img.step), QImage::Format_RGB888);
        qImg = qImg.rgbSwapped();
    }
    else if (img.channels() == 4) {
        // BGRA
        cv::Mat rgba;
        cv::cvtColor(img, rgba, cv::COLOR_BGRA2RGBA);
        qImg = QImage(rgba.data, rgba.cols, rgba.rows,
                       static_cast<int>(rgba.step), QImage::Format_RGBA8888).copy();
    }

    ui->imageLabel->setPixmap(
        QPixmap::fromImage(qImg).scaled(ui->imageLabel->size(), Qt::KeepAspectRatio));
}

// ============================================================================
// Undo/Redo — classic pattern
// ============================================================================
void miniproj::saveCurrentState()
{
    undoStack.push(image.clone());
    while (!redoStack.empty()) redoStack.pop();
}

void miniproj::on_undoButton_clicked()
{
    if (!undoStack.empty()) {
        redoStack.push(image.clone());
        image = undoStack.top().clone();
        undoStack.pop();
        displayImage(image);
    }
    else {
        QMessageBox::information(this, "Undo", "No more steps to undo.");
    }
}

void miniproj::on_redoButton_clicked()
{
    if (!redoStack.empty()) {
        undoStack.push(image.clone());
        image = redoStack.top().clone();
        redoStack.pop();
        displayImage(image);
    }
    else {
        QMessageBox::information(this, "Redo", "No more steps to redo.");
    }
}

// ============================================================================
// File Operations
// ============================================================================
void miniproj::on_browseButton_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(
        this, "Open Image", "",
        "Image Files (*.png *.jpg *.bmp *.jpeg);;All Files (*)");

    if (!fileName.isEmpty()) {
        image = cv::imread(fileName.toStdString());
        if (image.empty()) {
            QMessageBox::warning(this, "Error", "Could not open or find the image!");
            return;
        }

        // Clear history for the new image
        while (!undoStack.empty()) undoStack.pop();
        while (!redoStack.empty()) redoStack.pop();

        displayImage(image);
        updateImageInfo(fileName);
    }
}

void miniproj::on_saveButton_clicked()
{
    if (image.empty()) {
        QMessageBox::warning(this, "Error", "No image to save.");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(
        this, "Save Image", "",
        "PNG Files (*.png);;JPEG Files (*.jpg *.jpeg);;BMP Files (*.bmp);;All Files (*)");

    if (fileName.isEmpty()) {
        return;
    }

    if (!cv::imwrite(fileName.toStdString(), image)) {
        QMessageBox::warning(this, "Error", "Failed to save image.");
    }
    else {
        QMessageBox::information(this, "Success", "Image saved successfully.");
    }
}

// ============================================================================
// Basic Image Operations
// ============================================================================

void miniproj::on_blurButton_clicked()
{
    if (image.empty()) return;
    saveCurrentState();

    int blurValue = ui->blurSlider->value();
    int kernelSize = (blurValue % 2 == 0) ? blurValue + 1 : blurValue;
    kernelSize = std::max(1, std::min(kernelSize, 31));

    cv::GaussianBlur(image, image, cv::Size(kernelSize, kernelSize), 0);
    displayImage(image);
}

void miniproj::on_cropButton_clicked()
{
    if (image.empty()) return;

    int cropW = ui->axisX->text().toInt();
    int cropH = ui->axisY->text().toInt();

    if (cropW <= 0 || cropH <= 0) {
        QMessageBox::warning(this, "Error", "Enter valid positive values for both dimensions!");
        return;
    }
    if (cropW > image.cols) {
        QMessageBox::warning(this, "Error",
            QString("Width (%1) exceeds image width (%2)!").arg(cropW).arg(image.cols));
        return;
    }
    if (cropH > image.rows) {
        QMessageBox::warning(this, "Error",
            QString("Height (%1) exceeds image height (%2)!").arg(cropH).arg(image.rows));
        return;
    }

    saveCurrentState();

    int x = (image.cols - cropW) / 2;
    int y = (image.rows - cropH) / 2;
    cv::Rect region(x, y, cropW, cropH);
    image = image(region).clone();
    displayImage(image);
}

void miniproj::on_grayscaleButton_clicked()
{
    if (image.empty()) return;
    saveCurrentState();

    cv::Mat gray;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    cv::cvtColor(gray, image, cv::COLOR_GRAY2BGR);
    displayImage(image);
}

void miniproj::on_HflipButton_clicked()
{
    if (image.empty()) return;
    saveCurrentState();
    cv::flip(image, image, 1);
    displayImage(image);
}

void miniproj::on_VflipButton_clicked()
{
    if (image.empty()) return;
    saveCurrentState();
    cv::flip(image, image, 0);
    displayImage(image);
}

void miniproj::on_saturationButton_clicked()
{
    if (image.empty()) return;
    saveCurrentState();

    cv::Mat hsvImage;
    cv::cvtColor(image, hsvImage, cv::COLOR_BGR2HSV);

    int saturationValue = ui->saturationSlider->value();
    std::vector<cv::Mat> hsvChannels;
    cv::split(hsvImage, hsvChannels);
    hsvChannels[1].convertTo(hsvChannels[1], -1, saturationValue / 50.0);

    cv::merge(hsvChannels, hsvImage);
    cv::cvtColor(hsvImage, image, cv::COLOR_HSV2BGR);
    displayImage(image);
}

void miniproj::on_hueButton_clicked()
{
    if (image.empty()) return;
    saveCurrentState();

    cv::Mat hsvImage;
    cv::cvtColor(image, hsvImage, cv::COLOR_BGR2HSV);

    int hueValue = ui->hueSlider->value();
    std::vector<cv::Mat> hsvChannels;
    cv::split(hsvImage, hsvChannels);

    for (int r = 0; r < hsvChannels[0].rows; r++) {
        uchar* row = hsvChannels[0].ptr<uchar>(r);
        for (int c = 0; c < hsvChannels[0].cols; c++) {
            int newVal = static_cast<int>(row[c]) + hueValue;
            newVal = ((newVal % 180) + 180) % 180;
            row[c] = static_cast<uchar>(newVal);
        }
    }

    cv::merge(hsvChannels, hsvImage);
    cv::cvtColor(hsvImage, image, cv::COLOR_HSV2BGR);
    displayImage(image);
}

void miniproj::on_brightnessButton_clicked()
{
    if (image.empty()) return;
    saveCurrentState();

    int brightnessValue = ui->brightnessSlider->value();
    image.convertTo(image, -1, 1, brightnessValue);
    displayImage(image);
}

void miniproj::on_invertButton_clicked()
{
    if (image.empty()) return;
    saveCurrentState();
    cv::bitwise_not(image, image);
    displayImage(image);
}

void miniproj::on_gradientButton_clicked()
{
    if (image.empty()) return;
    saveCurrentState();

    int gradientValue = ui->gradientSlider->value();
    gradientValue = std::max(0, std::min(gradientValue, 100));

    for (int y = 0; y < image.rows; y++) {
        double alpha = (double)y / image.rows * (gradientValue / 100.0);
        for (int x = 0; x < image.cols; x++) {
            cv::Vec3b& color = image.at<cv::Vec3b>(y, x);
            color[0] = static_cast<uchar>(color[0] * alpha);
            color[1] = static_cast<uchar>(color[1] * alpha);
            color[2] = static_cast<uchar>(color[2] * alpha);
        }
    }

    displayImage(image);
}

// ============================================================================
// AI Helper Methods
// ============================================================================

std::string miniproj::getModelsPath()
{
    // Look for models in: <exe_dir>/resources/models/
    QString appDir = QCoreApplication::applicationDirPath();
    QString modelsDir = appDir + "/resources/models";

    // Also check project directory (for development)
    QString projModelsDir = QString::fromStdString(
        "resources/models");

    if (QDir(modelsDir).exists()) {
        return modelsDir.toStdString();
    }
    // Try relative to project root
    QString srcModels = QFileInfo(__FILE__).absolutePath() + "/resources/models";
    if (QDir(srcModels).exists()) {
        return srcModels.toStdString();
    }

    return modelsDir.toStdString();  // Return default path even if it doesn't exist
}

cv::Mat miniproj::applyCLAHE(const cv::Mat& input)
{
    cv::Mat lab;
    cv::cvtColor(input, lab, cv::COLOR_BGR2Lab);

    std::vector<cv::Mat> channels;
    cv::split(lab, channels);

    cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE(2.0, cv::Size(8, 8));
    clahe->apply(channels[0], channels[0]);

    cv::merge(channels, lab);

    cv::Mat result;
    cv::cvtColor(lab, result, cv::COLOR_Lab2BGR);
    return result;
}

cv::Mat miniproj::autoWhiteBalance(const cv::Mat& input)
{
    cv::Scalar mean = cv::mean(input);
    double avgAll = (mean[0] + mean[1] + mean[2]) / 3.0;

    cv::Mat result = input.clone();
    std::vector<cv::Mat> channels;
    cv::split(result, channels);

    for (int i = 0; i < 3; i++) {
        if (mean[i] > 0) {
            channels[i].convertTo(channels[i], -1, avgAll / mean[i]);
        }
    }

    cv::merge(channels, result);
    return result;
}

cv::Mat miniproj::boostSaturation(const cv::Mat& input, double factor)
{
    cv::Mat hsv;
    cv::cvtColor(input, hsv, cv::COLOR_BGR2HSV);

    std::vector<cv::Mat> channels;
    cv::split(hsv, channels);
    channels[1].convertTo(channels[1], -1, factor);
    cv::merge(channels, hsv);

    cv::Mat result;
    cv::cvtColor(hsv, result, cv::COLOR_HSV2BGR);
    return result;
}

// ============================================================================
// AI Operations
// ============================================================================

void miniproj::applyAutoEnhance()
{
    if (image.empty()) {
        QMessageBox::warning(this, "Error", "Load an image first!");
        return;
    }

    saveCurrentState();
    QApplication::setOverrideCursor(Qt::WaitCursor);

    double strength = enhanceStrengthSlider ? enhanceStrengthSlider->value() / 100.0 : 0.8;

    // Step 1: CLAHE for adaptive contrast
    cv::Mat enhanced = applyCLAHE(image);

    // Step 2: Auto white-balance
    enhanced = autoWhiteBalance(enhanced);

    // Step 3: Subtle saturation boost
    enhanced = boostSaturation(enhanced, 1.15);

    // Blend with original based on strength
    cv::addWeighted(image, 1.0 - strength, enhanced, strength, 0, image);

    QApplication::restoreOverrideCursor();
    displayImage(image);
    QMessageBox::information(this, "Auto-Enhance",
        QString("Applied Smart Auto-Enhance at %1% strength.").arg(static_cast<int>(strength * 100)));
}

void miniproj::applyBackgroundRemoval()
{
    if (image.empty()) {
        QMessageBox::warning(this, "Error", "Load an image first!");
        return;
    }

    std::string modelsPath = getModelsPath();
    std::string modelFile = modelsPath + "/u2net.onnx";

    if (!QFileInfo::exists(QString::fromStdString(modelFile))) {
        QMessageBox::information(this, "AI Background Removal",
            "Model file not found!\n\n"
            "To enable this feature:\n"
            "1. Create folder: resources/models/\n"
            "2. Download u2net.onnx (~170MB) from:\n"
            "   github.com/danielgatis/rembg/releases\n"
            "3. Place u2net.onnx in the models folder\n"
            "4. Restart Image Voyager");
        return;
    }

    saveCurrentState();
    QApplication::setOverrideCursor(Qt::WaitCursor);

    try {
        cv::dnn::Net net = cv::dnn::readNetFromONNX(modelFile);

        cv::Mat resized;
        cv::resize(image, resized, cv::Size(320, 320));

        cv::Mat blob = cv::dnn::blobFromImage(resized, 1.0 / 255.0,
            cv::Size(320, 320), cv::Scalar(0.485, 0.456, 0.406), true, false);

        net.setInput(blob);
        cv::Mat output = net.forward();

        // Extract mask
        cv::Mat mask;
        if (output.dims == 4) {
            mask = cv::Mat(output.size[2], output.size[3], CV_32F, output.ptr<float>());
        }
        else {
            mask = output.reshape(1, 320);
        }

        cv::normalize(mask, mask, 0, 255, cv::NORM_MINMAX);
        mask.convertTo(mask, CV_8U);
        cv::threshold(mask, mask, 128, 255, cv::THRESH_BINARY);
        cv::resize(mask, mask, cv::Size(image.cols, image.rows), 0, 0, cv::INTER_LINEAR);

        // Create white background result
        cv::Mat background(image.size(), image.type(), cv::Scalar(255, 255, 255));
        cv::Mat maskInv;
        cv::bitwise_not(mask, maskInv);

        cv::Mat mask3ch, maskInv3ch;
        cv::cvtColor(mask, mask3ch, cv::COLOR_GRAY2BGR);
        cv::cvtColor(maskInv, maskInv3ch, cv::COLOR_GRAY2BGR);

        cv::Mat foreground;
        image.copyTo(foreground);
        cv::bitwise_and(foreground, mask3ch, foreground);
        cv::bitwise_and(background, maskInv3ch, background);
        cv::add(foreground, background, image);

        QApplication::restoreOverrideCursor();
        displayImage(image);
        QMessageBox::information(this, "Background Removal", "Background removed successfully!");
    }
    catch (const cv::Exception& e) {
        QApplication::restoreOverrideCursor();
        QMessageBox::warning(this, "Error",
            QString("Background removal failed:\n%1").arg(QString::fromStdString(e.what())));
    }
}

void miniproj::applyStyleTransfer()
{
    if (image.empty()) {
        QMessageBox::warning(this, "Error", "Load an image first!");
        return;
    }

    // Map combo index to model filename
    QStringList styleFiles = {
        "style_candy.t7", "style_mosaic.t7", "style_starry_night.t7",
        "style_feathers.t7", "style_the_scream.t7", "style_udnie.t7"
    };

    int idx = styleCombo ? styleCombo->currentIndex() : 0;
    std::string modelsPath = getModelsPath();
    std::string modelFile = modelsPath + "/" + styleFiles[idx].toStdString();

    if (!QFileInfo::exists(QString::fromStdString(modelFile))) {
        QMessageBox::information(this, "Neural Style Transfer",
            QString("Model file not found: %1\n\n"
            "To enable this feature:\n"
            "1. Create folder: resources/models/\n"
            "2. Download style .t7 models (~7MB each) from:\n"
            "   github.com/jcjohnson/fast-neural-style\n"
            "3. Place them in the models folder\n"
            "4. Restart Image Voyager").arg(styleFiles[idx]));
        return;
    }

    saveCurrentState();
    QApplication::setOverrideCursor(Qt::WaitCursor);

    try {
        cv::dnn::Net net = cv::dnn::readNetFromTorch(modelFile);

        cv::Mat blob = cv::dnn::blobFromImage(image, 1.0,
            cv::Size(image.cols, image.rows),
            cv::Scalar(103.939, 116.779, 123.680), false, false);

        net.setInput(blob);
        cv::Mat output = net.forward();

        // Reshape output from [1, 3, H, W] → [H, W, 3]
        int outH = output.size[2];
        int outW = output.size[3];

        // Manually extract channels
        cv::Mat styled(outH, outW, CV_32FC3);
        float* outData = output.ptr<float>();
        for (int y = 0; y < outH; y++) {
            for (int x = 0; x < outW; x++) {
                styled.at<cv::Vec3f>(y, x) = cv::Vec3f(
                    outData[0 * outH * outW + y * outW + x],
                    outData[1 * outH * outW + y * outW + x],
                    outData[2 * outH * outW + y * outW + x]
                );
            }
        }

        cv::normalize(styled, styled, 0, 255, cv::NORM_MINMAX);
        styled.convertTo(styled, CV_8UC3);

        if (styled.size() != image.size()) {
            cv::resize(styled, styled, image.size());
        }

        // Blend at 80%
        cv::addWeighted(image, 0.2, styled, 0.8, 0, image);

        QApplication::restoreOverrideCursor();
        displayImage(image);
        QMessageBox::information(this, "Style Transfer",
            QString("Applied %1 style!").arg(styleCombo->currentText()));
    }
    catch (const cv::Exception& e) {
        QApplication::restoreOverrideCursor();
        QMessageBox::warning(this, "Error",
            QString("Style transfer failed:\n%1").arg(QString::fromStdString(e.what())));
    }
}

void miniproj::applySuperResolution()
{
    if (image.empty()) {
        QMessageBox::warning(this, "Error", "Load an image first!");
        return;
    }

    int scale = superResScaleCombo ? superResScaleCombo->currentData().toInt() : 2;

    // Check for model file
    std::string modelsPath = getModelsPath();
    std::string modelFile = modelsPath + "/FSRCNN_x" + std::to_string(scale) + ".pb";

    saveCurrentState();
    QApplication::setOverrideCursor(Qt::WaitCursor);

    if (QFileInfo::exists(QString::fromStdString(modelFile))) {
        // Use AI super resolution
        try {
            cv::dnn::Net net = cv::dnn::readNet(modelFile);

            cv::Mat ycrcb;
            cv::cvtColor(image, ycrcb, cv::COLOR_BGR2YCrCb);

            std::vector<cv::Mat> channels;
            cv::split(ycrcb, channels);

            cv::Mat yChannel;
            channels[0].convertTo(yChannel, CV_32F, 1.0 / 255.0);

            cv::Mat blob = cv::dnn::blobFromImage(yChannel);
            net.setInput(blob);
            cv::Mat output = net.forward();

            cv::Mat upscaledY;
            if (output.dims == 4) {
                upscaledY = cv::Mat(output.size[2], output.size[3], CV_32F, output.ptr<float>());
            }
            else {
                upscaledY = output.reshape(1);
            }

            upscaledY *= 255.0;
            upscaledY.convertTo(upscaledY, CV_8U);

            cv::Mat upCr, upCb;
            cv::resize(channels[1], upCr, upscaledY.size(), 0, 0, cv::INTER_CUBIC);
            cv::resize(channels[2], upCb, upscaledY.size(), 0, 0, cv::INTER_CUBIC);

            std::vector<cv::Mat> upChannels = { upscaledY, upCr, upCb };
            cv::Mat upYCrCb;
            cv::merge(upChannels, upYCrCb);
            cv::cvtColor(upYCrCb, image, cv::COLOR_YCrCb2BGR);

            QApplication::restoreOverrideCursor();
            displayImage(image);
            QMessageBox::information(this, "Super Resolution",
                QString("AI upscaled %1x successfully!\nNew size: %2 x %3")
                    .arg(scale).arg(image.cols).arg(image.rows));
        }
        catch (const cv::Exception& e) {
            // Fallback to bicubic
            cv::resize(image, image,
                cv::Size(image.cols * scale, image.rows * scale), 0, 0, cv::INTER_CUBIC);
            QApplication::restoreOverrideCursor();
            displayImage(image);
            QMessageBox::warning(this, "Super Resolution",
                QString("AI model failed, used high-quality bicubic instead.\n"
                "New size: %1 x %2\n\nError: %3")
                    .arg(image.cols).arg(image.rows).arg(QString::fromStdString(e.what())));
        }
    }
    else {
        // Fallback: use high-quality bicubic interpolation
        cv::resize(image, image,
            cv::Size(image.cols * scale, image.rows * scale), 0, 0, cv::INTER_CUBIC);

        QApplication::restoreOverrideCursor();
        displayImage(image);
        QMessageBox::information(this, "Super Resolution",
            QString("Upscaled %1x using bicubic interpolation.\n"
            "New size: %2 x %3\n\n"
            "💡 For AI-powered upscaling, place FSRCNN_x%1.pb\n"
            "in resources/models/ folder.")
                .arg(scale).arg(image.cols).arg(image.rows));
    }
}

void miniproj::applyObjectDetection()
{
    if (image.empty()) {
        QMessageBox::warning(this, "Error", "Load an image first!");
        return;
    }

    std::string modelsPath = getModelsPath();
    std::string cfgFile = modelsPath + "/yolov4-tiny.cfg";
    std::string weightsFile = modelsPath + "/yolov4-tiny.weights";
    std::string namesFile = modelsPath + "/coco.names";

    if (!QFileInfo::exists(QString::fromStdString(cfgFile)) ||
        !QFileInfo::exists(QString::fromStdString(weightsFile))) {
        QMessageBox::information(this, "AI Object Detection",
            "Model files not found!\n\n"
            "To enable this feature:\n"
            "1. Create folder: resources/models/\n"
            "2. Download these files:\n"
            "   - yolov4-tiny.cfg (~2KB)\n"
            "   - yolov4-tiny.weights (~25MB)\n"
            "   - coco.names (~600B)\n"
            "   from: github.com/AlexeyAB/darknet\n"
            "3. Place them in the models folder\n"
            "4. Restart Image Voyager");
        return;
    }

    saveCurrentState();
    QApplication::setOverrideCursor(Qt::WaitCursor);

    try {
        cv::dnn::Net net = cv::dnn::readNetFromDarknet(cfgFile, weightsFile);
        net.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
        net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);

        // Load class names
        std::vector<std::string> classNames;
        if (QFileInfo::exists(QString::fromStdString(namesFile))) {
            std::ifstream file(namesFile);
            std::string line;
            while (std::getline(file, line)) {
                if (!line.empty()) classNames.push_back(line);
            }
        }

        cv::Mat blob = cv::dnn::blobFromImage(image, 1.0 / 255.0,
            cv::Size(416, 416), cv::Scalar(), true, false);
        net.setInput(blob);

        std::vector<cv::String> outLayerNames = net.getUnconnectedOutLayersNames();
        std::vector<cv::Mat> outputs;
        net.forward(outputs, outLayerNames);

        // Parse detections
        std::vector<int> classIds;
        std::vector<float> confidences;
        std::vector<cv::Rect> boxes;
        float confThreshold = 0.5f;
        float nmsThreshold = 0.4f;

        for (const auto& output : outputs) {
            for (int i = 0; i < output.rows; i++) {
                const float* data = output.ptr<float>(i);
                cv::Mat scores = output.row(i).colRange(5, output.cols);
                cv::Point classIdPoint;
                double confidence;
                cv::minMaxLoc(scores, nullptr, &confidence, nullptr, &classIdPoint);

                if (confidence > confThreshold) {
                    int centerX = static_cast<int>(data[0] * image.cols);
                    int centerY = static_cast<int>(data[1] * image.rows);
                    int width = static_cast<int>(data[2] * image.cols);
                    int height = static_cast<int>(data[3] * image.rows);
                    boxes.push_back(cv::Rect(centerX - width/2, centerY - height/2, width, height));
                    classIds.push_back(classIdPoint.x);
                    confidences.push_back(static_cast<float>(confidence));
                }
            }
        }

        // NMS
        std::vector<int> indices;
        cv::dnn::NMSBoxes(boxes, confidences, confThreshold, nmsThreshold, indices);

        // Draw results
        for (int idx : indices) {
            cv::Rect box = boxes[idx];
            cv::Scalar color(
                (classIds[idx] * 67 + 100) % 256,
                (classIds[idx] * 137 + 50) % 256,
                (classIds[idx] * 37 + 200) % 256
            );
            cv::rectangle(image, box, color, 2);

            std::string label;
            if (classIds[idx] < static_cast<int>(classNames.size()))
                label = classNames[classIds[idx]];
            else
                label = "Object";
            label += " " + std::to_string(static_cast<int>(confidences[idx] * 100)) + "%";

            int baseLine = 0;
            cv::Size labelSize = cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX, 0.5, 1, &baseLine);
            int top = std::max(box.y, labelSize.height);

            cv::rectangle(image,
                cv::Point(box.x, top - labelSize.height - 6),
                cv::Point(box.x + labelSize.width + 4, top),
                color, cv::FILLED);
            cv::putText(image, label, cv::Point(box.x + 2, top - 4),
                cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 255, 255), 1);
        }

        QApplication::restoreOverrideCursor();
        displayImage(image);
        QMessageBox::information(this, "Object Detection",
            QString("Detected %1 objects!").arg(indices.size()));
    }
    catch (const cv::Exception& e) {
        QApplication::restoreOverrideCursor();
        QMessageBox::warning(this, "Error",
            QString("Object detection failed:\n%1").arg(QString::fromStdString(e.what())));
    }
}

// ============================================================================
// Image Info Panel
// ============================================================================
void miniproj::updateImageInfo(const QString& filePath)
{
    if (image.empty()) return;

    QFileInfo fileInfo(filePath);
    QString infoText;

    QString fileName = fileInfo.fileName();
    QString fileSize = QString::number(fileInfo.size() / 1024.0, 'f', 2) + " KB";
    int width = image.cols;
    int height = image.rows;
    int channels = image.channels();
    QString colorDepth = (channels == 1) ? "Grayscale" : (channels == 3 ? "Color (RGB)" : "Unknown");

    infoText += "File Name: " + fileName + "\n";
    infoText += "File Size: " + fileSize + "\n";
    infoText += "Dimensions: " + QString::number(width) + " x " + QString::number(height) + "\n";
    infoText += "Color Depth: " + colorDepth + "\n";
    infoText += "Channels: " + QString::number(channels);

    ui->infoText->setText(infoText);
}
