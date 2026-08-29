#pragma once
#include "../core/ImageOperation.h"
#include "../core/OperationRegistry.h"

// ============================================================================
// FlipOperation — Horizontal or vertical flip
// ============================================================================
class FlipOperation : public ImageOperation
{
public:
    enum FlipDirection { Horizontal = 1, Vertical = 0 };

    QString id() const override { return "flip"; }
    QString displayName() const override { return "Flip"; }
    QString category() const override { return "Basic"; }

    void setDirection(FlipDirection dir) { m_direction = dir; }

    cv::Mat apply(const cv::Mat& input) override {
        cv::Mat result;
        cv::flip(input, result, static_cast<int>(m_direction));
        return result;
    }

private:
    FlipDirection m_direction = Horizontal;
};

REGISTER_OPERATION(FlipOperation)
