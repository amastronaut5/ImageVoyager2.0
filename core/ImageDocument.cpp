#include "ImageDocument.h"
#include <QFileInfo>

ImageDocument::ImageDocument(QObject* parent)
    : QObject(parent)
{
}

bool ImageDocument::loadFromFile(const QString& filePath)
{
    cv::Mat loaded = cv::imread(filePath.toStdString());
    if (loaded.empty()) {
        return false;
    }

    m_image = loaded;
    m_filePath = filePath;
    clearStacks();

    emit fileLoaded(filePath);
    emit imageChanged(m_image);
    emitUndoRedoState();
    return true;
}

bool ImageDocument::saveToFile(const QString& filePath) const
{
    if (m_image.empty()) {
        return false;
    }
    return cv::imwrite(filePath.toStdString(), m_image);
}

void ImageDocument::applyOperation(const cv::Mat& result)
{
    if (result.empty()) return;

    // Save current state for undo
    m_undoStack.push(m_image.clone());

    // Clear redo stack (new operation invalidates the redo history)
    while (!m_redoStack.empty()) m_redoStack.pop();

    m_image = result.clone();

    emit imageChanged(m_image);
    emitUndoRedoState();
}

void ImageDocument::undo()
{
    if (m_undoStack.empty()) return;

    m_redoStack.push(m_image.clone());
    m_image = m_undoStack.top().clone();
    m_undoStack.pop();

    emit imageChanged(m_image);
    emitUndoRedoState();
}

void ImageDocument::redo()
{
    if (m_redoStack.empty()) return;

    m_undoStack.push(m_image.clone());
    m_image = m_redoStack.top().clone();
    m_redoStack.pop();

    emit imageChanged(m_image);
    emitUndoRedoState();
}

void ImageDocument::clearStacks()
{
    while (!m_undoStack.empty()) m_undoStack.pop();
    while (!m_redoStack.empty()) m_redoStack.pop();
}

void ImageDocument::emitUndoRedoState()
{
    emit undoRedoStateChanged(!m_undoStack.empty(), !m_redoStack.empty());
}
