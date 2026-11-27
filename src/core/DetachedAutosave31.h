#pragma once
#include "AutosavePolicy31.h"
#include <QByteArray>
#include <QTimer>
#include <QString>
#include <functional>
namespace cad {
class SceneDocument;
// Serializes a detached copy of unsaved in-memory edits. Never writes to the
// current document path or modifies its saved/dirty state. Checkpoints live in
// a dedicated directory; publication is followed by SHA-256 journal recording.
bool createDetachedSceneAutosave31(const SceneDocument& live,
    const QString& recoveryDirectory,const QString& journalPath,
    qint64 nowMilliseconds,qint64 minimumIntervalMilliseconds,
    autosave31::State* state,QByteArray* receipt,QString* error=nullptr);
// Opt-in Qt timer: caller owns the controller and ensures its document provider
// stays valid. A controller is not enabled automatically by opening a project.
class SceneAutosaveTimer31 {
public:
    using DocumentProvider=std::function<const SceneDocument*()>;
    using OnResult=std::function<void(bool,const QByteArray&,const QString&)>;
    SceneAutosaveTimer31(DocumentProvider provider,QString recoveryDirectory,
        QString journalPath,OnResult completed);
    bool start(int intervalMilliseconds,QString* error=nullptr);
    void stop();
    bool active() const;
private:
    QTimer timer_;
    DocumentProvider provider_;
    OnResult completed_;
    QString recoveryDirectory_,journalPath_;
    autosave31::State state_;
    int intervalMilliseconds_=0;
};
} // namespace cad
