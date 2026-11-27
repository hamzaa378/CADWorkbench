#pragma once
#include <QByteArray>
#include <QString>
namespace cad {
class SceneDocument;
// Source-only Sprint 25 adapter. Captures an exact copy of an already SAVED
// scene file, not uncommitted undo/redo state. Uses QSaveFile for a single
// atomic backup-file replacement; the original .cadscene is never touched.
// Native Windows Qt/OCCT build and power-loss durability tests are pending.
bool createSavedSceneRecoveryCheckpoint(const SceneDocument& document,
    const QString& recoveryDirectory,QByteArray* receiptJson,QString* error=nullptr);
bool verifySavedSceneRecoveryCheckpoint(const QString& checkpointFile,
    const QString& expectedSha256,QString* error=nullptr);
}
