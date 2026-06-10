#include "RendermanHelper.h"
#include <QDebug>
#include <QDir>
#include <QApplication>

#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QFile>



RendermanHelper::RendermanHelper() {}

QString RendermanHelper::GetRendermanPath()
{
    /// It is in the "RMANTREE"
    QString defaultPath = qgetenv("RMANTREE");

    /// If the environment variable is not set, Return empty string
    if (defaultPath.isEmpty()) {
        qDebug() << "RMANTREE environment variable is not set.";
        return "";
    }

    // Add the "bin" folder to the path
    defaultPath = QDir(defaultPath).filePath("bin");

    qDebug() << "Renderman path resolved to: " << defaultPath;

    return defaultPath;
}

QString RendermanHelper::CreateJsonSettingsFile(
    const QString &filePath,
    const QStringList &AOVs,
    const QStringList &AvailableAOVs,
    const QString& sourceFile,
    const QString& targetFile,
    const QString& frame_range,
    const double asymmetry,
    const QString& aovToDenoise
    )
{

    qDebug() << "     - Creating JSON settings file at: " << filePath;
    qDebug() << "     - Source file: " << sourceFile;
    qDebug() << "     - Target file: " << targetFile;

    QJsonObject root;


    /// Settings object
    QJsonObject settings;

    if(AvailableAOVs.contains("albedo")) {
        QJsonObject albedo;
        albedo.insert("filename" , sourceFile);
        albedo.insert("layer" , "albedo");
        settings.insert("albedo" , albedo);
    }
    if(AvailableAOVs.contains("albedo_mse")) {
        QJsonObject normal;
        normal.insert("filename" , sourceFile);
        normal.insert("layer" , "albedo_mse");
        settings.insert("albedo_variance" , normal);
    }
    if(AvailableAOVs.contains("normal")) {
        QJsonObject normal;
        normal.insert("filename" , sourceFile);
        normal.insert("layer" , "normal");
        settings.insert("normal" , normal);
    }
    if(AvailableAOVs.contains("normal_mse")) {
        QJsonObject normal;
        normal.insert("filename" , sourceFile);
        normal.insert("layer" , "normal_mse");
        settings.insert("normal_variance" , normal);
    }
    if(AvailableAOVs.contains("sampleCount")) {
        QJsonObject depth;
        depth.insert("filename" , sourceFile);
        depth.insert("layer" , "sampleCount");
        settings.insert("sample_count" , depth);
    }
    if(AvailableAOVs.contains("Ci")) {
        QJsonObject depth;
        depth.insert("filename" , sourceFile);
        depth.insert("layer" , "Ci");
        settings.insert("flow" , depth);
    }

    settings.insert("parameters" , "${RMANTREE}/lib/denoise/20970-renderman.param");
    settings.insert("topology" , "${RMANTREE}/lib/denoise/full_w7_4sv2_sym_gen2.topo");

    settings.insert("frame-include" , frame_range);
    settings.insert("asymmetry" , asymmetry);

    QJsonObject flow;
    flow.insert("filename" , sourceFile);
    flow.insert("layer" , "beauty");
    settings.insert("flow" , flow);





    /// Passes object
    QJsonArray passes;

    /// Process the data
    QStringList aovs_alpha;
    QStringList aovs_diffuse;
    QStringList aovs_specular;
    QStringList aovs_normal;
    QStringList aovs_beauty;

    for(const QString& aov : AOVs) {
        if(aov.contains(
            "alpha", Qt::CaseInsensitive) 
            || aov.contains("opacity", Qt::CaseInsensitive) 
            || aov.contains("transmission", Qt::CaseInsensitive)
            || aov.toLower() == "a" ) {
            aovs_alpha.append(aov);
            qDebug() << "     - AOV added to alpha list: " << aov;
        }
        else if(aov.contains("specular", Qt::CaseInsensitive)) {
            aovs_specular.append(aov);
            qDebug() << "     - AOV added to specular list: " << aov;
        }
        else if(aov.contains("diffuse", Qt::CaseInsensitive)
            || aov.contains("subsurface", Qt::CaseInsensitive)) {
            aovs_diffuse.append(aov);
            qDebug() << "     - AOV added to diffuse list: " << aov;
        }
        else if(aov.contains("normal", Qt::CaseInsensitive)) {
            aovs_normal.append(aov);
            qDebug() << "     - AOV added to normal list: " << aov;
        }
        else {
            aovs_beauty.append(aov);
            qDebug() << "     - AOV added to beauty list: " << aov;
        }
    }

    //// AOV ALPHA PASS
    if(!aovs_alpha.isEmpty()) {
        QJsonObject alpha_pass;
        alpha_pass.insert("name" , "alpha");
        
        QJsonObject input;
        input.insert("filename" , sourceFile);
        input.insert("layer" , aovs_alpha.first());
        alpha_pass.insert("input" , input);

        QJsonObject input_variance;
        input_variance.insert("filename" , sourceFile);
        input_variance.insert("layer" , "mse");
        alpha_pass.insert("input_variance" , input_variance);

        QJsonArray outputs;
        for(const QString& aov : aovs_alpha) {
            QJsonObject output;

            QJsonObject read;
            read.insert("filename" , sourceFile);
            read.insert("layer" , aov);
            output.insert("read" , read);

            QJsonObject write;
            write.insert("filename" , targetFile);
            write.insert("layer" , aov);
            output.insert("write" , write);

            outputs.append(output);
        }
        alpha_pass.insert("outputs" , outputs);

        passes.append(alpha_pass);
    }



    /// AOV DIFFUSE PASS
    if(!aovs_diffuse.isEmpty()) {
        QJsonObject diffuse_pass;
        diffuse_pass.insert("name" , "diffuse");
        
        QJsonObject input;
        input.insert("filename" , sourceFile);
        input.insert("layer" , aovs_diffuse.first());
        diffuse_pass.insert("input" , input);

        QJsonObject input_variance;
        input_variance.insert("filename" , sourceFile);
        input_variance.insert("layer" , "diffuse_mse");
        diffuse_pass.insert("input_variance" , input_variance);

        QJsonArray outputs;
        for(const QString& aov : aovs_diffuse) {
            QJsonObject output;

            QJsonObject read;
            read.insert("filename" , sourceFile);
            read.insert("layer" , aov);
            output.insert("read" , read);

            QJsonObject write;
            write.insert("filename" , targetFile);
            write.insert("layer" , aov);
            output.insert("write" , write);

            outputs.append(output);
        }
        diffuse_pass.insert("outputs" , outputs);

        passes.append(diffuse_pass);
    }


    /// AOV SPECULAR PASS
    if(!aovs_specular.isEmpty()) {
        QJsonObject specular_pass;
        specular_pass.insert("name" , "specular");
        
        QJsonObject input;
        input.insert("filename" , sourceFile);
        input.insert("layer" , aovs_specular.first());
        specular_pass.insert("input" , input);

        QJsonObject input_variance;
        input_variance.insert("filename" , sourceFile);
        input_variance.insert("layer" , "specular_mse");
        specular_pass.insert("input_variance" , input_variance);

        QJsonArray outputs;
        for(const QString& aov : aovs_specular) {
            QJsonObject output;

            QJsonObject read;
            read.insert("filename" , sourceFile);
            read.insert("layer" , aov);
            output.insert("read" , read);

            QJsonObject write;
            write.insert("filename" , targetFile);
            write.insert("layer" , aov);
            output.insert("write" , write);

            outputs.append(output);
        }
        specular_pass.insert("outputs" , outputs);

        passes.append(specular_pass);
    }

    /// AOV NORMAL PASS
    if(!aovs_normal.isEmpty()) {
        QJsonObject normal_pass;
        normal_pass.insert("name" , "normal");
        
        QJsonObject input;
        input.insert("filename" , sourceFile);
        input.insert("layer" , aovs_normal.first());
        normal_pass.insert("input" , input);

        QJsonObject input_variance;
        input_variance.insert("filename" , sourceFile);
        input_variance.insert("layer" , "normal_mse");
        normal_pass.insert("input_variance" , input_variance);

        QJsonArray outputs;
        for(const QString& aov : aovs_normal) {
            QJsonObject output;

            QJsonObject read;
            read.insert("filename" , sourceFile);
            read.insert("layer" , aov);
            output.insert("read" , read);

            QJsonObject write;
            write.insert("filename" , targetFile);
            write.insert("layer" , aov);
            output.insert("write" , write);

            outputs.append(output);
        }
        normal_pass.insert("outputs" , outputs);

        passes.append(normal_pass);
    }

    /// AOV BEAUTY PASS
    if(!aovs_beauty.isEmpty()) {
        QJsonObject beauty_pass;
        beauty_pass.insert("name" , "beauty");
        
        QJsonObject input;
        input.insert("filename" , sourceFile);
        input.insert("layer" , aovs_beauty.first());
        beauty_pass.insert("input" , input);

        QJsonObject input_variance;
        input_variance.insert("filename" , sourceFile);
        input_variance.insert("layer" , "mse");
        beauty_pass.insert("input_variance" , input_variance);

        QJsonArray outputs;
        for(const QString& aov : aovs_beauty) {
            QJsonObject output;

            QJsonObject read;
            read.insert("filename" , sourceFile);
            read.insert("layer" , aov);
            output.insert("read" , read);

            QJsonObject write;
            write.insert("filename" , targetFile);
            write.insert("layer" , aov);
            output.insert("write" , write);

            outputs.append(output);
        }
        beauty_pass.insert("outputs" , outputs);

        passes.append(beauty_pass);
    }



    /// Add the AOVs to the settings & save the json file
    root.insert("settings" , settings);
    root.insert("passes" , passes);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qDebug() << "Could not open file for writing: " << filePath;
        return "";
    }

    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();

    return filePath;
}

