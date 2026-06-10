#include "DlgSelectAOVs.h"
#include "ui_DlgSelectAOVs.h"

#include "RendermanHelper.h"
#include <QDir>
#include <QDebug>
#include <QProcess>

DlgSelectAOVs::DlgSelectAOVs(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DlgSelectAOVs)
{
    ui->setupUi(this);
    setWindowTitle("Select AOVs to denoise");

    this->setStyleSheet("://rc/MaterialDark.qss");
}

void DlgSelectAOVs::setStyleSheet(const QString &filePath)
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

DlgSelectAOVs::~DlgSelectAOVs()
{
    delete ui;
}

void DlgSelectAOVs::on_btnSave_clicked()
{
    accept();
}


void DlgSelectAOVs::on_btnUnselectAll_clicked()
{
    for(int i = 0; i < ui->listWidget->count(); ++i) {
        QListWidgetItem* item = ui->listWidget->item(i);
        item->setCheckState(Qt::Unchecked);
    }
}


void DlgSelectAOVs::on_btnSelectAll_clicked()
{
    for(int i = 0; i < ui->listWidget->count(); ++i) {
        QListWidgetItem* item = ui->listWidget->item(i);
        item->setCheckState(Qt::Checked);
    }
}

QString DlgSelectAOVs::GetCurrentFileToCheck() const
{
    return currentFileToCheck;
}

/*
exr info example : 

file format version: 2, flags 0x0
Renderer Variant (type string): \"ris\"
capDate (type string): \"2026:02:23 00:05:28\"
channels (type chlist):
    A, 32-bit floating-point, sampling 1 1
    B, 32-bit floating-point, sampling 1 1
    Ci_variance.b, 16-bit floating-point, sampling 1 1
    Ci_variance.g, 16-bit floating-point, sampling 1 1
    Ci_variance.r, 16-bit floating-point, sampling 1 1
    G, 32-bit floating-point, sampling 1 1
    R, 32-bit floating-point, sampling 1 1
    __depth.b, 32-bit floating-point, sampling 1 1
    __depth.g, 32-bit floating-point, sampling 1 1
    __depth.r, 32-bit floating-point, sampling 1 1
    albedo.b, 32-bit floating-point, sampling 1 1
    albedo.g, 32-bit floating-point, sampling 1 1
    albedo.r, 32-bit floating-point, sampling 1 1
    albedo_mse.b, 32-bit floating-point, sampling 1 1
    albedo_mse.g, 32-bit floating-point, sampling 1 1
    albedo_mse.r, 32-bit floating-point, sampling 1 1
    beauty.b, 32-bit floating-point, sampling 1 1
    beauty.g, 32-bit floating-point, sampling 1 1
    beauty.r, 32-bit floating-point, sampling 1 1
    diffuse.b, 32-bit floating-point, sampling 1 1
    diffuse.g, 32-bit floating-point, sampling 1 1
    diffuse.r, 32-bit floating-point, sampling 1 1
    diffuse_mse.b, 32-bit floating-point, sampling 1 1
    diffuse_mse.g, 32-bit floating-point, sampling 1 1
    diffuse_mse.r, 32-bit floating-point, sampling 1 1
    directdiffuse.b, 32-bit floating-point, sampling 1 1
    directdiffuse.g, 32-bit floating-point, sampling 1 1
    directdiffuse.r, 32-bit floating-point, sampling 1 1
    directspecular.b, 32-bit floating-point, sampling 1 1
    directspecular.g, 32-bit floating-point, sampling 1 1
    directspecular.r, 32-bit floating-point, sampling 1 1
    mse.b, 32-bit floating-point, sampling 1 1
    mse.g, 32-bit floating-point, sampling 1 1
    mse.r, 32-bit floating-point, sampling 1 1
    nn.x, 32-bit floating-point, sampling 1 1
    nn.y, 32-bit floating-point, sampling 1 1
    nn.z, 32-bit floating-point, sampling 1 1
    normal.x, 32-bit floating-point, sampling 1 1
    normal.y, 32-bit floating-point, sampling 1 1
    normal.z, 32-bit floating-point, sampling 1 1
    normal_mse.x, 32-bit floating-point, sampling 1 1
    normal_mse.y, 32-bit floating-point, sampling 1 1
    normal_mse.z, 32-bit floating-point, sampling 1 1
    sampleCount, 32-bit floating-point, sampling 1 1
    specular.b, 32-bit floating-point, sampling 1 1
    specular.g, 32-bit floating-point, sampling 1 1
    specular.r, 32-bit floating-point, sampling 1 1
    specular_mse.b, 32-bit floating-point, sampling 1 1
    specular_mse.g, 32-bit floating-point, sampling 1 1
    specular_mse.r, 32-bit floating-point, sampling 1 1
    u, 32-bit floating-point, sampling 1 1
    v, 32-bit floating-point, sampling 1 1
clipFar (type float): 7.20094e+06
clipNear (type float): 7.20094
comments (type string): \"Created using: Pixar PhotoRealistic RenderMan 26.3
Created on: MTP3D558\"
*/

QString DlgSelectAOVs::SetCurrentFileToCheck(const QString& filePath)
{
    currentFileToCheck = filePath;

    /// Todo : Update the list of AOVs based on the file path provided

    QString RendermanPath = RendermanHelper::GetRendermanPath();
    qDebug() << "Renderman path in DlgSelectAOVs : " << RendermanPath;

    QString ExrInfoExecutable = QDir(RendermanPath).filePath("exrinfo.exe");


    /// Call the exrinfo executable to get the list of AOVs in the file, and update the list widget with the results
    QProcess process;
    process.start(ExrInfoExecutable, QStringList() << currentFileToCheck);
    process.waitForFinished();


    QString result = process.readAllStandardOutput();

    qDebug() << "exrinfo result : " << result;

    QStringList channels;
    bool isInChannelsSection = false;
    for(auto it : result.split("\n")) {
        if(it.contains("channels (type chlist):")) {
            isInChannelsSection = true;
            continue;
        }
        if(isInChannelsSection) {
            /// Make sure the line starts with "   " to avoid picking up other lines that are not channels
            if(it.startsWith("    ")) {
                QString channelName = it.trimmed().split(",").first();
                channels.append(channelName);
            }
            else {
                /// If we reach a line that doesn't start with "   ", it means we are out of the channels section, so we can stop looking for channels
                break;
            }
        }
    }

    qDebug() << "Channels found : " << channels;


    QStringList mergedChannels = QStringList();
    if(channels.contains("R") && channels.contains("G") && channels.contains("B")) {
        mergedChannels.append("RGB");
    }
    for(const QString& channel : channels) {
        QString channelBaseName = channel.split(".").first();

        if(channelBaseName == "R" || channelBaseName == "G" || channelBaseName == "B") {
            /// If the channel is one of the RGBA channels, we skip it since we already added the merged version of it
            continue;
        }

        if(!mergedChannels.contains(channelBaseName)) {
            mergedChannels.append(channelBaseName);
        }
    }



    /// Update the list widget with the channels
    ui->listWidget->clear();


    for(auto it : mergedChannels) {
        QListWidgetItem* item = new QListWidgetItem(it);

        if( it.toLower() == "rgb" || it.toLower() == "rgba" || it.toLower() == "a") {
            item->setCheckState(Qt::Checked);
        }
        else {
            item->setCheckState(Qt::Unchecked);
        }
        ui->listWidget->addItem(item);
    }


    initDefaultSelectedItems();

    return currentFileToCheck;
}

QStringList DlgSelectAOVs::GetSelectedAOVs() const
{
    QStringList selectedAOVs;
    for(int i = 0; i < ui->listWidget->count(); ++i) {
        QListWidgetItem* item = ui->listWidget->item(i);
        if(item->checkState() == Qt::Checked) {
            selectedAOVs.append(item->text());
        }
    }
    return selectedAOVs;
}

QStringList DlgSelectAOVs::GetAllAOVs() const
{
    QStringList allAOVs;
    for(int i = 0; i < ui->listWidget->count(); ++i) {
        QListWidgetItem* item = ui->listWidget->item(i);
        allAOVs.append(item->text());
    }
    return allAOVs;
}

void DlgSelectAOVs::initDefaultSelectedItems() const
{
    // ---------------------------------------------------------------
    //  AOVs cochés par défaut (correspondance insensible à la casse)
    //
    //   - Correspondance exacte  : noms dans defaultExactMatches
    //   - Wildcard préfixe       : tout AOV commençant par "lgt"
    //                              (couvre LGT_key, lgt_fill, LGTrim…)
    // ---------------------------------------------------------------
    static const QStringList defaultExactMatches = {
        "beauty",
        "rgb",
        "rgba",
        "diffuse",
        "specular",
        "__nworld",
        "__pworld",
        "__depth",
        "__st",
        "albedo",
        "directdiffuse",
        "directspecular",
        "normal",
        "transmissiveglasslobe",
        "subsurface"
    };

    for (int i = 0; i < ui->listWidget->count(); ++i) {
        QListWidgetItem* item = ui->listWidget->item(i);
        const QString nameLower = item->text().toLower();

        // Correspondance exacte
        const bool exactMatch = defaultExactMatches.contains(nameLower);

        // Wildcard LGT* / lgt*  →  tout AOV commençant par "lgt"
        const bool lgtMatch = nameLower.startsWith("lgt");

        if (exactMatch || lgtMatch) {
            item->setCheckState(Qt::Checked);
            qDebug() << "AOV sélectionné par défaut :" << item->text();
        }
    }
}

void DlgSelectAOVs::Reset()
{
    ui->listWidget->clear();
    currentFileToCheck = "";
}

