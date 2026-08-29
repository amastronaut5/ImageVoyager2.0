#pragma once
#include "../core/ImageOperation.h"
#include "../core/OperationRegistry.h"

// ============================================================================
// AutoEnhanceOperation — Smart auto-enhancement using histogram analysis + CLAHE
//
// No AI model needed! Uses purely algorithmic techniques:
//   1. CLAHE (Contrast Limited Adaptive Histogram Equalization) for contrast
//   2. Auto white-balance via gray world assumption
//   3. Subtle saturation boost
// ============================================================================
class AutoEnhanceOperation : public ImageOperation
{
public:
    QString id() const override { return "ai_auto_enhance"; }
    QString displayName() const override { return "Smart Auto-Enhance"; }
    QString category() const override { return "AI"; }

    void setStrength(double strength) { m_strength = std::max(0.0, std::min(strength, 1.0)); }

    cv::Mat apply(const cv::Mat& input) override {
        cv::Mat result = input.clone();

        // Step 1: CLAHE for adaptive contrast enhancement
        result = applyCLAHE(result);

        // Step 2: Auto white-balance (Gray World assumption)
        result = autoWhiteBalance(result);

        // Step 3: Subtle saturation boost
        result = boostSaturation(result, 1.15);

        // Blend with original based on strength
        cv::Mat blended;
        cv::addWeighted(input, 1.0 - m_strength, result, m_strength, 0, blended);
        return blended;
    }

private:
    double m_strength = 0.8;

    cv::Mat applyCLAHE(const cv::Mat& input) {
        cv::Mat lab;
        cv::cvtColor(input, lab, cv::COLOR_BGR2Lab);

        std::vector<cv::Mat> channels;
        cv::split(lab, channels);

        // Apply CLAHE to the L (lightness) channel only
        cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE(2.0, cv::Size(8, 8));
        clahe->apply(channels[0], channels[0]);

        cv::merge(channels, lab);

        cv::Mat result;
        cv::cvtColor(lab, result, cv::COLOR_Lab2BGR);
        return result;
    }

    cv::Mat autoWhiteBalance(const cv::Mat& input) {
        // Gray World assumption: average color should be gray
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

    cv::Mat boostSaturation(const cv::Mat& input, double factor) {
        cv::Mat hsv;
        cv::cvtColor(input, hsv, cv::COLOR_BGR2HSV);

        std::vector<cv::Mat> channels;
        cv::split(hsv, channels);
        channels[1].convertTo(channels[1], -1, factor);  // Auto-clamps to [0, 255]
        cv::merge(channels, hsv);

        cv::Mat result;
        cv::cvtColor(hsv, result, cv::COLOR_HSV2BGR);
        return result;
    }
};

REGISTER_OPERATION(AutoEnhanceOperation)
