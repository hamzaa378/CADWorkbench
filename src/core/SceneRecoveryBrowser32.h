#pragma once
// Read-only journal enumeration and verified restoration to a NEW directory.
// Never changes the live CAD document and never overwrites an existing file.
#include <QByteArray>
#include <QString>
#include <QVector>
namespace cad {
struct SceneRecoveryItem32 {
    int serial=0;
    QString checkpointPath,sourcePath,designIdentity,sha256,reason;
    qint64 bytes=0,createdMs=0;
    bool verified=false;
};
bool inspectSceneRecovery32(const QString& journalPath,
    QVector<SceneRecoveryItem32>* entries,QString* error=nullptr);
bool restoreSceneRecovery32(const QString& journalPath,int serial,
    const QString& newDirectory,QByteArray* receipt,QString* error=nullptr);
} // namespace cad
