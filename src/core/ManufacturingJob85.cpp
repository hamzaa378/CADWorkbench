#include "SceneDocument.h"
#include "ManufacturingJob85.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QCryptographicHash>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <BRepBuilderAPI_Copy.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <gp_Pnt.hxx>
#include <Standard_Failure.hxx>
#include <exception>
#include <limits>
namespace cad {
namespace {
bool fields85(const QJsonObject& o,std::initializer_list<const char*> names){
    if(o.size()!=static_cast<qsizetype>(names.size()))return false;
    for(const auto* name:names)if(!o.contains(QString::fromLatin1(name)))return false;
    return true;
}
double number85(const QJsonValue& v){return v.isDouble()?v.toDouble():std::numeric_limits<double>::quiet_NaN();}
bool vec85(const QJsonValue& v,review78::Vec* out){if(!v.isArray()||v.toArray().size()!=3)return false;const auto a=v.toArray();*out={number85(a[0]),number85(a[1]),number85(a[2])};return review78::finite(*out);}
QString hash85(const QByteArray& b){return QString::fromLatin1(QCryptographicHash::hash(b,QCryptographicHash::Sha256).toHex());}
double volume85(const TopoDS_Shape& s){GProp_GProps p;BRepGProp::VolumeProperties(s,p);return p.Mass();}
}
bool SceneDocument::prepareManufacturingJob85(const QByteArray& spec,SceneDocument* destination,QJsonObject* receipt,QString* error) const{
    auto fail=[&](const QString& why){setError(error,why);return false;};
    if(!destination||destination==this||!destination->parts_.isEmpty()||!destination->path_.isEmpty()||!receipt||spec.isEmpty()||spec.size()>1024*1024)return fail("Provide an empty independent destination and bounded job JSON.");
    QJsonParseError parseError;const auto doc=QJsonDocument::fromJson(spec,&parseError);if(parseError.error!=QJsonParseError::NoError||!doc.isObject())return fail("Invalid job JSON: "+parseError.errorString());
    const auto root=doc.object();if(!fields85(root,{"schema","units","stock","fixtures","operations"})||root.value("schema").toString()!="cadworkbench.native-manufacturing-job.v1"||root.value("units").toString()!="mm"||!root.value("stock").isObject()||!root.value("fixtures").isArray()||!root.value("operations").isArray())return fail("Unsupported native manufacturing job schema.");
    job85::Job job;TopoDS_Shape source;const auto stock=root.value("stock").toObject();QString sourceId,sourceToken;
    try{
        if(fields85(stock,{"width","length","thickness"})){job.width=number85(stock.value("width"));job.length=number85(stock.value("length"));job.thickness=number85(stock.value("thickness"));}
        else if(fields85(stock,{"body_id","geometry_token"})){
            sourceId=stock.value("body_id").toString();sourceToken=stock.value("geometry_token").toString();const auto* p=find(sourceId);
            if(sourceId.isEmpty()||sourceToken.isEmpty()||!p||p->geometryToken!=sourceToken||p->isSurfaceBody||p->shape.IsNull()||!validShape(p->shape,error))return fail("Pinned stock body is missing, changed or invalid. Explicitly rebind to current stock.");
            source=p->shape;Bnd_Box b;BRepBndLib::AddOptimal(source,b,false,false);if(b.IsVoid()||b.IsOpen())return fail("Unbounded stock.");
            double x,y,z,u,v,w;b.Get(x,y,z,u,v,w);if(!review78::finite({x,y,z})||!review78::finite({u,v,w})||std::abs(x)>1e-6||std::abs(y)>1e-6||std::abs(w)>1e-6)return fail("Actual stock must be aligned: Xmin=0, Ymin=0, Zmax=0.");
            job.width=u-x;job.length=v-y;job.thickness=w-z;
        }else return fail("Stock must be rectangular dimensions or a pinned body identity and geometry token.");
        const auto fixtures=root.value("fixtures").toArray(),ops=root.value("operations").toArray();if(fixtures.size()>64||ops.isEmpty()||ops.size()>16)return fail("Invalid fixture or operation count.");
        for(const auto f:fixtures){review78::Box b;if(!f.isObject()||!fields85(f.toObject(),{"lo","hi"})||!vec85(f.toObject().value("lo"),&b.lo)||!vec85(f.toObject().value("hi"),&b.hi))return fail("Invalid fixture box.");job.fixtures.push_back(b);}
        for(const auto value:ops){const auto o=value.toObject();if(!value.isObject()||!fields85(o,{"id","safe_z","max_depth","radius","flute_length","envelope_radius","envelope_height","margin","home_rate","moves"})||!o.value("moves").isArray())return fail("Invalid operation fields.");
            job85::Operation p;p.id=o.value("id").toString().toStdString();p.safe=number85(o.value("safe_z"));p.depth=number85(o.value("max_depth"));p.radius=number85(o.value("radius"));p.flute=number85(o.value("flute_length"));p.envelopeRadius=number85(o.value("envelope_radius"));p.envelopeHeight=number85(o.value("envelope_height"));p.margin=number85(o.value("margin"));p.homeRate=number85(o.value("home_rate"));
            const auto rows=o.value("moves").toArray();if(rows.size()>511)return fail("Move budget exceeded.");for(const auto row:rows){const auto a=row.toArray();if(!row.isArray()||a.size()!=5||!a[0].isString())return fail("Each move is [kind,x,y,z,rate].");p.moves.push_back({a[0].toString().toStdString(),number85(a[1]),number85(a[2]),number85(a[3]),number85(a[4])});}job.operations.push_back(std::move(p));
        }
        std::vector<job85::Prepared> prepared;std::string why;if(!job85::preflight(job,&prepared,&why))return fail(QString::fromStdString(why));
        // No geometry or destination changes before every operation passes preflight.
        TopoDS_Shape initial;if(source.IsNull())initial=BRepPrimAPI_MakeBox(gp_Pnt(0,0,-job.thickness),job.width,job.length,job.thickness).Shape();else{BRepBuilderAPI_Copy copy(source);if(!copy.IsDone())return fail("Initial stock copy failed.");initial=copy.Shape();}
        if(!validShape(initial,error))return false;int count=0;for(TopExp_Explorer ex(initial,TopAbs_SOLID);ex.More();ex.Next())++count;if(count!=1)return fail("Require one initial solid.");
        const double start=volume85(initial);if(!std::isfinite(start)||start<=0)return fail("Invalid initial stock volume.");
        const QString digest=hash85(spec);QVector<Part> stages;QJsonArray results;double last=start;
        auto makeStage=[&](const QString& name,const TopoDS_Shape& shape,bool visible){Part p{QUuid::createUuid().toString(QUuid::WithoutBraces),name,shape,visible,QStringLiteral("#8ba6b8")};p.description=QStringLiteral("UNISSUED D85 job SHA256 ")+digest;return p;};
        stages.append(makeStage("D85 stock 00 - initial",initial,false));
        for(size_t i=0;i<prepared.size();++i){const auto& p=prepared[i];const auto& op=p.operation;SceneDocument stage;QString detail,issue;
            if(!prepareStockFromShape82(stages.last().shape,op.moves,op.safe,op.depth,job.width,job.length,job.thickness,op.radius,op.flute,&stage,&detail,&issue)||stage.parts_.size()!=1)return fail(QString::fromStdString(op.id)+": "+(issue.isEmpty()?QStringLiteral("Stock modelling failed."):issue));
            const auto& shape=stage.parts_.first().shape;const double next=volume85(shape);if(!std::isfinite(next)||next<=0||next>=last)return fail("Invalid stage volume progression.");
            auto part=makeStage(QStringLiteral("D85 stock %1 - %2").arg(static_cast<int>(i+1),2,10,QChar('0')).arg(QString::fromStdString(op.id)),shape,i+1==prepared.size());
            results.append(QJsonObject{{"id",QString::fromStdString(op.id)},{"input_body_id",stages.last().id},{"output_body_id",part.id},{"input_mm3",last},{"remaining_mm3",next},{"removed_mm3",last-next},{"moves_including_home",static_cast<int>(op.moves.size())},{"nominal_seconds",p.travel.seconds},{"distance_mm",p.travel.distance}});
            stages.append(std::move(part));last=next;
        }
        QJsonObject r{{"schema","cadworkbench.native-job-receipt.v1"},{"status","UNISSUED"},{"job_sha256",digest},{"source_body_id",sourceId},{"source_geometry_token",sourceToken},{"fixture_count",static_cast<int>(job.fixtures.size())},{"initial_mm3",start},{"remaining_mm3",last},{"operations",results},{"scope","Ideal vertical flat-end sweeps with declared fixture AABBs; nominal return home checked; no machine/tool exchange certification."}};
        destination->checkpoint();destination->parts_=std::move(stages);*receipt=r;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
}
