#pragma once
#include "../core/ImageOperation.h"
#include "../core/OperationRegistry.h"
#include <opencv2/dnn.hpp>

// ============================================================================
// SuperResolutionOperation — AI image upscaling using DNN super-resolution
//
// Uses OpenCV's built-in DNN super-resolution module. Supported models:
//   - EDSR   (best quality, slowest)   — edsr_x2/x3/x4.pb
//   - ESPCN  (fastest, decent quality) — espcn_x2/x3/x4.pb
//   - FSRCNN (good balance)            — fsrcnn_x2/x3/x4.pb
//   - LapSRN (progressive upscaling)   — lapsrn_x2/x4/x8.pb
//
// Download models from:
//   https://github.com/Saafke/EDSR_Tensorflow/tree/master/models
//   https://github.com/fannymonori/TF-ESPCN/tree/master/export
//   https://github.com/Saafke/FSRCNN_Tensorflow/tree/master/models
//
// Place in: resources/models/
//
// Note: If your OpenCV was built with the dnn_superres contrib module,
// you can use cv::dnn_superres::DnnSuperResImpl for an even simpler API.
// This implementation uses the raw DNN module for broader compatibility.
// ============================================================================
class SuperResolutionOperation : public ImageOperation
{
public:
    enum ModelType { EDSR, ESPCN, FSRCNN, LapSRN };

    QString id() const override { return "ai_super_resolution"; }
    QString displayName() const override { return "AI Super Resolution"; }
    QString category() const override { return "AI"; }

    void setModelPath(const std::string& path) { m_modelPath = path; }
    void setModelType(ModelType type) { m_modelType = type; }
    void setScale(int scale) { m_scale = scale; }  // 2, 3, 4, or 8

    cv::Mat apply(const cv::Mat& input) override {
        if (m_modelPath.empty()) {
            // Fallback: use OpenCV's bicubic interpolation
            cv::Mat result;
            cv::resize(input, result,
                cv::Size(input.cols * m_scale, input.rows * m_scale),
                0, 0, cv::INTER_CUBIC);
            return result;
        }

        try {
            cv::dnn::Net net = cv::dnn::readNet(m_modelPath);
            if (net.empty()) {
                // Fallback to bicubic
                cv::Mat result;
                cv::resize(input, result,
                    cv::Size(input.cols * m_scale, input.rows * m_scale),
                    0, 0, cv::INTER_CUBIC);
                return result;
            }

            // Convert to YCbCr — SR models typically work on Y channel only
            cv::Mat ycrcb;
            cv::cvtColor(input, ycrcb, cv::COLOR_BGR2YCrCb);

            std::vector<cv::Mat> channels;
            cv::split(ycrcb, channels);

            // Prepare Y channel as float [0, 1]
            cv::Mat yChannel;
            channels[0].convertTo(yChannel, CV_32F, 1.0 / 255.0);

            // Create blob from Y channel
            cv::Mat blob = cv::dnn::blobFromImage(yChannel);

            net.setInput(blob);
            cv::Mat output = net.forward();

            // Extract upscaled Y channel
            cv::Mat upscaledY;
            if (output.dims == 4) {
                upscaledY = cv::Mat(output.size[2], output.size[3], CV_32F, output.ptr<float>());
            }
            else {
                upscaledY = output.reshape(1);
            }

            // Convert back to [0, 255]
            upscaledY *= 255.0;
            upscaledY.convertTo(upscaledY, CV_8U);

            // Upscale Cb and Cr channels with bicubic interpolation
            cv::Mat upCr, upCb;
            cv::resize(channels[1], upCr, upscaledY.size(), 0, 0, cv::INTER_CUBIC);
            cv::resize(channels[2], upCb, upscaledY.size(), 0, 0, cv::INTER_CUBIC);

            // Merge and convert back to BGR
            std::vector<cv::Mat> upChannels = { upscaledY, upCr, upCb };
            cv::Mat upYCrCb;
            cv::merge(upChannels, upYCrCb);

            cv::Mat result;
            cv::cvtColor(upYCrCb, result, cv::COLOR_YCrCb2BGR);
            return result;
        }
        catch (const cv::Exception&) {
            // Fallback to bicubic on any error
            cv::Mat result;
            cv::resize(input, result,
                cv::Size(input.cols * m_scale, input.rows * m_scale),
                0, 0, cv::INTER_CUBIC);
            return result;
        }
    }

private:
    std::string m_modelPath;
    ModelType m_modelType = FSRCNN;
    int m_scale = 2;
};

REGISTER_OPERATION(SuperResolutionOperation)
