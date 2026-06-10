#ifndef RENDERMANHELPER_H
#define RENDERMANHELPER_H
#include <QString>

class RendermanHelper
{
public:
    RendermanHelper();

    /// Get the renderman binary folder
    static QString GetRendermanPath();


    static QString CreateJsonSettingsFile(
        const QString& filePath,
        const QStringList& AOVs,
        const QStringList& AvailableAOVs,
        const QString& sourceFile,
        const QString& targetFile,
        const QString& frame_range,
        const double asymmetry,
        const QString& aovToDenoise = ""
    );
};

#endif // RENDERMANHELPER_H
