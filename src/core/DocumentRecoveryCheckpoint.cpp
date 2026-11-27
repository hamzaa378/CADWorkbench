#include "DocumentRecoveryCheckpoint.h"
#include "DocumentRecoveryCheckpointPolicy.h"
#include "SceneDocument.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUuid>
#include <QString>
namespace cad {
namespace {
constexpr qint64 limit=512LL*1024*1024;
QString digest(const QByteArray& bytes){
    return QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex());
}
}
bool verifySavedSceneRecoveryCheckpoint(const QString& checkpoint,
    const QString& expectedSha256,QString* error){
    const auto fail=[&](const QString& issue){if(error)*error=issue;return false;};
    if(!recovery::safeHex256(expectedSha256.toStdString()))
        return fail("Invalid expected SHA-256 checksum.");
    const QFileInfo info(checkpoint);
    if(!info.isFile()||info.isSymLink()||info.size()<=0||info.size()>limit)
        return fail("Checkpoint missing, linked or outside supported size.");
    QFile file(checkpoint);
    if(!file.open(QIODevice::ReadOnly))return fail("Cannot read recovery checkpoint.");
    QByteArray content=file.readAll();
    if(content.size()!=info.size()||digest(content)!=expectedSha256)
        return fail("Recovery checkpoint digest verification failed.");
    if(error)error->clear();
    return true;
}
bool createSavedSceneRecoveryCheckpoint(const SceneDocument& document,
    const QString& directory,QByteArray* receiptJson,QString* error){
    const auto fail=[&](const QString& issue){if(error)*error=issue;return false;};
    if(!receiptJson||document.dirty()||document.path().isEmpty()||directory.isEmpty())
        return fail("Save the design first and choose a dedicated recovery directory.");
    const QFileInfo source(document.path());
    if(!source.isFile()||source.isSymLink()||source.size()<=0||source.size()>limit)
        return fail("Saved CAD document is missing, linked or too large.");
    QFile input(source.absoluteFilePath());
    if(!input.open(QIODevice::ReadOnly))return fail("Cannot read saved CAD document.");
    const QByteArray bytes=input.readAll();input.close();
    if(bytes.size()!=source.size())return fail("Saved source size changed while reading.");
    const QString sha=digest(bytes);
    QDir folder(directory);
    if(!folder.exists()&&!QDir().mkpath(folder.absolutePath()))
        return fail("Cannot create recovery directory.");
    // Never place a recovery file at the original saved path, even with a
    // caller-supplied directory that happens to be the source folder.
    const QString filename=QStringLiteral("CAD_RECOVERY_%1_%2.cadscene")
        .arg(QDateTime::currentDateTimeUtc().toString("yyyyMMddTHHmmsszzz"),
             QUuid::createUuid().toString(QUuid::WithoutBraces));
    const QString target=folder.absoluteFilePath(filename);
    if(QFileInfo(target).absoluteFilePath()==source.absoluteFilePath()||QFileInfo::exists(target))
        return fail("Refusing to overwrite an existing design or checkpoint.");
    QSaveFile backup(target);
    backup.setDirectWriteFallback(false);
    if(!backup.open(QIODevice::WriteOnly))return fail("Cannot stage recovery checkpoint.");
    if(backup.write(bytes)!=bytes.size()){backup.cancelWriting();return fail("Incomplete checkpoint write.");}
    if(!backup.commit())return fail("Recovery checkpoint atomic commit failed.");
    QString verifyError;
    if(!verifySavedSceneRecoveryCheckpoint(target,sha,&verifyError))
        return fail("Committed recovery checkpoint did not verify: "+verifyError);
    // Validate source again before declaring a matching saved checkpoint.
    QFile again(source.absoluteFilePath());
    if(!again.open(QIODevice::ReadOnly)||digest(again.readAll())!=sha)
        return fail("Saved source changed during checkpoint creation; review checkpoint manually.");
    QJsonObject receipt;
    receipt.insert("schema","cad-sprint25-saved-document-checkpoint-v1");
    receipt.insert("status","RECOVERY_COPY_VERIFIED_UNISSUED");
    receipt.insert("source_path",source.absoluteFilePath());
    receipt.insert("checkpoint_path",target);
    receipt.insert("sha256",sha);
    receipt.insert("source_geometry_fingerprint",document.designGeometryFingerprint());
    receipt.insert("bytes",static_cast<double>(bytes.size()));
    receipt.insert("active_document_changed",false);
    receipt.insert("snapshot_of_unsaved_edits",false);
    *receiptJson=QJsonDocument(receipt).toJson(QJsonDocument::Indented);
    if(error)error->clear();
    return true;
}
} // namespace cad
