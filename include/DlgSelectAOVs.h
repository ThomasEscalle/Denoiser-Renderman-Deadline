#ifndef DLGSELECTAOVS_H
#define DLGSELECTAOVS_H

#include <QDialog>

namespace Ui {
class DlgSelectAOVs;
}

class DlgSelectAOVs : public QDialog
{
    Q_OBJECT

public:
    explicit DlgSelectAOVs(QWidget *parent = nullptr);
    ~DlgSelectAOVs();

    QString GetCurrentFileToCheck() const;
    QString SetCurrentFileToCheck(const QString& filePath);

    /// Get the list of selected AOVs (checked items)
    QStringList GetSelectedAOVs() const;
    QStringList GetAllAOVs() const;

    /// Apply the default AOV selection rules on the current list
    void initDefaultSelectedItems() const;

    /// Clear the list and reset internal state (called from MainWindow::resetUi)
    void Reset();

    /// Init the stylesheet
    void setStyleSheet(const QString& filePath);

private slots:
    void on_btnSave_clicked();
    void on_btnUnselectAll_clicked();
    void on_btnSelectAll_clicked();

private:
    Ui::DlgSelectAOVs *ui;
    QString currentFileToCheck = "";
};

#endif // DLGSELECTAOVS_H
