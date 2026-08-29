#pragma once
#include "../core/ImageOperation.h"
#include "../core/OperationRegistry.h"

// ============================================================================
// CropOperation — Center-crop to specified dimensions
// ============================================================================
class CropOperation : public ImageOperation
{
public:
    QString id() const override { return "crop"; }
    QString displayName() const override { return "Center Crop"; }
    QString category() const override { return "Basic"; }

    void setDimensions(int width, int height) {
        m_width = width;
        m_height = height;
    }

    // Returns empty Mat if dimensions are invalid
    cv::Mat apply(const cv::Mat& input) override {
        if (m_width <= 0 || m_height <= 0 ||
            m_width > input.cols || m_height > input.rows) {
            return cv::Mat();  // Invalid — caller should check
        }

        int x = (input.cols - m_width) / 2;
        int y = (input.rows - m_height) / 2;
        cv::Rect region(x, y, m_width, m_height);
        return input(region).clone();
    }

private:
    int m_width = 0;
    int m_height = 0;
};

REGISTER_OPERATION(CropOperation)
