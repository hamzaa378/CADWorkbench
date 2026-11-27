#include "LargeDocumentLoadPreflight30.h"
#include "LargeDocumentLoadPolicy30.h"
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <cmath>
namespace cad {
bool preflightLargeSavedCadscene30(const QString& filename,qint64 limit,
    const std::function<bool()>& cancelled,QByteArray* output,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!output||filename.isEmpty()||limit<=0||!cancelled)
        return fail("A CAD file, explicit byte budget and cancellation callback are required.");
    QFileInfo before(filename);
    if(!before.isFile()||before.isSymLink()||before.suffix().toLower()!="cadscene"||
       before.size()<=0)return fail("Missing, linked or non-CADScene document.");
    large30::State state;std::string issue;
    if(!large30::begin(static_cast<std::size_t>(before.size()),
                       static_cast<std::size_t>(limit),&state,&issue))
        return fail(QString::fromStdString(issue));
    QFile file(before.absoluteFilePath());
    if(!file.open(QIODevice::ReadOnly))return fail("Cannot open saved CAD document.");
    QCryptographicHash hash(QCryptographicHash::Sha256);
    while(!file.atEnd()){
        if(cancelled())return fail("CAD document preflight cancelled before completion.");
        const QByteArray bytes=file.read(1024*1024);
        if(bytes.isEmpty()||!large30::acceptChunk(&state,
             static_cast<std::size_t>(bytes.size()),cancelled(),&issue))
            return fail("Saved CAD read interrupted or altered.");
        hash.addData(bytes);
    }
    if(!large30::finish(&state,&issue))return fail(QString::fromStdString(issue));
    const QFileInfo after(filename);
    if(after.size()!=before.size()||after.lastModified()!=before.lastModified()||
       after.absoluteFilePath()!=before.absoluteFilePath()||cancelled())
        return fail("Saved CAD file changed during preflight.");
    QJsonObject report;
    report.insert("schema","cad-sprint30-large-document-preflight-v1");
    report.insert("status","FILE_BYTES_VERIFIED_PARSE_NOT_ATTEMPTED");
    report.insert("bytes",static_cast<double>(state.readBytes));
    report.insert("chunks",static_cast<int>(state.chunks));
    report.insert("sha256",QString::fromLatin1(hash.result().toHex()));
    report.insert("load_performed",false);
    report.insert("active_document_changed",false);
    *output=QJsonDocument(report).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
}
