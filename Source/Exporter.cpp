#include "Exporter.hpp"
#include <QFileDialog>
#include <QTextStream>
#include <QUuid>
#include "GeneratedCameraBackground.hpp"
#include "Model.hpp"
#include "ReliveApiWrapper.hpp"
#include "file_api.hpp"

namespace {

// Bakes prototype backgrounds into cameras the user ticked for it (see
// Camera::mGenerateBackground) so they end up in the exported .lvl. The bake
// happens on a throwaway copy of the model loaded from `jsonPath`: if any
// camera was baked, the copy's JSON is written to a temporary file which is
// returned (and must be deleted by the caller after the export). The user's
// own .json is never modified - it contains only the per-camera tick, never
// a baked image. Any failure falls through to exporting the file as-is,
// letting the API call below report the real problem (bad/missing json etc).
QString PrepareJsonForExport(const QString& jsonPath, const QString& partialTemporaryFilePath)
{
    try
    {
        if (!QFileInfo(jsonPath).isFile())
        {
            return jsonPath;
        }

        Model model;
        model.LoadJsonFromFile(jsonPath.toStdString());

        const GeneratedBackgroundsResult generated = GenerateMissingCameraBackgrounds(model);
        if (generated.mGeneratedCount == 0)
        {
            return jsonPath;
        }

        QUuid uuid = QUuid::createUuid();
        QString tempFileFullPath = QDir::toNativeSeparators(
            QDir::tempPath() + "/" +
            partialTemporaryFilePath +
            "_" +
            uuid.toString(QUuid::WithoutBraces) + ".json.tmp");

        QFile f(tempFileFullPath);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            return jsonPath;
        }

        QTextStream stream(&f);
        stream << QString::fromStdString(model.ToJson());
        f.close();

        return tempFileFullPath;
    }
    catch (...)
    {
        // Export the original file as-is.
        return jsonPath;
    }
}

} // namespace

bool exportJsonToLvl(QString jsonPath, QString lvlPath, QString partialTemporaryFilePath, std::function<void(const QString)> onFailure, std::set<std::string>& resourceSources, ReliveAPI::Context& context)
{
    const QString exportJsonPath = PrepareJsonForExport(jsonPath, partialTemporaryFilePath);

    EditorFileIO fileIo;
    auto fnExport = [&]()
    {
        resourceSources.insert(lvlPath.toStdString());
        std::vector<std::string> resourceSourcesVec;
        for (const auto& src : resourceSources)
        {
            resourceSourcesVec.emplace_back(src);
        }

        QUuid uuid = QUuid::createUuid();
        QString tempFileFullPath = QDir::toNativeSeparators(
            QDir::tempPath() + "/" +
            partialTemporaryFilePath +
            "_" +
            uuid.toString(QUuid::WithoutBraces) + ".lvl.tmp");

        // Export to a temp lvl file
        ReliveAPI::ImportPathJsonToBinary(
            fileIo,
            exportJsonPath.toStdString(),
            lvlPath.toStdString(),
            tempFileFullPath.toStdString(),
            resourceSourcesVec,
            context);

        // Then overwrite the original lvl with the temp one
        if (!QFile::remove(lvlPath))
        {
            onFailure("Failed to delete " + lvlPath + " in order to replace it with the updated lvl");
            QFile::remove(tempFileFullPath);
            return false;
        }

        if (!QFile::rename(tempFileFullPath, lvlPath))
        {
            onFailure("Failed to rename from " + tempFileFullPath + " to " + lvlPath);
            return false;
        }

        return true;
    };

    const bool result = ExecApiCall(fnExport, onFailure);

    if (exportJsonPath != jsonPath)
    {
        QFile::remove(exportJsonPath);
    }

    return result;
}
