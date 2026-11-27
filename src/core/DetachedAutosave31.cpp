#include "DetachedAutosave31.h"
#include "AutosaveJournal31.h"
#include "SceneDocument.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QUuid>
#include <vector>
#include <utility>
namespace cad {
namespace {
constexpr qint64 kLimit=96LL*1024*1024;
QString sha256(const QByteArray& bytes){
    return QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex());
}
bool verifiedFile(const QString& path,const QString& expectedSha,qint64 expectedLength){
    QFileInfo info(path);
    if(!info.isFile()||info.isSymLink()||info.size()!=expectedLength||
       expectedLength<=0||expectedLength>kLimit)return false;
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))return false;
    QByteArray bytes=file.read(kLimit+1);
    return bytes.size()==expectedLength&&sha256(bytes)==expectedSha;
}
}
bool createDetachedSceneAutosave31(const SceneDocument& live,
    const QString& recoveryDirectory,const QString& journalPath,
    qint64 nowMs,qint64 intervalMs,autosave31::State* state,
    QByteArray* receipt,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!state||!receipt||recoveryDirectory.isEmpty()||journalPath.isEmpty())
        return fail("Autosave requires a configured recovery location and state.");
    const QString fingerprint=live.designGeometryFingerprint();
    const QString identity=fingerprint+":"+QString::number(live.documentRevisionSerial());
    const auto decision=autosave31::decide(*state,nowMs,intervalMs,identity.toStdString());
    if(decision!=autosave31::Decision::Snapshot)
        return fail(decision==autosave31::Decision::Unchanged?"Unchanged document; no snapshot needed.":
             decision==autosave31::Decision::TooSoon?"Autosave interval has not elapsed.":
             "Invalid autosave policy or time regression.");
    const QFileInfo journal(journalPath);
    QDir directory(recoveryDirectory);
    if(!directory.exists()||QFileInfo(recoveryDirectory).isSymLink()||
       journal.isSymLink()||!journal.absoluteDir().exists()||
       directory.absolutePath()!=journal.absoluteDir().absolutePath())
        return fail("Autosave and journal require the same existing, non-linked directory.");
    const QString active=live.path().isEmpty()?QString():QFileInfo(live.path()).absoluteFilePath();
    const QString destination=directory.absoluteFilePath(
        "CAD_AUTOSAVE31_"+QUuid::createUuid().toString(QUuid::WithoutBraces)+".cadscene");
    if(destination==active||destination==journalPath||QFileInfo::exists(destination))
        return fail("Refusing to overwrite a CAD document or existing checkpoint.");
    QJsonArray existing;
    std::vector<autosave31::JournalEntry> history;
    if(journal.exists()){
        if(!journal.isFile()||journal.size()>16*1024*1024)
            return fail("Recovery journal is invalid or oversized.");
        QFile old(journalPath);
        if(!old.open(QIODevice::ReadOnly))return fail("Cannot read existing autosave journal.");
        const QJsonDocument document=QJsonDocument::fromJson(old.readAll());
        if(!document.isObject()||
           document.object().value("schema").toString()!="cad-s31-detached-autosave-v1"||
           !document.object().value("entries").isArray())
            return fail("Existing autosave journal format is invalid.");
        existing=document.object().value("entries").toArray();
        if(existing.size()>=256)return fail("Autosave journal capacity reached; archive it first.");
        QString previous;
        for(int i=0;i<existing.size();++i){
            if(!existing[i].isObject())return fail("Autosave journal contains malformed entry.");
            const auto entry=existing[i].toObject();
            const QString hash=entry.value("sha256").toString();
            if(entry.value("serial").toInt(-1)!=i+1||hash.size()!=64||
               entry.value("previous_sha256").toString()!=previous)
                return fail("Autosave chain has a gap or corrupt hash metadata.");
            const QString path=entry.value("checkpoint_path").toString();
            if(i==existing.size()-1&&
               !verifiedFile(path,hash,
                 static_cast<qint64>(entry.value("bytes").toDouble(-1))))
                return fail("Latest autosave snapshot is missing or corrupt.");
            autosave31::JournalEntry record;
            record.path=path.toStdString();record.sha256=hash.toStdString();
            record.previousSha256=previous.toStdString();
            record.identity=entry.value("design_identity").toString().toStdString();
            record.source=entry.value("source_path").toString().toStdString();
            record.serial=static_cast<std::uint64_t>(i+1);
            record.bytes=static_cast<std::uint64_t>(entry.value("bytes").toDouble(-1));
            bool goodRevision=false;
            record.revision=entry.value("document_revision").toString().toULongLong(&goodRevision);
            if(!goodRevision)return fail("Journal contains invalid document revision.");
            history.push_back(std::move(record));
            previous=hash;
        }
        std::string journalError;
        if(!autosave31::verifyJournal(history,&journalError))
            return fail("Existing autosave history is invalid: "+QString::fromStdString(journalError));
    }
    for(const auto& value:existing){
        const auto previousEntry=value.toObject();
        if(previousEntry.value("design_identity").toString()!=identity)continue;
        const QString path=previousEntry.value("checkpoint_path").toString();
        const QString previousDigest=previousEntry.value("sha256").toString();
        const auto previousSize=static_cast<qint64>(previousEntry.value("bytes").toDouble(-1));
        if(!verifiedFile(path,previousDigest,previousSize))
            return fail("An earlier checkpoint for this revision is corrupt.");
        if(!autosave31::acknowledge(state,nowMs,identity.toStdString()))
            return fail("Autosave state could not record existing checkpoint.");
        QJsonObject reused=previousEntry;
        reused.insert("status","EXISTING_VERIFIED_AUTOSAVE_REUSED");
        reused.insert("live_document_changed",false);
        *receipt=QJsonDocument(reused).toJson(QJsonDocument::Indented);
        if(error)error->clear();
        return true;
    }
    // The copy shares immutable OCCT shape handles. saveAs changes its own
    // path/saved-revision only; original undo, redo and dirty state remain intact.
    SceneDocument detached=live;
    QString issue;
    if(!detached.saveAs(destination,&issue))
        return fail("Detached CAD serialization failed: "+issue);
    QFile snapshot(destination);
    if(!snapshot.open(QIODevice::ReadOnly))return fail("Saved autosave cannot be read back.");
    const QByteArray bytes=snapshot.read(kLimit+1);
    if(bytes.isEmpty()||bytes.size()>kLimit||!verifiedFile(destination,sha256(bytes),bytes.size()))
        return fail("Detached autosave failed independent SHA-256 verification.");
    const QString hash=sha256(bytes);
    const QString previous=existing.isEmpty()?QString():
        existing.last().toObject().value("sha256").toString();
    QJsonObject entry;
    entry.insert("serial",existing.size()+1);
    entry.insert("checkpoint_path",destination);
    entry.insert("sha256",hash);
    entry.insert("previous_sha256",previous);
    entry.insert("bytes",static_cast<double>(bytes.size()));
    entry.insert("design_fingerprint",fingerprint);
    entry.insert("design_identity",identity);
    entry.insert("document_revision",QString::number(live.documentRevisionSerial()));
    entry.insert("source_path",active);
    entry.insert("snapshot_of_unsaved_edits",live.dirty());
    entry.insert("time_ms",static_cast<double>(nowMs));
    autosave31::JournalEntry proposed;
    proposed.path=destination.toStdString();
    proposed.sha256=hash.toStdString();
    proposed.previousSha256=previous.toStdString();
    proposed.source=active.toStdString();
    proposed.identity=identity.toStdString();
    proposed.bytes=static_cast<std::uint64_t>(bytes.size());
    proposed.serial=static_cast<std::uint64_t>(existing.size()+1);
    proposed.revision=live.documentRevisionSerial();
    history.push_back(std::move(proposed));
    std::string journalError;
    if(!autosave31::verifyJournal(history,&journalError))
        return fail("New autosave entry violates the recovery chain: "+
                    QString::fromStdString(journalError));
    existing.append(entry);
    QJsonObject journalObject;
    journalObject.insert("schema","cad-s31-detached-autosave-v1");
    journalObject.insert("entries",existing);
    QSaveFile manifest(journalPath);
    manifest.setDirectWriteFallback(false);
    if(!manifest.open(QIODevice::WriteOnly))
        return fail("Cannot atomically stage autosave journal; snapshot remains unregistered.");
    const QByteArray serialized=QJsonDocument(journalObject).toJson(QJsonDocument::Indented);
    if(manifest.write(serialized)!=serialized.size()){
        manifest.cancelWriting();return fail("Incomplete journal write; snapshot remains unregistered.");
    }
    if(!manifest.commit())return fail("Autosave journal commit failed; snapshot remains unregistered.");
    if(!autosave31::acknowledge(state,nowMs,identity.toStdString()))
        return fail("Autosave state failed to advance after journal publication.");
    QJsonObject outcome=entry;
    outcome.insert("status","DETACHED_AUTOSAVE_VERIFIED_NOT_ACTIVE_DOCUMENT");
    outcome.insert("live_document_changed",false);
    *receipt=QJsonDocument(outcome).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
SceneAutosaveTimer31::SceneAutosaveTimer31(DocumentProvider provider,QString recovery,
    QString journal,OnResult completed):provider_(std::move(provider)),
    completed_(std::move(completed)),recoveryDirectory_(std::move(recovery)),
    journalPath_(std::move(journal)){
    QObject::connect(&timer_,&QTimer::timeout,&timer_,[this]{
        const SceneDocument* document=provider_?provider_():nullptr;
        if(!document)return;
        QByteArray receipt;QString error;
        const bool ok=createDetachedSceneAutosave31(*document,recoveryDirectory_,journalPath_,
            QDateTime::currentMSecsSinceEpoch(),intervalMilliseconds_,&state_,&receipt,&error);
        if(completed_)completed_(ok,receipt,error);
    });
}
bool SceneAutosaveTimer31::start(int interval,QString* error){
    if(interval<1000||interval>3600000||!provider_){
        if(error)*error="Autosave requires a provider and interval from 1 second to 1 hour.";
        return false;
    }
    intervalMilliseconds_=interval;
    timer_.setInterval(interval);
    timer_.start();
    if(error)error->clear();return true;
}
void SceneAutosaveTimer31::stop(){timer_.stop();}
bool SceneAutosaveTimer31::active() const{return timer_.isActive();}
} // namespace cad
