#pragma once
#include "../core/ImageOperation.h"
#include "../core/OperationRegistry.h"
#include <opencv2/dnn.hpp>

// ============================================================================
// ObjectDetectionOperation — AI object detection using YOLOv4-tiny (ONNX)
//
// Detects objects in the image and draws labeled bounding boxes.
// Can also be used for selective editing (apply effects to detected regions).
//
// Model: YOLOv4-tiny (~25MB)
//   - Download .cfg:     https://github.com/AlexeyAB/darknet/blob/master/cfg/yolov4-tiny.cfg
//   - Download .weights: https://github.com/AlexeyAB/darknet/releases (yolov4-tiny.weights)
//   - Download labels:   https://github.com/pjreddie/darknet/blob/master/data/coco.names
//
// Place in: resources/models/yolov4-tiny.cfg, yolov4-tiny.weights, coco.names
// ============================================================================
class ObjectDetectionOperation : public ImageOperation
{
public:
    QString id() const override { return "ai_object_detection"; }
    QString displayName() const override { return "AI Object Detection"; }
    QString category() const override { return "AI"; }

    void setModelPaths(const std::string& cfgPath, const std::string& weightsPath) {
        m_cfgPath = cfgPath;
        m_weightsPath = weightsPath;
    }

    void setClassNamesPath(const std::string& path) { m_classNamesPath = path; }
    void setConfidenceThreshold(float threshold) { m_confThreshold = threshold; }
    void setNMSThreshold(float threshold) { m_nmsThreshold = threshold; }

    cv::Mat apply(const cv::Mat& input) override {
        if (m_cfgPath.empty() || m_weightsPath.empty()) {
            return input.clone();
        }

        try {
            // Load YOLO model
            cv::dnn::Net net = cv::dnn::readNetFromDarknet(m_cfgPath, m_weightsPath);
            net.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
            net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);

            // Load class names
            std::vector<std::string> classNames = loadClassNames();

            // Prepare input blob
            cv::Mat blob = cv::dnn::blobFromImage(input, 1.0 / 255.0,
                cv::Size(416, 416), cv::Scalar(), true, false);
            net.setInput(blob);

            // Get output layer names
            std::vector<cv::String> outLayerNames = net.getUnconnectedOutLayersNames();

            // Forward pass
            std::vector<cv::Mat> outputs;
            net.forward(outputs, outLayerNames);

            // Parse detections
            cv::Mat result = input.clone();
            std::vector<int> classIds;
            std::vector<float> confidences;
            std::vector<cv::Rect> boxes;

            for (const auto& output : outputs) {
                for (int i = 0; i < output.rows; i++) {
                    const float* data = output.ptr<float>(i);

                    // Skip the first 5 values (x, y, w, h, objectness)
                    cv::Mat scores = output.row(i).colRange(5, output.cols);
                    cv::Point classIdPoint;
                    double confidence;
                    cv::minMaxLoc(scores, nullptr, &confidence, nullptr, &classIdPoint);

                    if (confidence > m_confThreshold) {
                        int centerX = static_cast<int>(data[0] * input.cols);
                        int centerY = static_cast<int>(data[1] * input.rows);
                        int width = static_cast<int>(data[2] * input.cols);
                        int height = static_cast<int>(data[3] * input.rows);
                        int left = centerX - width / 2;
                        int top = centerY - height / 2;

                        classIds.push_back(classIdPoint.x);
                        confidences.push_back(static_cast<float>(confidence));
                        boxes.push_back(cv::Rect(left, top, width, height));
                    }
                }
            }

            // Non-Maximum Suppression to remove overlapping boxes
            std::vector<int> indices;
            cv::dnn::NMSBoxes(boxes, confidences, m_confThreshold, m_nmsThreshold, indices);

            // Draw bounding boxes and labels
            for (int idx : indices) {
                cv::Rect box = boxes[idx];
                drawPrediction(result, classIds[idx], confidences[idx], box, classNames);
            }

            return result;
        }
        catch (const cv::Exception&) {
            return input.clone();
        }
    }

private:
    std::string m_cfgPath;
    std::string m_weightsPath;
    std::string m_classNamesPath;
    float m_confThreshold = 0.5f;
    float m_nmsThreshold = 0.4f;

    std::vector<std::string> loadClassNames() {
        std::vector<std::string> names;
        if (m_classNamesPath.empty()) return names;

        std::ifstream file(m_classNamesPath);
        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty()) {
                names.push_back(line);
            }
        }
        return names;
    }

    void drawPrediction(cv::Mat& frame, int classId, float conf,
                        const cv::Rect& box, const std::vector<std::string>& classNames)
    {
        // Vibrant color per class (deterministic from class ID)
        cv::Scalar color = cv::Scalar(
            (classId * 67 + 100) % 256,
            (classId * 137 + 50) % 256,
            (classId * 37 + 200) % 256
        );

        // Draw box with rounded appearance (thick outline)
        cv::rectangle(frame, box, color, 2);

        // Prepare label
        std::string label;
        if (classId < static_cast<int>(classNames.size())) {
            label = classNames[classId];
        }
        else {
            label = "Object";
        }
        label += " " + std::to_string(static_cast<int>(conf * 100)) + "%";

        // Draw label background
        int baseLine = 0;
        cv::Size labelSize = cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX, 0.5, 1, &baseLine);
        int top = std::max(box.y, labelSize.height);

        cv::rectangle(frame,
            cv::Point(box.x, top - labelSize.height - 6),
            cv::Point(box.x + labelSize.width + 4, top),
            color, cv::FILLED);

        // Draw label text
        cv::putText(frame, label,
            cv::Point(box.x + 2, top - 4),
            cv::FONT_HERSHEY_SIMPLEX, 0.5,
            cv::Scalar(255, 255, 255), 1);
    }
};

REGISTER_OPERATION(ObjectDetectionOperation)
