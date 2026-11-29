#include "SceneDocument.h"
#include "Manufacturing81.h"
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <Standard_Failure.hxx>
#include <exception>
namespace cad {
bool SceneDocument::prepareStockComparison81(const QString& targetId,const QString& stockId,
    SceneDocument* destination,QString* report,QString* error) const{
    auto reject=[&](const QString& issue){setError(error,issue);return false;};
    if(!destination||destination==this||!destination->parts_.isEmpty()||!destination->path_.isEmpty()||!report||targetId==stockId)
        return reject("Choose distinct target and stock bodies and an empty independent comparison destination.");
    const auto* target=find(targetId);const auto* stock=find(stockId);
    if(!target||!stock||target->isSurfaceBody||stock->isSurfaceBody)return reject("Both comparison inputs must be solid bodies.");
    try{
        auto single=[&](const TopoDS_Shape& shape){int n=0;for(TopExp_Explorer it(shape,TopAbs_SOLID);it.More();it.Next())++n;return n==1&&validShape(shape,error);};
        if(!single(target->shape)||!single(stock->shape))return reject("Comparison requires two valid single solids in the same coordinate system.");
        auto volume=[](const TopoDS_Shape& shape){GProp_GProps p;BRepGProp::VolumeProperties(shape,p);return p.Mass();};
        BRepAlgoAPI_Common overlap(target->shape,stock->shape);overlap.SetNonDestructive(true);overlap.Build();
        BRepAlgoAPI_Cut missing(target->shape,stock->shape);missing.SetNonDestructive(true);missing.Build();
        BRepAlgoAPI_Cut excess(stock->shape,target->shape);excess.SetNonDestructive(true);excess.Build();
        if(!overlap.IsDone()||!missing.IsDone()||!excess.IsDone())return reject("Comparison Boolean failed; no report or geometry created.");
        auto measure=[&](const TopoDS_Shape& s,double* v){
            if(s.IsNull()||!BRepCheck_Analyzer(s).IsValid())return false;
            // Empty compounds and lower-dimensional contact have zero solid volume.
            int n=0;double total=0;for(TopExp_Explorer it(s,TopAbs_SOLID);it.More();it.Next()){
                if(++n>256||!validShape(it.Current(),error))return false;const double one=volume(it.Current());if(!std::isfinite(one)||one<=0)return false;total+=one;}
            *v=total;return std::isfinite(total);
        };
        double c=0,m=0,e=0;if(!measure(overlap.Shape(),&c)||!measure(missing.Shape(),&m)||!measure(excess.Shape(),&e))return reject("Invalid comparison result or too many disconnected regions.");
        manufacture81::Comparison balance;if(!manufacture81::balance(volume(target->shape),volume(stock->shape),c,m,e,&balance))return reject("Independent Boolean volume balances did not reconcile.");
        QVector<Part> parts;
        auto regions=[&](const TopoDS_Shape& shape,const QString& name,const QString& color){int n=0;for(TopExp_Explorer it(shape,TopAbs_SOLID);it.More();it.Next()){
            Part p;p.id=QUuid::createUuid().toString(QUuid::WithoutBraces);p.name=QStringLiteral("%1 %2").arg(name).arg(++n);p.shape=it.Current();p.color=color;parts.append(std::move(p));}};
        regions(missing.Shape(),QStringLiteral("Missing target material"),QStringLiteral("#d85555"));
        regions(excess.Shape(),QStringLiteral("Excess stock material"),QStringLiteral("#e3a642"));
        if(parts.size()>256)return reject("Combined comparison region count exceeds the preview budget.");
        QString details=QStringLiteral("UNISSUED stock-versus-target comparison in shared coordinates.\nTarget %1 [%2] revision %3\nStock %4 [%5] revision %6\n"
            "Target volume %7 mm3; stock volume %8 mm3; common %9 mm3.\nMissing target material %10 mm3; excess stock %11 mm3.\n"
            "Independent Boolean volume reconciliation tolerance %12 mm3; %13 difference solids.\nNo dimensional tolerance, tool engagement, alignment or machining approval. Identical volumes alone do not establish identical shapes.")
            .arg(target->name,target->id,target->geometryToken,stock->name,stock->id,stock->geometryToken)
            .arg(balance.target,0,'g',12).arg(balance.stock,0,'g',12).arg(c,0,'g',12).arg(m,0,'g',12).arg(e,0,'g',12).arg(balance.tolerance,0,'g',8).arg(parts.size());
        if(!parts.isEmpty()){destination->checkpoint();destination->parts_=std::move(parts);}*report=details;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return reject(QString::fromUtf8(e.what()));}
     catch(const std::exception& e){return reject(QString::fromUtf8(e.what()));}
}
}
