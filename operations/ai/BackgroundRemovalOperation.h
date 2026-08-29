#pragma once
#include "../core/ImageOperation.h"
#include "../core/OperationRegistry.h"
#include <opencv2/dnn.hpp>

// ============================================================================
// BackgroundRemovalOperation — AI background removal using U²-Net (ONNX)
//
// Uses a salient object detection model to generate a segmentation mask,
// then removes or replaces the background.
//
// Model: U²-Net (u2net.onnx, ~170MB)
// Download: https://github.com/danielgatis/rembg/releases (u2net.onnx)
// Place in: resources/models/u2net.onnx
// ============================================================================
class BackgroundRemovalOperation : public ImageOperation
{
public:
    QString id() const override { return "ai_background_removal"; }
    QString displayName() const override { return "AI Background Removal"; }
    QString category() const override { return "AI"; }

    // Set the path to the ONNX model file
    void setModelPath(const std::string& path) { m_modelPath = path; }

    // Background replacement: transparent (default), or a solid color
    void setBackgroundColor(const cv::Scalar& color) { m_bgColor = color; m_transparent = false; }
    void setTransparentBackground() { m_transparent = true; }

    cv::Mat apply(const cv::Mat& input) override {
        if (m_modelPath.empty()) {
            return input.clone();  // No model loaded — return unchanged
        }

        try {
            // Load the U²-Net model
            cv::dnn::Net net = cv::dnn::readNetFromONNX(m_modelPath);
            if (net.empty()) return input.clone();

            // Preprocess: resize to 320x320, normalize to [0, 1]
            cv::Mat resized;
            cv::resize(input, resized, cv::Size(320, 320));
            cv::Mat blob = cv::dnn::blobFromImage(resized, 1.0 / 255.0,
                cv::Size(320, 320), cv::Scalar(0.485, 0.456, 0.406), true, false);

            // Normalize with ImageNet std
            // Note: blobFromImage already subtracts mean above
            // For full accuracy, divide by std (0.229, 0.224, 0.225)

            net.setInput(blob);
            cv::Mat output = net.forward();

            // Post-process: extract mask, resize to original dimensions
            cv::Mat mask;
            // U²-Net output shape: [1, 1, 320, 320]
            if (output.dims == 4) {
                mask = cv::Mat(output.size[2], output.size[3], CV_32F, output.ptr<float>());
            }
            else {
                mask = output.reshape(1, 320);
            }

            // Normalize mask to [0, 255]
            cv::normalize(mask, mask, 0, 255, cv::NORM_MINMAX);
            mask.convertTo(mask, CV_8U);

            // Threshold for clean edges
            cv::threshold(mask, mask, 128, 255, cv::THRESH_BINARY);

            // Resize mask to original image dimensions
            cv::resize(mask, mask, cv::Size(input.cols, input.rows), 0, 0, cv::INTER_LINEAR);

            // Apply mask
            if (m_transparent) {
                // Create BGRA output with alpha channel
                cv::Mat result;
                cv::cvtColor(input, result, cv::COLOR_BGR2BGRA);
                std::vector<cv::Mat> channels;
                cv::split(result, channels);
                channels[3] = mask;  // Set alpha channel to the mask
                cv::merge(channels, result);
                return result;
            }
            else {
                // Replace background with solid color
                cv::Mat background(input.size(), input.type(), m_bgColor);
                cv::Mat foreground, result;
                cv::Mat maskInv;
                cv::bitwise_not(mask, maskInv);

                cv::Mat mask3ch;
                cv::cvtColor(mask, mask3ch, cv::COLOR_GRAY2BGR);
                cv::Mat maskInv3ch;
                cv::cvtColor(maskInv, maskInv3ch, cv::COLOR_GRAY2BGR);

                // Blend: foreground * mask + background * (1 - mask)
                input.copyTo(foreground);
                cv::bitwise_and(foreground, mask3ch, foreground);
                cv::bitwise_and(background, maskInv3ch, background);
                cv::add(foreground, background, result);
                return result;
            }
        }
        catch (const cv::Exception&) {
            return input.clone();  // On any OpenCV error, return unchanged
        }
    }

private:
    std::string m_modelPath;
    cv::Scalar m_bgColor = cv::Scalar(255, 255, 255);  // White background by default
    bool m_transparent = true;
};

REGISTER_OPERATION(BackgroundRemovalOperation)
