#pragma once
// Persist a verified recovery-checkpoint receipt as an append-only, SHA-256
// predecessor-bound journal using Qt's atomic QSaveFile replacement. The
// active CAD document is not touched; checkpoints of UNSAVED edits are NOT made.
#include <QByteArray>
#include <QString>
namespace cad {
class SceneDocument;
bool appendVerifiedSceneRecoveryJournal30(const SceneDocument& saved,
    const QByteArray& verifiedCheckpointReceipt,const QString& journalPath,
    QByteArray* resultJson,QString* error=nullptr);
bool auditSceneRecoveryJournal30(const QString& journalPath,
    QByteArray* resultJson,QString* error=nullptr,
    bool verifyEveryCheckpoint=false);
}
