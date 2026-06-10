#include "DeadlineHelper.h"

#include <QApplication>
#include <QProcess>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QDateTime>

DeadlineHelper::DeadlineHelper() {}


/// Get the deadline command path based on the current platform and environment variables.
QString DeadlineHelper::GetDeadlineCommandPath()
{
    /// There should be a "DEADLINE_PATH" environment variable set by the Deadline installer that points to the installation directory
    QString deadlinePath = qgetenv("DEADLINE_PATH");



    if (deadlinePath.isEmpty()) {
        qWarning() << "DEADLINE_PATH environment variable is not set. Please ensure Deadline is installed and the environment variable is set.";
        return QString();
    }

    /// Add the "deadlinecommand.exe" executable to the path
    deadlinePath = QDir(deadlinePath).filePath("deadlinecommand.exe");

    /// Check if the deadline command executable exists
    if (!QFile::exists(deadlinePath)) {
        qWarning() << "Deadline command executable not found at expected path:" << deadlinePath;
        return QString();
    }


    return deadlinePath;
}


QStringList DeadlineHelper::GetDeadlinePools()
{
    QString deadlineCommandPath = GetDeadlineCommandPath();
    if (deadlineCommandPath.isEmpty()) {
        return QStringList();
    }

    QProcess process;
    process.start(deadlineCommandPath, QStringList() << "-pools");
    process.waitForFinished();

    QString output = process.readAllStandardOutput().trimmed();

    QStringList pools = output.split("\n");
    QStringList filteredPools;
    for (const QString& pool : pools) {
        QString trimmedPool = pool.trimmed();
        if (
            !trimmedPool.isEmpty()&&
            trimmedPool.toLower() != "none" &&
            trimmedPool.toLower() != "default"
        ) {
            filteredPools.append(trimmedPool);
        }
    }

    return filteredPools;
}

QString DeadlineHelper::CreateJobInfoFile(const QString& jobName,
                                           const QString& comment,
                                           const QString& department,
                                           const QString& pool,
                                           const QString& secondaryPool,
                                           const QString& group,
                                           int priority,
                                           const QString& frames,
                                           int framesPerTask)
{
    QString tempDir = QDir::tempPath();
    QString jobInfoPath = QDir(tempDir).filePath("deadline_job_info_" + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".job");

    QFile file(jobInfoPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Failed to create job info file:" << jobInfoPath;
        return QString();
    }

    QTextStream out(&file);
    out << "Plugin=CommandLine\n";
    out << "Name=" << jobName << "\n";
    out << "Comment=" << comment << "\n";
    out << "Department=" << department << "\n";
    out << "Pool=" << pool << "\n";
    out << "SecondaryPool=" << secondaryPool << "\n";
    out << "Group=" << group << "\n";
    out << "Priority=" << priority << "\n";
    out << "TaskTimeoutMinutes=0\n";
    out << "EnableAutoTimeout=0\n";
    out << "ConcurrentTasks=1\n";
    out << "LimitConcurrentTasksToNumberOfCpus=1\n";
    out << "OnJobComplete=Nothing\n";
    out << "IsFrameDependent=1\n";
    out << "Frames=" << frames << "\n";
    out << "ChunkSize=" << framesPerTask << "\n";

    file.close();

    qDebug() << "Created job info file:" << jobInfoPath;
    return jobInfoPath;
}

QString DeadlineHelper::CreatePluginInfoFile(const QString& executable,
                                               const QString& arguments,
                                               const QString& startupDirectory)
{
    QString tempDir = QDir::tempPath();
    QString pluginInfoPath = QDir(tempDir).filePath("deadline_plugin_info_" + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".job");

    QFile file(pluginInfoPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Failed to create plugin info file:" << pluginInfoPath;
        return QString();
    }

    QTextStream out(&file);
    out << "Arguments=" << arguments << "\n";
    out << "Executable=" << executable << "\n";
    out << "Shell=cmd\n";
    out << "ShellExecute=True\n";
    out << "SingleFramesOnly=False\n";
    out << "StartupDirectory=" << startupDirectory << "\n";

    file.close();

    qDebug() << "Created plugin info file:" << pluginInfoPath;
    return pluginInfoPath;
}

QString DeadlineHelper::SubmitJob(const QString& jobInfoFile, const QString& pluginInfoFile)
{
    QString deadlineCommandPath = GetDeadlineCommandPath();
    if (deadlineCommandPath.isEmpty()) {
        return "Error: Deadline command path not found";
    }

    QProcess process;
    QStringList arguments;
    arguments << jobInfoFile << pluginInfoFile;

    qDebug() << "Submitting job to Deadline:" << deadlineCommandPath << arguments;

    process.start(deadlineCommandPath, arguments);
    process.waitForFinished();

    QString output = process.readAllStandardOutput();
    QString error = process.readAllStandardError();

    qDebug() << "Deadline submission output:" << output;
    if (!error.isEmpty()) {
        qDebug() << "Deadline submission error:" << error;
    }

    if (process.exitCode() != 0) {
        return "Error: Deadline submission failed - " + error;
    }

    return "Success: " + output;
}
