#pragma once
#include <QByteArray>
#include <QString>
namespace cad {
// Restores a verified SAVED checkpoint to a NEW dedicated directory, never
// overwrites active design or checkpoint, never mutates SceneDocument or undo.
// receiptJson is produced by createSavedSceneRecoveryCheckpoint.
bool restoreSavedSceneCheckpointToNewDirectory(const QByteArray& receiptJson,
    const QString& newDirectory,QByteArray* restoreReceipt,QString* error=nullptr);
} // namespace cad
