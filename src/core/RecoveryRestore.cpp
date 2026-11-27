#include "RecoveryRestore.h"
#include "DocumentRecoveryCheckpoint.h"
#include "RecoveryRestorePolicy.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <cmath>
namespace cad {
bool restoreSavedSceneCheckpointToNewDirectory(const QByteArray& receiptJson,
    const QString& newDirectory,QByteArray* restoreReceipt,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!restoreReceipt||receiptJson.size()>16384)
        return fail("Missing recovery output or oversized recovery receipt.");
    QJsonParseError jsonError;
    const auto receipt=QJsonDocument::fromJson(receiptJson,&jsonError);
    if(jsonError.error!=QJsonParseError::NoError||!receipt.isObject())
        return fail("Invalid saved checkpoint receipt JSON.");
    const auto obj=receipt.object();
    if(obj.value("schema").toString()!="cad-sprint25-saved-document-checkpoint-v1"||
       obj.value("status").toString()!="RECOVERY_COPY_VERIFIED_UNISSUED"||
       obj.value("snapshot_of_unsaved_edits").toBool(true)||
       obj.value("active_document_changed").toBool(true))
        return fail("Not an eligible verified saved-document checkpoint.");
    const QString src=obj.value("source_path").toString();
    const QString checkpoint=obj.value("checkpoint_path").toString();
    const QString sha=obj.value("sha256").toString();
    const QString rev=obj.value("source_geometry_fingerprint").toString();
    const double bytes=obj.value("bytes").toDouble();
    if(!std::isfinite(bytes)||bytes<1||bytes>512.*1024*1024||bytes!=std::floor(bytes))
        return fail("Invalid recovery receipt size.");
    recovery::Checkpoint verified{src.toStdString(),checkpoint.toStdString(),
        sha.toStdString(),rev.toStdString(),static_cast<std::size_t>(bytes)};
    std::string why;
    if(!recovery::validateRestoreDestination(verified,newDirectory.toStdString(),sha.toStdString(),&why))
        return fail(QString::fromStdString(why));
    const QFileInfo backup(checkpoint),destInfo(newDirectory);
    if(destInfo.exists()||destInfo.isSymLink()||!QDir(destInfo.absolutePath()).exists())
        return fail("Recovery destination must be a new directory under an existing parent.");
    if(!verifySavedSceneRecoveryCheckpoint(checkpoint,sha,error)||backup.size()!=bytes)
        return fail("Checkpoint digest or recorded byte size does not match saved evidence.");
    QFile input(checkpoint);
    if(!input.open(QIODevice::ReadOnly))return fail("Cannot read recovery checkpoint.");
    const QByteArray content=input.readAll();input.close();
    if(content.size()!=bytes||QString::fromLatin1(QCryptographicHash::hash(content,QCryptographicHash::Sha256).toHex())!=sha)
        return fail("Recovery checkpoint changed before restoration.");
    QDir parent(destInfo.absolutePath());
    if(!parent.mkdir(destInfo.fileName()))return fail("Could not reserve a unique new recovery folder.");
    const QString restored=QDir(newDirectory).absoluteFilePath("RecoveredDesign.cadscene");
    const auto cleanup=[&](){QFile::remove(restored);QDir().rmdir(newDirectory);};
    QSaveFile output(restored);output.setDirectWriteFallback(false);
    if(!output.open(QIODevice::WriteOnly)){cleanup();return fail("Cannot stage restored CAD document.");}
    if(output.write(content)!=content.size()){output.cancelWriting();cleanup();return fail("Partial restore write.");}
    if(!output.commit()){cleanup();return fail("Atomic recovery restore failed.");}
    if(!verifySavedSceneRecoveryCheckpoint(restored,sha,error)){cleanup();return false;}
    QJsonObject result;
    result.insert("schema","cad-sprint26-recovered-saved-cadscene-v1");
    result.insert("status","RECOVERED_COPY_VERIFIED_NOT_ACTIVATED");
    result.insert("restored_path",restored);
    result.insert("source_checkpoint_path",checkpoint);
    result.insert("sha256",sha);
    result.insert("source_geometry_fingerprint",rev);
    result.insert("bytes",bytes);
    result.insert("original_design_modified",false);
    result.insert("snapshot_of_unsaved_edits",false);
    *restoreReceipt=QJsonDocument(result).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
} // namespace cad
