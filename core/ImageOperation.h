#pragma once

#include <opencv2/opencv.hpp>
#include <QString>
#include <memory>

// ============================================================================
// ImageOperation — Abstract base class for all image operations (Command Pattern)
//
// Every operation (blur, crop, flip, AI features, etc.) implements this.
// The OperationRegistry discovers them automatically, and ImageDocument
// uses them for undo/redo via apply() and the stored before-state.
// ============================================================================
class ImageOperation
{
public:
    virtual ~ImageOperation() = default;

    // Unique identifier for this operation type (e.g., "blur", "ai_background_removal")
    virtual QString id() const = 0;

    // Human-readable name shown in UI (e.g., "Gaussian Blur", "AI Background Removal")
    virtual QString displayName() const = 0;

    // Category for grouping in UI (e.g., "Basic", "Color", "AI")
    virtual QString category() const = 0;

    // Apply the operation to the input image and return the result.
    // Parameters are set on the operation instance before calling apply().
    virtual cv::Mat apply(const cv::Mat& input) = 0;
};

// Convenience alias
using ImageOperationPtr = std::shared_ptr<ImageOperation>;
