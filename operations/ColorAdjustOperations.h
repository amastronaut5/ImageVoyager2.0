#pragma once
#include "../core/ImageOperation.h"
#include "../core/OperationRegistry.h"

// ============================================================================
// ColorAdjustOperation — Saturation, Hue, Brightness, Grayscale, Invert
// ============================================================================

class GrayscaleOperation : public ImageOperation
{
public:
    QString id() const override { return "grayscale"; }
    QString displayName() const override { return "Grayscale"; }
    QString category() const override { return "Color"; }

    cv::Mat apply(const cv::Mat& input) override {
        cv::Mat gray, result;
        cv::cvtColor(input, gray, cv::COLOR_BGR2GRAY);
        cv::cvtColor(gray, result, cv::COLOR_GRAY2BGR);
        return result;
    }
};

REGISTER_OPERATION(GrayscaleOperation)

// ----------------------------------------------------------------------------

class SaturationOperation : public ImageOperation
{
public:
    QString id() const override { return "saturation"; }
    QString displayName() const override { return "Saturation"; }
    QString category() const override { return "Color"; }

    void setValue(int value) { m_value = value; }

    cv::Mat apply(const cv::Mat& input) override {
        cv::Mat hsv, result;
        cv::cvtColor(input, hsv, cv::COLOR_BGR2HSV);

        std::vector<cv::Mat> channels;
        cv::split(hsv, channels);

        // convertTo auto-clamps to [0, 255] for CV_8U
        channels[1].convertTo(channels[1], -1, m_value / 50.0);

        cv::merge(channels, hsv);
        cv::cvtColor(hsv, result, cv::COLOR_HSV2BGR);
        return result;
    }

private:
    int m_value = 50;  // 50 = no change, 0 = desaturated, 100 = double
};

REGISTER_OPERATION(SaturationOperation)

// ----------------------------------------------------------------------------

class HueShiftOperation : public ImageOperation
{
public:
    QString id() const override { return "hue_shift"; }
    QString displayName() const override { return "Hue Shift"; }
    QString category() const override { return "Color"; }

    void setValue(int value) { m_value = value; }

    cv::Mat apply(const cv::Mat& input) override {
        cv::Mat hsv, result;
        cv::cvtColor(input, hsv, cv::COLOR_BGR2HSV);

        std::vector<cv::Mat> channels;
        cv::split(hsv, channels);

        // Shift hue with modular wrapping to [0, 179]
        for (int r = 0; r < channels[0].rows; r++) {
            uchar* row = channels[0].ptr<uchar>(r);
            for (int c = 0; c < channels[0].cols; c++) {
                int newVal = static_cast<int>(row[c]) + m_value;
                newVal = ((newVal % 180) + 180) % 180;
                row[c] = static_cast<uchar>(newVal);
            }
        }

        cv::merge(channels, hsv);
        cv::cvtColor(hsv, result, cv::COLOR_HSV2BGR);
        return result;
    }

private:
    int m_value = 0;
};

REGISTER_OPERATION(HueShiftOperation)

// ----------------------------------------------------------------------------

class BrightnessOperation : public ImageOperation
{
public:
    QString id() const override { return "brightness"; }
    QString displayName() const override { return "Brightness"; }
    QString category() const override { return "Color"; }

    void setValue(int value) { m_value = value; }

    cv::Mat apply(const cv::Mat& input) override {
        cv::Mat result;
        input.convertTo(result, -1, 1, m_value);  // Auto-clamps to [0, 255]
        return result;
    }

private:
    int m_value = 0;  // -100 to +100
};

REGISTER_OPERATION(BrightnessOperation)

// ----------------------------------------------------------------------------

class InvertOperation : public ImageOperation
{
public:
    QString id() const override { return "invert"; }
    QString displayName() const override { return "Invert Colors"; }
    QString category() const override { return "Color"; }

    cv::Mat apply(const cv::Mat& input) override {
        cv::Mat result;
        cv::bitwise_not(input, result);
        return result;
    }
};

REGISTER_OPERATION(InvertOperation)

// ----------------------------------------------------------------------------

class GradientOperation : public ImageOperation
{
public:
    QString id() const override { return "gradient"; }
    QString displayName() const override { return "Gradient Overlay"; }
    QString category() const override { return "Color"; }

    void setValue(int value) { m_value = std::max(0, std::min(value, 100)); }

    cv::Mat apply(const cv::Mat& input) override {
        cv::Mat result = input.clone();

        for (int y = 0; y < result.rows; y++) {
            double alpha = (double)y / result.rows * (m_value / 100.0);
            for (int x = 0; x < result.cols; x++) {
                cv::Vec3b& color = result.at<cv::Vec3b>(y, x);
                color[0] = static_cast<uchar>(color[0] * alpha);
                color[1] = static_cast<uchar>(color[1] * alpha);
                color[2] = static_cast<uchar>(color[2] * alpha);
            }
        }
        return result;
    }

private:
    int m_value = 50;
};

REGISTER_OPERATION(GradientOperation)
