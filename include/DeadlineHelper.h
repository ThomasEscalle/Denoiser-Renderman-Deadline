#ifndef DEADLINEHELPER_H
#define DEADLINEHELPER_H

#include <QString>
#include <QStringList>

class DeadlineHelper
{
public:
    DeadlineHelper();

    static QString GetDeadlineCommandPath();

    static QStringList GetDeadlinePools();

    /// Create a job info file for Deadline
    static QString CreateJobInfoFile(const QString& jobName, 
                                      const QString& comment,
                                      const QString& department, 
                                      const QString& pool,
                                      const QString& secondaryPool,
                                      const QString& group,
                                      int priority,
                                      const QString& frames,
                                      int framesPerTask);

    /// Create a plugin info file for Deadline (CommandLine plugin)
    static QString CreatePluginInfoFile(const QString& executable,
                                         const QString& arguments,
                                         const QString& startupDirectory);

    /// Submit a job to Deadline using the job info and plugin info files
    static QString SubmitJob(const QString& jobInfoFile, const QString& pluginInfoFile);
};

#endif // DEADLINEHELPER_H
