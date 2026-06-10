#include "DragDropLineEdit.h"
#include <QUrl>

DragDropLineEdit::DragDropLineEdit(QWidget *parent)
    : QLineEdit(parent)
{
    setAcceptDrops(true);
}

void DragDropLineEdit::dragEnterEvent(QDragEnterEvent *event)
{
    // Accept the drag if it contains URLs (files)
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void DragDropLineEdit::dropEvent(QDropEvent *event)
{
    // Get the first file from the dropped URLs
    const QMimeData *mimeData = event->mimeData();
    
    if (mimeData->hasUrls()) {
        QList<QUrl> urlList = mimeData->urls();
        if (!urlList.isEmpty()) {
            // Get the local file path from the first URL
            QString filePath = urlList.first().toLocalFile();
            setText(filePath);
            event->acceptProposedAction();
        }
    } else {
        event->ignore();
    }
}
