#pragma once
#include <QByteArray>
#include <QString>
#include <functional>
namespace cad {
// Stream-bounded, cancellable, read-only SHA-256 verification BEFORE loading
// into SceneDocument. Does not change memory behavior of SceneDocument::load.
bool preflightLargeSavedCadscene30(const QString& filePath,qint64 maxFileBytes,
    const std::function<bool()>& cancelled,QByteArray* reportJson,
    QString* error=nullptr);
}
