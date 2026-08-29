#pragma once

#include <opencv2/opencv.hpp>
#include <stack>
#include <QObject>
#include <QString>

// ============================================================================
// ImageDocument — Single source of truth for image state + undo/redo history
//
// All operations go through this class. It owns the current image,
// manages undo/redo stacks, and emits signals when state changes
// so the UI can update reactively.
// ============================================================================
class ImageDocument : public QObject
{
    Q_OBJECT

public:
    explicit ImageDocument(QObject* parent = nullptr);

    // Load an image from file — resets all history
    bool loadFromFile(const QString& filePath);

    // Save the current image to file
    bool saveToFile(const QString& filePath) const;

    // Get the current working image (read-only reference)
    const cv::Mat& currentImage() const { return m_image; }

    // Check if a document is loaded
    bool isLoaded() const { return !m_image.empty(); }

    // Apply an operation: saves state, modifies image, emits signal
    void applyOperation(const cv::Mat& result);

    // Undo/Redo
    bool canUndo() const { return !m_undoStack.empty(); }
    bool canRedo() const { return !m_redoStack.empty(); }
    void undo();
    void redo();

    // Get the file path of the loaded image
    QString filePath() const { return m_filePath; }

signals:
    // Emitted whenever the image changes (load, operation, undo, redo)
    void imageChanged(const cv::Mat& newImage);

    // Emitted when a new file is loaded
    void fileLoaded(const QString& filePath);

    // Emitted when undo/redo availability changes
    void undoRedoStateChanged(bool canUndo, bool canRedo);

private:
    cv::Mat m_image;
    QString m_filePath;
    std::stack<cv::Mat> m_undoStack;
    std::stack<cv::Mat> m_redoStack;

    void clearStacks();
    void emitUndoRedoState();
};
