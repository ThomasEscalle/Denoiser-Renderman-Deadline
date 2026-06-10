#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QFileDialog>
#include <QDebug>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>


#include "DeadlineHelper.h"
#include "RendermanHelper.h"
#include "DlgHelp.h"


/*
C:\Program Files\Pixar\RenderManProServer-26.3\bin>denoise_batch.exe
usage: denoise_batch [-h] [--debug] [--debug-output DEBUG_OUTPUT]
                     [-a ASYMMETRY] [-o OUTPUT] [-cf] [-f] [-j] [-dr] [-p]
                     [--specular SPECULAR] [--diffuse DIFFUSE]
                     [--albedo ALBEDO] [--irradiance IRRADIANCE]
                     [--alpha ALPHA] [--color COLOR]
                     [--frame-include FRAME_INCLUDE]
                     [--frame-exclude FRAME_EXCLUDE] [--clean-alpha]
                     [--tiles TILES TILES] [-t] [-v]
                     files [files ...]
denoise_batch: error: the following arguments are required: files

*/



/*
Plugin=CommandLine
Name={jobName}
Comment={comment}
Department={department}
Pool={pool}
SecondaryPool={secondarypool}
Group={group}
Priority={priority}
TaskTimeoutMinutes={task_timeout}
EnableAutoTimeout=0
ConcurrentTasks={concurrentTasks}
LimitConcurrentTasksToNumberOfCpus=1
OnJobComplete=Nothing
IsFrameDependent=1
Frames={frames}
ChunkSize={framesPerTask}
*/

/*
Arguments="\\minerva\3d5_2526\04_UPTIGHT\06_Resources\Artistes\ThomasE\display64.exe"
Executable=\\minerva\3d5_2526\04_UPTIGHT\06_Resources\Artistes\ThomasE\display64.exe
Shell=cmd
ShellExecute=True
SingleFramesOnly=False
StartupDirectory=\\minerva\3d5_2526\04_UPTIGHT\06_Resources\Artistes\ThomasE
*/



MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowTitle("Deadline RM Denoiser");
    setWindowIcon(QIcon("://rc/icon.png"));

    ui->leOutput->setText("../denoised");

    ui->leFrameRange->setVisible(false);
    ui->labelFrameRange->setVisible(false);

    ui->btnDenoise->setIcon(QIcon(":/rc/launch.png"));
    ui->pushButton_2->setVisible(false);

    /// Initialize the AOV selection dialog
    dlgSelectAOVs = new DlgSelectAOVs(this);

    ui->leDepartment->setText("Denoise");

    /// Initialise the deadline command 
    QString path = DeadlineHelper::GetDeadlineCommandPath();

    /// If the path is empty, it means there was an issue finding the Deadline command executable, so we can show a warning message to the user
    if (path.isEmpty()) {
        QMessageBox::warning(this, "Deadline Not Found", "Could not find the Deadline command executable. Please ensure Deadline is installed and the DEADLINE_PATH environment variable is set correctly.");
    }
    qDebug() << "Deadline command path: " << path;



    /// Get the list of Deadline pools and populate the combo box
    QStringList pools = DeadlineHelper::GetDeadlinePools();
    ui->cbSecondaryPool->addItem("");
    ui->cbPools->addItems(pools);
    ui->cbSecondaryPool->addItems(pools);
    
    this->enableSelectAOVsButton(false); // <-- Disable the button by default, so that

    this->setStyleSheet("://rc/MaterialDark.qss");
}




MainWindow::~MainWindow()
{
    delete ui;
}

QString MainWindow::Denoise()
{
    qDebug() << "Denoise !";

    QString validationMessage = ValidateInputs();
    if (!validationMessage.toLower().contains("success")) {
        return validationMessage;
    }

    qDebug() << "----------";

    QString outputFolder = ResolveOutputFolder();
    qDebug() << "Output folder : " << outputFolder;

    QString inputFile = ui->leInput->text().trimmed();
    qDebug() << "Input file : " << inputFile;

    QStringList selectedAOVs = dlgSelectAOVs->GetSelectedAOVs();
    if (selectedAOVs.isEmpty()) {
        return "Error: No AOVs selected for denoising. Please select at least one AOV.";
    }
    qDebug() << "Selected AOVs:" << selectedAOVs;

    QString denoiseBatchExe = "%RMANTREE%bin/denoise_batch.exe";
    qDebug() << "Denoise batch executable:" << denoiseBatchExe;

    QFileInfo inputFileInfo(inputFile);
    QString inputDir = inputFileInfo.absolutePath();
    QString inputFileName = inputFileInfo.fileName();

    double asymmetry = ui->sbAsymetry->value();

    // Detect frame number in filename (e.g. "scene.0001.exr" -> captures "0001")
    QRegularExpression frameRegex(".*\\.(\\d{4,})\\.");
    QRegularExpressionMatch match = frameRegex.match(inputFileName);

    QString framePattern = inputFileName;
    QString frames = "";
    int frameLength = 4;
    QString framePadding = "";

    if (match.hasMatch()) {
        int captureStart = match.capturedStart(1);
        int captureLen   = match.capturedLength(1);
        QString frameNumber = match.captured(1);
        frameLength  = frameNumber.length();
        framePadding = QString("<STARTFRAME\%%1>").arg(frameLength);

        // Replace frame number at its exact position to avoid false replacements
        framePattern.replace(captureStart, captureLen, framePadding);

        if (ui->cbFrames->currentIndex() == 1) {
            // Custom range
            frames = ui->leFrameRange->text().trimmed();
            if (frames.isEmpty()) {
                frames = frameNumber;
            }
        } else {
            // All frames: scan directory for files that belong to the same sequence
            QString wildcardPattern = inputFileName;
            wildcardPattern.replace(captureStart, captureLen, "*");
            QStringList filesInDir = QDir(inputDir).entryList(
                QStringList() << wildcardPattern, QDir::Files);

            int minFrame = -1, maxFrame = -1;
            bool foundAny = false;
            for (const QString& fileName : filesInDir) {
                QRegularExpressionMatch fm = frameRegex.match(fileName);
                if (fm.hasMatch()) {
                    int f = fm.captured(1).toInt();
                    if (!foundAny || f < minFrame) minFrame = f;
                    if (!foundAny || f > maxFrame) maxFrame = f;
                    foundAny = true;
                }
            }

            if (foundAny) {
                frames = (minFrame == maxFrame)
                    ? QString::number(minFrame)
                    : QString("%1-%2").arg(minFrame).arg(maxFrame);
            } else {
                frames = frameNumber;  // Fallback to the current frame
            }
        }
    }

    if (frames.isEmpty()) {
        frames = "0";
    }

    QString inputPattern = QDir(inputDir).filePath(framePattern);
    QString frameHash    = QString(frameLength, '#');

    QString sourceFile = inputPattern;
    if (!framePadding.isEmpty()) {
        sourceFile.replace(framePadding, frameHash);
    }

    qDebug() << "Source file pattern:" << sourceFile;
    qDebug() << "Frames:" << frames;

    // Deadline job settings
    QString jobName       = ui->leJobName->text().trimmed();
    QString comment       = ui->leComment->text().trimmed();
    QString department    = ui->leDepartment->text().trimmed();
    QString pool          = ui->cbPools->currentText();
    QString secondaryPool = ui->cbSecondaryPool->currentText();
    QString deadlineGroup = "";
    int     priority      = ui->sbPriority->value();

    // Categorize selected AOVs into denoise pass groups (same logic as RendermanHelper)
    QStringList aovs_alpha, aovs_diffuse, aovs_specular, aovs_normal, aovs_beauty;
    for (const QString& aov : selectedAOVs) {
        if (aov.contains("alpha", Qt::CaseInsensitive)
            || aov.contains("opacity", Qt::CaseInsensitive)
            || aov.contains("transmission", Qt::CaseInsensitive)
            || aov.toLower() == "a") {
            aovs_alpha.append(aov);
        } else if (aov.contains("specular", Qt::CaseInsensitive)) {
            aovs_specular.append(aov);
        } else if (aov.contains("diffuse", Qt::CaseInsensitive)
                   || aov.contains("subsurface", Qt::CaseInsensitive)) {
            aovs_diffuse.append(aov);
        } else if (aov.contains("normal", Qt::CaseInsensitive)) {
            aovs_normal.append(aov);
        } else {
            aovs_beauty.append(aov);
        }
    }

    // Build ordered list of (groupName, AOVs) — one Deadline job will be created per entry
    QList<QPair<QString, QStringList>> aovGroups;
    if (!aovs_alpha.isEmpty())    aovGroups.append(QPair<QString,QStringList>("alpha",    aovs_alpha));
    if (!aovs_diffuse.isEmpty())  aovGroups.append(QPair<QString,QStringList>("diffuse",  aovs_diffuse));
    if (!aovs_specular.isEmpty()) aovGroups.append(QPair<QString,QStringList>("specular", aovs_specular));
    if (!aovs_normal.isEmpty())   aovGroups.append(QPair<QString,QStringList>("normal",   aovs_normal));
    if (!aovs_beauty.isEmpty())   aovGroups.append(QPair<QString,QStringList>("beauty",   aovs_beauty));

    int submittedJobs = 0;
    QStringList errors;




    // Each AOV group writes to its own subfolder to avoid write conflicts
    QString groupOutputFolder = outputFolder;

    QString targetFile = QDir(groupOutputFolder).filePath(
        inputFileInfo.baseName() + "_denoised." + frameHash + ".exr");

    // One JSON settings file per AOV group, covering all frames
    QString jsonPath = QDir(outputFolder).filePath(
        inputFileInfo.baseName() + "_SETTINGS.json");

    QString jsonSettingsPath = RendermanHelper::CreateJsonSettingsFile(
        jsonPath,
        selectedAOVs,
        dlgSelectAOVs->GetAllAOVs(),
        sourceFile,
        targetFile,
        frames,
        asymmetry,
        ""
        );



    QString frameRange = "0";

    QString JsonFilePath = QDir(outputFolder).filePath( inputFileInfo.baseName() + "_SETTINGS.json");

    // Submit one Deadline job for this AOV group (single task that runs denoise_batch over all frames)
    QString JobInfoFile = DeadlineHelper::CreateJobInfoFile(
        jobName, comment, department, pool, secondaryPool,
        deadlineGroup, priority, frameRange, 1);

    if (JobInfoFile.isEmpty()) {
        errors.append("Failed to create job info file for: " + jobName);
    }

    QString PluginInfoFile = DeadlineHelper::CreatePluginInfoFile(
        denoiseBatchExe,
        QString("\"%1\" --json \"%2\"").arg(denoiseBatchExe).arg(JsonFilePath),
        outputFolder);

    if (PluginInfoFile.isEmpty()) {
        QFile::remove(JobInfoFile);
        errors.append("Failed to create plugin info file for: " + jobName);
    }

    QString submissionResult = DeadlineHelper::SubmitJob(JobInfoFile, PluginInfoFile);
    QFile::remove(JobInfoFile);
    QFile::remove(PluginInfoFile);

    if (submissionResult.toLower().contains("success")) {
        submittedJobs++;
        qDebug() << "Successfully submitted job for" << jobName;
    } else {
        errors.append("Submission error for " + jobName + ": " + submissionResult);
    }






    if (submittedJobs == 0) {
        return "Error: No jobs were submitted." +
               (errors.isEmpty() ? QString() : " " + errors.join("; "));
    }
    if (!errors.isEmpty()) {
        return "Warning: " + QString::number(submittedJobs) +
               " job(s) submitted with errors: " + errors.join("; ");
    }
    return "Success: " + QString::number(submittedJobs) + " job(s) submitted to Deadline!";


}











QString MainWindow::ValidateInputs() const
{
    QString inputFilePath = ui->leInput->text().trimmed();
    if (inputFilePath.isEmpty()) {
        return "Input file path cannot be empty.";
    }

    QFileInfo inputFileInfo(inputFilePath);
    if (!inputFileInfo.exists()) {
        return "The specified input file does not exist.";
    }

    /// If the input is not a exr
    if (!QFileInfo(inputFilePath).suffix().compare("exr", Qt::CaseInsensitive) == 0) {
        return "The specified input file is not an EXR file.";
    }

    QString ResolvedOutputFolder = ResolveOutputFolder();
    if(!QDir(ResolvedOutputFolder).exists()) {
        return "The specified output folder does not exist and could not be created.";
    }


    if(ui->leJobName->text().trimmed().isEmpty()) {
        return "Job name cannot be empty.";
    }

    // Check if at least one AOV is selected
    QStringList selectedAOVs = dlgSelectAOVs->GetSelectedAOVs();
    if (selectedAOVs.isEmpty()) {
        return "No AOVs selected for denoising. Please select at least one AOV.";
    }

    // Additional validation for frame range if needed

    return "Success";
}

QString MainWindow::ResolveOutputFolder() const
{
    QString outputPath = ui->leOutput->text().trimmed();

    if (outputPath.isEmpty()) {
        return "Output path cannot be empty.";
    }

    // If the path is absolute, and it exists, return it
    if (QDir::isAbsolutePath(outputPath)) {
        if (QDir(outputPath).exists()) {
            return outputPath;
        } else {
            /// Try to create the output directory if it doesn't exist
            QDir dir(outputPath);
            if (!dir.exists()) {
                if (!QDir().mkpath(dir.absolutePath())) {
                    return "Failed to create output directory: " + dir.absolutePath();
                }
            }

            return outputPath;
        }
    }

    // If the path is relative, resolve it against the directory of the input file
    QString inputFilePath = ui->leInput->text().trimmed();
    if (inputFilePath.isEmpty()) {
        return "Input file path cannot be empty.";
    }

    QFileInfo inputFileInfo(inputFilePath);
    if (!inputFileInfo.exists()) {
        return "The specified input file does not exist.";
    }

    QString inputDir = inputFileInfo.absolutePath();

    outputPath = QDir(inputDir).filePath(outputPath);

    /// Try to create the output directory if it doesn't exist
    QDir dir(outputPath);
    if (!dir.exists()) {
        if (!QDir().mkpath(dir.absolutePath())) {
            return "Failed to create output directory: " + dir.absolutePath();
        }
    }

    return QDir(outputPath).absolutePath();
}

/// Convert a frame range string (e.g., "1-10,15,20-25") to a list of individual frames (e.g., ["1", "2", ..., "10", "15", "20", ..., "25"])
QStringList MainWindow::FrameRangeToFrameList(const QString &list) const
{
    QStringList frames;

    QStringList parts = list.split(",");
    for (const QString& part : parts) {
        if (part.contains("-")) {
            QStringList rangeParts = part.split("-");
            if (rangeParts.size() == 2) {
                bool ok1, ok2;
                int start = rangeParts[0].toInt(&ok1);
                int end = rangeParts[1].toInt(&ok2);
                if (ok1 && ok2 && start <= end) {
                    for (int i = start; i <= end; ++i) {
                        frames.append(QString::number(i));
                    }
                }
            }
        } else {
            bool ok;
            int frame = part.toInt(&ok);
            if (ok) {
                frames.append(QString::number(frame));
            }
        }
    }

    return frames;

}

void MainWindow::setStyleSheet(const QString &filePath)
{
    QFile file(filePath);
    if (file.open(QFile::ReadOnly)) {
        QString styleSheet = QLatin1String(file.readAll());
        qApp->setStyleSheet(styleSheet);
        file.close();
    } else {
        qWarning() << "Unable to open stylesheet file:" << filePath;
    }
}

void MainWindow::resetUi()
{
    // ── Fichiers ────────────────────────────────────────────────────
    ui->leInput->clear();
    ui->leOutput->setText("../denoised");

    // ── Paramètres de débruitage ────────────────────────────────────
    ui->cbFrames->setCurrentIndex(0);          // "All Frames"
    ui->leFrameRange->setText("0-1");
    ui->leFrameRange->setVisible(false);
    ui->labelFrameRange->setVisible(false);

    ui->cbCrossFrameDenoising->setChecked(true);
    ui->cbFlow->setChecked(false);
    ui->sbAsymetry->setValue(0);

    // ── AOVs ────────────────────────────────────────────────────────
    // Vider la sélection et désactiver le bouton tant qu'aucun fichier n'est chargé
    if (dlgSelectAOVs) {
        dlgSelectAOVs->Reset();
    }
    ui->pushButton->setEnabled(false);

    // ── Deadline ────────────────────────────────────────────────────
    ui->leJobName->clear();
    ui->leComment->clear();
    ui->leDepartment->setText("Denoise");

    if (ui->cbPools->count() > 0)
        ui->cbPools->setCurrentIndex(0);
    if (ui->cbSecondaryPool->count() > 0)
        ui->cbSecondaryPool->setCurrentIndex(0);

    ui->sbPriority->setValue(50);
    ui->sbTaskTimeout->setValue(50);
    ui->sbConcurentTasks->setValue(0);
}

void MainWindow::on_pbBrowseInput_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Select first EXR file"), "", tr("EXR Files (*.exr)"));
    if (!fileName.isEmpty()) {
        ui->leInput->setText(fileName);
    }
}


void MainWindow::on_pbBrowseOutput_clicked()
{
    QString outputDirectory = QFileDialog::getExistingDirectory(this, tr("Select output directory"), "");
    if (!outputDirectory.isEmpty()) {
        ui->leOutput->setText(outputDirectory);
    }
}


void MainWindow::on_btnDenoise_clicked()
{
    QString returnMessage = Denoise();

    if(returnMessage.toLower().contains("success")) {
        QMessageBox::information(this, "Success" , "Sucessfully launched the denoising process !");
    }
    else {
        QMessageBox::warning(this, "Error" , returnMessage);
        qDebug()<< "ERROR : " << returnMessage;
    }
}


void MainWindow::on_cbFrames_currentIndexChanged(int index)
{
    qDebug() << "Frame selection changed, index : " << index;
    if(index == 1) {
        ui->leFrameRange->setVisible(true);
        ui->labelFrameRange->setVisible(true);
    }
    else {
        ui->leFrameRange->setVisible(false);
        ui->labelFrameRange->setVisible(false);
    }
}

/// When we want to select AOVs
void MainWindow::on_pushButton_clicked()
{
    if (!dlgSelectAOVs) {
        dlgSelectAOVs = new DlgSelectAOVs(this);
    }

    QString inputFilePath = ui->leInput->text().trimmed();
    if (inputFilePath.isEmpty()) {
        QMessageBox::warning(this, "Input File Missing", "Please specify an input file before selecting AOVs.");
        return;
    }
    if(!QFileInfo::exists(inputFilePath)) {
        QMessageBox::warning(this, "Input File Not Found", "The specified input file does not exist. Please check the path and try again.");
        return;
    }

    if(!QFileInfo(inputFilePath).suffix().compare("exr", Qt::CaseInsensitive) == 0) {
        QMessageBox::warning(this, "Invalid Input File", "The specified input file is not an EXR file. Please select a valid EXR file and try again.");
        return;
    }

    if(dlgSelectAOVs->GetCurrentFileToCheck() != inputFilePath) {
        /// Make sure the input file is set correctly
        dlgSelectAOVs->SetCurrentFileToCheck(inputFilePath);
    }

    dlgSelectAOVs->exec();
}


void MainWindow::on_pushButton_2_clicked()
{
    close();
}


void MainWindow::on_leInput_textChanged(const QString &arg1)
{

    QString inputFilePath = ui->leInput->text().trimmed();
    if (inputFilePath.isEmpty()) {
        this->enableSelectAOVsButton(false);
        return;
    }
    if(!QFileInfo::exists(inputFilePath)) {
        this->enableSelectAOVsButton(false);
        return;
    }
    if(!QFileInfo(inputFilePath).suffix().compare("exr", Qt::CaseInsensitive) == 0) {
        this->enableSelectAOVsButton(false);
        return;
    }

    this->enableSelectAOVsButton(true);

    inputFilePath = inputFilePath.replace("\\", "/"); // Normalize path for regex


    /// Try to extract the seq{sequence} ,  sht{shot} from the file path,
    /// If so, we can use them to prefill the job name for better organization in Deadline
    QRegularExpression seqRegex("seq(\\d+)", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression shtRegex("sht(\\d+)", QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch seqMatch = seqRegex.match(inputFilePath);
    QRegularExpressionMatch shtMatch = shtRegex.match(inputFilePath);

    QString seqPart = seqMatch.hasMatch() ? "seq" + seqMatch.captured(1) : "";
    QString shtPart = shtMatch.hasMatch() ? "sht" + shtMatch.captured(1) : "";

    QString jobName = (seqPart + "_" + shtPart).trimmed();
    if (jobName.isEmpty()) {
        jobName = QFileInfo(inputFilePath).baseName() + "_denoise";
    } else {
        jobName += "_denoise";
    }
    qDebug()<< "Hey";

    ui->leJobName->setText(jobName);

}

void MainWindow::enableSelectAOVsButton(const bool &isEnabled)
{
    if(isEnabled) {
        ui->pushButton->setEnabled(true);
    }
    else {
        ui->pushButton->setEnabled(false);
    }
}


void MainWindow::on_pbReset_clicked()
{
    this->resetUi();
}


void MainWindow::on_btnHelp_clicked()
{
    DlgHelp helpDialog;
    helpDialog.exec();
}

