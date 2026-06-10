#ifndef DRAGDROPLINEEDIT_H
#define DRAGDROPLINEEDIT_H

#include <QLineEdit>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>

class DragDropLineEdit : public QLineEdit
{
    Q_OBJECT

public:
    explicit DragDropLineEdit(QWidget *parent = nullptr);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
};

#endif // DRAGDROPLINEEDIT_H
