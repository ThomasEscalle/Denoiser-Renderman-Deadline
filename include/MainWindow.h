#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "DlgSelectAOVs.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

public:

    /// Start the denoising job
    QString Denoise();
    /// Check if the inputs are valid before to start the denoising job
    QString ValidateInputs() const;

private:
    /// Resolve the output folder based on the user input, and the user output (relative or absolute path)
    QString ResolveOutputFolder() const;

    /// Get all the files that corresponds to the files given
    QStringList GetInputFiles() const;

    /// Convert the
    QStringList FrameRangeToFrameList(const QString& list) const;

public:
    /// Init the stylesheet
    void setStyleSheet(const QString& filePath);

    /// Reset the settings
    void resetUi();

private slots:
    /// Click on the "Browse" button from the input field
    void on_pbBrowseInput_clicked();
    /// Click on the "Browse" button from the output field
    void on_pbBrowseOutput_clicked();
    /// Ckick on the "Denoise" button
    void on_btnDenoise_clicked();
    /// When the current index of the combo box (frame mode)
    void on_cbFrames_currentIndexChanged(int index);
    /// When the select aovs button is clicked
    void on_pushButton_clicked();
    /// When the close button is clicked
    void on_pushButton_2_clicked();
    /// When the input file line edit changed
    void on_leInput_textChanged(const QString &arg1);
    /// When we click on the button to reset the ui
    void on_pbReset_clicked();
    /// When we click on the button to get help
    void on_btnHelp_clicked();

public slots:

    /// Enable or not the AOV selection button
    void enableSelectAOVsButton(const bool& isEnabled);

private:
    Ui::MainWindow *ui;
    DlgSelectAOVs *dlgSelectAOVs = nullptr;
};
#endif // MAINWINDOW_H
