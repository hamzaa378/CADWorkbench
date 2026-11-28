#pragma once
#include <QByteArray>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <utility>
namespace cad::package53 {
inline constexpr qint64 MaxPayload=32*1024*1024;
inline constexpr qint64 MaxHeader=16384;
struct Metadata { QString name,author,version,license; };
struct Package { Metadata metadata; QByteArray scene; };
inline bool fail(QString* error,const QString& why){if(error)*error=why;return false;}
inline bool field(const QString& s,int max,bool mandatory=false){
 if(s.size()>max||(mandatory&&s.trimmed().isEmpty()))return false;
 for(const QChar c:s)if(c.category()==QChar::Other_Control||c.category()==QChar::Separator_Line||c.category()==QChar::Separator_Paragraph)return false;
 return true;
}
inline bool valid(const Metadata& m){return field(m.name,120,true)&&field(m.author,120)&&field(m.version,40,true)&&field(m.license,240);}
inline QByteArray hash(const QByteArray& payload){return QCryptographicHash::hash(payload,QCryptographicHash::Sha256).toHex();}
inline bool encode(const Package& p,QByteArray* out,QString* error=nullptr){
 if(!out||!valid(p.metadata)||p.scene.isEmpty()||p.scene.size()>MaxPayload)return fail(error,"Invalid model metadata or scene size (maximum 32 MiB).");
 QJsonObject header{{"schema",1},{"name",p.metadata.name},{"author",p.metadata.author},{"version",p.metadata.version},{"license",p.metadata.license},{"bytes",static_cast<int>(p.scene.size())},{"sha256",QString::fromLatin1(hash(p.scene))}};
 const auto line=QJsonDocument(header).toJson(QJsonDocument::Compact);
 if(line.size()>=MaxHeader)return fail(error,"Model metadata too large.");
 *out=QByteArray("CADWORKBENCH-MODEL-1\n")+line+"\n"+p.scene;if(error)error->clear();return true;
}
inline bool decode(const QByteArray& bytes,Package* out,QString* error=nullptr){
 const QByteArray magic("CADWORKBENCH-MODEL-1\n");
 if(!out||bytes.size()>MaxPayload+MaxHeader+magic.size()+1||!bytes.startsWith(magic))return fail(error,"Unsupported or oversized model package.");
 const auto end=bytes.indexOf('\n',magic.size());
 if(end<0||end-magic.size()>=MaxHeader)return fail(error,"Invalid model package header.");
 QJsonParseError parse;const auto doc=QJsonDocument::fromJson(bytes.mid(magic.size(),end-magic.size()),&parse);
 if(parse.error!=QJsonParseError::NoError||!doc.isObject())return fail(error,"Invalid model metadata JSON.");
 const auto h=doc.object();
 if(h.size()!=7||h.value("schema").toDouble(-1)!=1||!h.value("name").isString()||!h.value("author").isString()||!h.value("version").isString()||!h.value("license").isString()||!h.value("sha256").isString())return fail(error,"Unsupported model metadata schema.");
 Package candidate{{h.value("name").toString(),h.value("author").toString(),h.value("version").toString(),h.value("license").toString()},bytes.mid(end+1)};
 if(!valid(candidate.metadata)||candidate.scene.isEmpty()||candidate.scene.size()>MaxPayload||h.value("bytes").toDouble(-1)!=static_cast<double>(candidate.scene.size())||h.value("sha256").toString().toLatin1()!=hash(candidate.scene))return fail(error,"Model metadata, length or checksum mismatch.");
 *out=std::move(candidate);if(error)error->clear();return true;
}
inline bool readBounded(const QString& path,qint64 limit,QByteArray* out,QString* error=nullptr){
 QFileInfo info(path);QFile file(path);
 if(!out||!info.isFile()||info.isSymLink()||!file.open(QIODevice::ReadOnly)||file.size()<=0||file.size()>limit)return fail(error,"Cannot read file or file exceeds the size limit.");
 const auto bytes=file.read(limit+1);
 if(file.error()!=QFileDevice::NoError||bytes.isEmpty()||bytes.size()>limit||!file.atEnd())return fail(error,"Incomplete or oversized read.");
 *out=bytes;return true;
}
inline bool readPackage(const QString& path,Package* out,QString* error=nullptr){
 QByteArray bytes;return readBounded(path,MaxPayload+MaxHeader+64,&bytes,error)&&decode(bytes,out,error);
}
// NewOnly prevents overwriting existing files, including the active design.
// A partial write is never accepted by the checksum reader.
inline bool writeNew(const QString& path,const QByteArray& bytes,QString* error=nullptr){
 QFile file(path);if(path.isEmpty()||QFileInfo(path).isSymLink()||!file.open(QIODevice::WriteOnly|QIODevice::NewOnly))return fail(error,"Choose a new, unused file path.");
 if(file.write(bytes)!=bytes.size()||!file.flush()){file.close();return fail(error,"Incomplete write; remove the incomplete new file before retrying.");}
 file.close();if(error)error->clear();return true;
}
// Labels are deliberately compared exactly. No inferred version order or trust.
inline QString compareRevisions54(const Package& a,const Package& b){
    if(a.metadata.name!=b.metadata.name||a.metadata.author!=b.metadata.author)
        return "Different declared model-family labels; no revision relationship established.";
    const bool samePayload=a.scene==b.scene;
    if(a.metadata.version==b.metadata.version){
        if(!samePayload)return "CONFLICT: same declared name, author and version, different scene bytes.";
        if(a.metadata.license!=b.metadata.license)return "Same scene and version, conflicting reuse terms; resolve manually.";
        return "Same declared revision and scene bytes.";
    }
    return samePayload?QStringLiteral("Different version labels, identical scene bytes."):QStringLiteral("Different version labels and scene bytes; review manually before adopting.");
}

}
