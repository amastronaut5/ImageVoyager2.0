#pragma once
#include "../core/ImageOperation.h"
#include "../core/OperationRegistry.h"

// ============================================================================
// BlurOperation — Gaussian blur with configurable kernel size
// ============================================================================
class BlurOperation : public ImageOperation
{
public:
    QString id() const override { return "blur"; }
    QString displayName() const override { return "Gaussian Blur"; }
    QString category() const override { return "Basic"; }

    void setKernelSize(int size) { m_kernelSize = size; }

    cv::Mat apply(const cv::Mat& input) override {
        cv::Mat result;
        int k = (m_kernelSize % 2 == 0) ? m_kernelSize + 1 : m_kernelSize;
        k = std::max(1, std::min(k, 31));
        cv::GaussianBlur(input, result, cv::Size(k, k), 0);
        return result;
    }

private:
    int m_kernelSize = 5;
};

REGISTER_OPERATION(BlurOperation)
