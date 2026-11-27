#include "SceneRecoveryJournal30.h"
#include "DocumentRecoveryCheckpoint.h"
#include "RevisionJournal30.h"
#include "SceneDocument.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <cmath>
#include <vector>
namespace cad {
namespace {
bool readJournal(const QString& filename,std::vector<journal30::Entry>* entries,
                 QString* error){
    if(!entries)return false;
    const QFileInfo info(filename);
    if(info.isSymLink()||info.size()>16*1024*1024){if(error)*error="Recovery journal is linked or too large.";return false;}
    if(!info.exists()){entries->clear();return true;}
    QFile file(filename);
    if(!file.open(QIODevice::ReadOnly)){if(error)*error="Cannot read saved journal.";return false;}
    QJsonParseError problem;
    const auto parsed=QJsonDocument::fromJson(file.readAll(),&problem);
    if(problem.error!=QJsonParseError::NoError||!parsed.isObject()||
       parsed.object().value("schema").toString()!="cad-sprint30-recovery-journal-v1"||
       !parsed.object().value("entries").isArray()){
        if(error)*error="Malformed recovery journal.";return false;
    }
    std::vector<journal30::Entry> next;
    const auto array=parsed.object().value("entries").toArray();
    for(const auto& element:array){
        if(!element.isObject()){if(error)*error="Non-object checkpoint entry.";return false;}
        const auto obj=element.toObject();
        const auto serial=obj.value("serial").toDouble(-1);
        const auto bytes=obj.value("bytes").toDouble(-1);
        if(!std::isfinite(serial)||serial<1||serial>1000000000||serial!=std::floor(serial)||
           !std::isfinite(bytes)||bytes<1||bytes>512*1024*1024||bytes!=std::floor(bytes)){
            if(error)*error="Invalid journal serial or size.";return false;
        }
        journal30::Entry item;
        item.documentId=obj.value("document_id").toString().toStdString();
        item.checkpointPath=obj.value("checkpoint_path").toString().toStdString();
        item.sha256=obj.value("sha256").toString().toStdString();
        item.previousSha256=obj.value("previous_sha256").toString().toStdString();
        item.serial=static_cast<std::uint64_t>(serial);
        item.sizeBytes=static_cast<std::uint64_t>(bytes);
        item.committed=obj.value("committed").toBool(false);
        next.push_back(std::move(item));
    }
    if(!next.empty()){
        journal30::Review status;std::string reason;
        if(!journal30::verify(next,&status,&reason)){
            if(error)*error=QString::fromStdString(reason);return false;
        }
    }
    *entries=std::move(next);return true;
}
QJsonObject jsonEntry(const journal30::Entry& entry){
    QJsonObject obj;
    obj.insert("document_id",QString::fromStdString(entry.documentId));
    obj.insert("checkpoint_path",QString::fromStdString(entry.checkpointPath));
    obj.insert("sha256",QString::fromStdString(entry.sha256));
    obj.insert("previous_sha256",QString::fromStdString(entry.previousSha256));
    obj.insert("serial",static_cast<double>(entry.serial));
    obj.insert("bytes",static_cast<double>(entry.sizeBytes));
    obj.insert("committed",entry.committed);return obj;
}
}
bool appendVerifiedSceneRecoveryJournal30(const SceneDocument& saved,
    const QByteArray& receipt,const QString& journalPath,
    QByteArray* output,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!output||saved.dirty()||saved.path().isEmpty()||journalPath.isEmpty())
        return fail("A saved document and a dedicated recovery journal are required.");
    const auto parsed=QJsonDocument::fromJson(receipt);
    if(!parsed.isObject())return fail("Malformed checkpoint receipt.");
    const auto obj=parsed.object();
    const QString path=obj.value("checkpoint_path").toString();
    const QString sha=obj.value("sha256").toString();
    const QString source=obj.value("source_path").toString();
    const QString fingerprint=obj.value("source_geometry_fingerprint").toString();
    const double bytes=obj.value("bytes").toDouble(-1);
    if(obj.value("status").toString()!="RECOVERY_COPY_VERIFIED_UNISSUED"||
       source!=QFileInfo(saved.path()).absoluteFilePath()||
       fingerprint!=saved.designGeometryFingerprint()||
       path.isEmpty()||path==saved.path()||journalPath==saved.path()||journalPath==path||
       !std::isfinite(bytes)||bytes<1||bytes>512*1024*1024||bytes!=std::floor(bytes))
        return fail("Checkpoint receipt differs from the current saved design.");
    QString verifyError;
    if(!verifySavedSceneRecoveryCheckpoint(path,sha,&verifyError))
        return fail("Recovery checkpoint checksum failed: "+verifyError);
    if(QFileInfo(path).size()!=static_cast<qint64>(bytes))
        return fail("Checkpoint byte length changed after receipt.");
    // The original saved document can change on disk independently from the
    // in-memory SceneDocument. Recheck its actual bytes before journaling.
    const QFileInfo original(source);
    if(!original.isFile()||original.isSymLink()||original.size()!=static_cast<qint64>(bytes))
        return fail("Original saved document changed since checkpoint creation.");
    QFile originalFile(source);
    if(!originalFile.open(QIODevice::ReadOnly))return fail("Cannot recheck saved source.");
    const auto sourceSha=QCryptographicHash::hash(originalFile.readAll(),
        QCryptographicHash::Sha256).toHex();
    if(QString::fromLatin1(sourceSha)!=sha)
        return fail("Saved document bytes no longer match checkpoint receipt.");
    std::vector<journal30::Entry> previous;
    if(!readJournal(journalPath,&previous,error))return false;
    // Do not extend a chain whose latest checkpoint is no longer recoverable.
    if(!previous.empty()){
        const auto& latest=previous.back();
        if(!verifySavedSceneRecoveryCheckpoint(QString::fromStdString(latest.checkpointPath),
            QString::fromStdString(latest.sha256),&verifyError))
            return fail("Latest journal checkpoint no longer verifies: "+verifyError);
    }
    journal30::Entry item;
    item.documentId=source.toStdString();item.checkpointPath=path.toStdString();
    item.sha256=sha.toStdString();item.sizeBytes=static_cast<std::uint64_t>(bytes);
    item.serial=previous.empty()?1:previous.back().serial+1;
    item.previousSha256=previous.empty()?"":previous.back().sha256;
    item.committed=true;
    std::vector<journal30::Entry> next;std::string reason;
    if(!journal30::append(previous,item,&next,&reason))
        return fail(QString::fromStdString(reason));
    QJsonArray entries;
    for(const auto& entry:next)entries.append(jsonEntry(entry));
    QJsonObject serialized;
    serialized.insert("schema","cad-sprint30-recovery-journal-v1");
    serialized.insert("entries",entries);
    QFileInfo target(journalPath);
    if(target.isSymLink()||!target.absoluteDir().exists())
        return fail("Journal parent directory is missing or journal is a symbolic link.");
    QSaveFile out(journalPath);
    out.setDirectWriteFallback(false);
    if(!out.open(QIODevice::WriteOnly))return fail("Cannot begin atomic journal update.");
    const auto bytesOut=QJsonDocument(serialized).toJson(QJsonDocument::Indented);
    if(out.write(bytesOut)!=bytesOut.size()){out.cancelWriting();return fail("Incomplete journal staging write.");}
    if(!out.commit())return fail("Atomic journal commit failed.");
    QJsonObject summary;
    summary.insert("status","CHECKPOINT_APPENDED_NOT_AUTOSAVED");
    summary.insert("entries",static_cast<int>(next.size()));
    summary.insert("latest_sha256",sha);
    summary.insert("active_cad_document_changed",false);
    *output=QJsonDocument(summary).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
bool auditSceneRecoveryJournal30(const QString& journalPath,QByteArray* output,
    QString* error,bool verifyEveryCheckpoint){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!output||journalPath.isEmpty())return fail("Missing journal path or output.");
    std::vector<journal30::Entry> entries;
    if(!readJournal(journalPath,&entries,error))return false;
    journal30::Review reviewed;std::string issue;
    if(!journal30::verify(entries,&reviewed,&issue))return fail(QString::fromStdString(issue));
    const std::size_t start=verifyEveryCheckpoint?0:entries.size()-1;
    for(std::size_t i=start;i<entries.size();++i){
        QString errorDetail;
        if(!verifySavedSceneRecoveryCheckpoint(QString::fromStdString(entries[i].checkpointPath),
            QString::fromStdString(entries[i].sha256),&errorDetail))
            return fail("Recovery checkpoint "+QString::number(i)+" failed: "+errorDetail);
    }
    QJsonObject summary;
    summary.insert("status","JOURNAL_METADATA_VALID_AND_SELECTED_FILES_VERIFIED");
    summary.insert("entries",int(entries.size()));
    summary.insert("verified_files",int(entries.size()-start));
    summary.insert("latest_digest",QString::fromStdString(reviewed.latestDigest));
    summary.insert("active_document_changed",false);
    *output=QJsonDocument(summary).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
} // namespace cad
