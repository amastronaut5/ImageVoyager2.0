#pragma once
#include "../core/ImageOperation.h"
#include "../core/OperationRegistry.h"
#include <opencv2/dnn.hpp>

// ============================================================================
// StyleTransferOperation — Neural style transfer using pre-trained models
//
// Applies artistic styles (Starry Night, Mosaic, Candy, etc.) to images.
//
// Models: Pre-trained Torch .t7 models (~7MB each)
// Download: https://github.com/jcjohnson/fast-neural-style/tree/master/models
// Place in: resources/models/style_*.t7
//
// Available styles (download separately):
//   - style_candy.t7
//   - style_mosaic.t7
//   - style_starry_night.t7
//   - style_feathers.t7
//   - style_the_scream.t7
//   - style_udnie.t7
// ============================================================================
class StyleTransferOperation : public ImageOperation
{
public:
    QString id() const override { return "ai_style_transfer"; }
    QString displayName() const override { return "Neural Style Transfer"; }
    QString category() const override { return "AI"; }

    void setModelPath(const std::string& path) { m_modelPath = path; }

    // Blend strength: 0.0 = original, 1.0 = fully styled
    void setBlendStrength(double strength) {
        m_blendStrength = std::max(0.0, std::min(strength, 1.0));
    }

    cv::Mat apply(const cv::Mat& input) override {
        if (m_modelPath.empty()) {
            return input.clone();
        }

        try {
            cv::dnn::Net net = cv::dnn::readNetFromTorch(m_modelPath);
            if (net.empty()) return input.clone();

            // Preprocess: the style transfer models expect BGR input
            cv::Mat blob = cv::dnn::blobFromImage(input, 1.0,
                cv::Size(input.cols, input.rows),
                cv::Scalar(103.939, 116.779, 123.680),  // ImageNet mean
                false, false);

            net.setInput(blob);
            cv::Mat output = net.forward();

            // Post-process: reshape from [1, 3, H, W] to [H, W, 3]
            cv::Mat styled = cv::Mat(output.size[2], output.size[3], CV_32FC3, output.ptr<float>());

            // Normalize to [0, 255]
            cv::normalize(styled, styled, 0, 255, cv::NORM_MINMAX);
            styled.convertTo(styled, CV_8UC3);

            // Resize to match original if dimensions differ
            if (styled.size() != input.size()) {
                cv::resize(styled, styled, input.size());
            }

            // Blend styled result with original
            cv::Mat result;
            cv::addWeighted(input, 1.0 - m_blendStrength, styled, m_blendStrength, 0, result);
            return result;
        }
        catch (const cv::Exception&) {
            return input.clone();
        }
    }

private:
    std::string m_modelPath;
    double m_blendStrength = 0.8;
};

REGISTER_OPERATION(StyleTransferOperation)
