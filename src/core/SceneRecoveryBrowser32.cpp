#include "SceneRecoveryBrowser32.h"
#include "RecoveryCatalog32.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <QRegularExpression>
#include <limits>
#include <vector>
namespace cad {
namespace {
constexpr qint64 kMaxSnapshot=96LL*1024*1024;
constexpr qint64 kMaxJournal=16LL*1024*1024;
QString digest(QFile& file){
    QCryptographicHash hash(QCryptographicHash::Sha256);
    while(!file.atEnd()){
        const auto chunk=file.read(1024*1024);
        if(chunk.isEmpty())return {};
        hash.addData(chunk);
    }
    return QString::fromLatin1(hash.result().toHex());
}
bool sameDirectory(const QFileInfo& item,const QDir& recovery){
    return item.absoluteDir().canonicalPath()==recovery.canonicalPath();
}
bool verifiedSnapshot(const SceneRecoveryItem32& item,const QDir& directory){
    const QFileInfo info(item.checkpointPath);
    if(!info.isFile()||info.isSymLink()||!sameDirectory(info,directory)||
       info.size()!=item.bytes||item.bytes<=0||item.bytes>kMaxSnapshot)return false;
    QFile file(item.checkpointPath);
    if(!file.open(QIODevice::ReadOnly))return false;
    return digest(file)==item.sha256;
}
bool readCatalog(const QString& journalPath,QVector<SceneRecoveryItem32>* output,QString* error){
    const auto fail=[&](const QString& message){if(error)*error=message;return false;};
    if(!output)return fail("No recovery result destination.");
    const QFileInfo journal(journalPath);
    const QDir directory=journal.absoluteDir();
    if(!journal.isFile()||journal.isSymLink()||journal.size()<=0||
       journal.size()>kMaxJournal||!directory.exists()||
       QFileInfo(directory.absolutePath()).isSymLink())
        return fail("Missing, linked or oversized autosave journal.");
    QFile file(journalPath);
    if(!file.open(QIODevice::ReadOnly))return fail("Cannot read autosave journal.");
    const auto doc=QJsonDocument::fromJson(file.readAll());
    if(!doc.isObject()||doc.object().value("schema").toString()!=
        "cad-s31-detached-autosave-v1"||!doc.object().value("entries").isArray())
        return fail("Unsupported autosave journal format.");
    const auto array=doc.object().value("entries").toArray();
    if(array.isEmpty()||array.size()>256)return fail("Invalid autosave journal length.");
    QVector<SceneRecoveryItem32> result;
    std::vector<recovery32::Entry> policy;
    result.reserve(array.size());policy.reserve(array.size());
    const QRegularExpression hex("^[a-f0-9]{64}$");
    for(int i=0;i<array.size();++i){
        if(!array[i].isObject())return fail("Malformed recovery record.");
        const auto item=array[i].toObject();
        SceneRecoveryItem32 entry;
        entry.serial=item.value("serial").toInt(-1);
        entry.checkpointPath=item.value("checkpoint_path").toString();
        entry.sha256=item.value("sha256").toString();
        entry.sourcePath=item.value("source_path").toString();
        entry.designIdentity=item.value("design_identity").toString();
        entry.bytes=static_cast<qint64>(item.value("bytes").toDouble(-1));
        entry.createdMs=static_cast<qint64>(item.value("time_ms").toDouble(-1));
        const auto previous=item.value("previous_sha256").toString();
        bool goodRev=false;
        const auto revision=item.value("document_revision").toString().toULongLong(&goodRev);
        if(entry.serial!=i+1||entry.checkpointPath.isEmpty()||
           !hex.match(entry.sha256).hasMatch()||!goodRev||entry.bytes<=0||
           entry.bytes>kMaxSnapshot||entry.designIdentity.isEmpty())
            return fail("Invalid recovery journal entry at position "+QString::number(i+1));
        const QFileInfo info(entry.checkpointPath);
        const bool safe=info.isFile()&&!info.isSymLink()&&sameDirectory(info,directory);
        entry.verified=safe&&verifiedSnapshot(entry,directory);
        if(!entry.verified)entry.reason="Snapshot is missing, outside the recovery folder, or fails SHA-256.";
        recovery32::Entry check;
        check.metadata.path=entry.checkpointPath.toStdString();
        check.metadata.sha256=entry.sha256.toStdString();
        check.metadata.previousSha256=previous.toStdString();
        check.metadata.source=entry.sourcePath.toStdString();
        check.metadata.identity=entry.designIdentity.toStdString();
        check.metadata.bytes=static_cast<std::uint64_t>(entry.bytes);
        check.metadata.serial=static_cast<std::uint64_t>(entry.serial);
        check.metadata.revision=revision;
        check.exists=info.exists();check.regularNonLinkedFile=info.isFile()&&!info.isSymLink();
        check.insideRecoveryDirectory=safe;check.digestMatches=entry.verified;
        policy.push_back(std::move(check));
        result.append(std::move(entry));
    }
    recovery32::Catalog checked;std::string issue;
    if(!recovery32::review(policy,&checked,&issue))
        return fail("Recovery chain invalid: "+QString::fromStdString(issue));
    *output=std::move(result);
    if(error)error->clear();return true;
}
}
bool inspectSceneRecovery32(const QString& journalPath,
    QVector<SceneRecoveryItem32>* entries,QString* error){
    return readCatalog(journalPath,entries,error);
}
bool restoreSceneRecovery32(const QString& journalPath,int serial,
    const QString& newDirectory,QByteArray* receipt,QString* error){
    const auto fail=[&](const QString& message){if(error)*error=message;return false;};
    if(!receipt||serial<1||newDirectory.isEmpty())return fail("Invalid recovery target.");
    QVector<SceneRecoveryItem32> entries;
    if(!readCatalog(journalPath,&entries,error))return false;
    if(serial>entries.size()||!entries[serial-1].verified)
        return fail("Selected checkpoint has not passed SHA-256 validation.");
    const auto& item=entries[serial-1];
    const QFileInfo dest(newDirectory);
    if(dest.exists()||QFileInfo(newDirectory).isSymLink()||
       !dest.isAbsolute()||!dest.absoluteDir().exists()||
       QFileInfo(dest.absolutePath()).isSymLink())
        return fail("Choose a NEW, nonexistent directory under an existing ordinary folder.");
    if(!QDir().mkdir(newDirectory))return fail("Cannot create isolated restoration directory.");
    const QString restored=QDir(newDirectory).absoluteFilePath("Recovered_Sprint32.cadscene");
    QFile source(item.checkpointPath);
    if(!source.open(QIODevice::ReadOnly))return fail("Cannot reopen verified checkpoint.");
    QSaveFile target(restored);target.setDirectWriteFallback(false);
    if(!target.open(QIODevice::WriteOnly))return fail("Cannot stage recovery file.");
    QCryptographicHash calculated(QCryptographicHash::Sha256);
    qint64 copied=0;
    while(!source.atEnd()){
        const auto bytes=source.read(1024*1024);
        if(bytes.isEmpty()||copied>kMaxSnapshot-bytes.size()||target.write(bytes)!=bytes.size()){
            target.cancelWriting();return fail("Checkpoint copy interrupted or exceeded the size limit.");
        }
        copied+=bytes.size();calculated.addData(bytes);
    }
    if(copied!=item.bytes||QString::fromLatin1(calculated.result().toHex())!=item.sha256){
        target.cancelWriting();return fail("Checkpoint changed while being copied.");
    }
    if(!target.commit())return fail("Cannot atomically publish recovered copy.");
    if(!verifiedSnapshot(SceneRecoveryItem32{serial,restored,item.sourcePath,item.designIdentity,
        item.sha256,{},item.bytes,item.createdMs,true},QDir(newDirectory)))
        return fail("Restored checkpoint failed independent verification.");
    QJsonObject result;
    result.insert("status","VERIFIED_SNAPSHOT_RESTORED_TO_NEW_DIRECTORY");
    result.insert("restored_path",restored);
    result.insert("original_project_untouched",true);
    result.insert("sha256",item.sha256);
    result.insert("source_checkpoint_serial",serial);
    *receipt=QJsonDocument(result).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
} // namespace cad
