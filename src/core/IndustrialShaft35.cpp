#include "SceneDocument.h"
#include "IndustrialShaftLayout35.h"
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <Standard_Failure.hxx>
#include <QRegularExpression>
#include <algorithm>
#include <stdexcept>
namespace cad {
namespace {
double volume35(const TopoDS_Shape& s){if(s.IsNull())return 0;GProp_GProps p;BRepGProp::VolumeProperties(s,p);return p.Mass();}
TopoDS_Shape tool35(const shaft35::Operation& o){
    using K=shaft35::Kind;const gp_Pnt p(o.at.x,o.at.y,o.at.z);
    if(o.kind==K::Box)return BRepPrimAPI_MakeBox(p,o.a,o.b,o.c).Shape();
    if(o.kind==K::CylinderZ||o.kind==K::CylinderX)return BRepPrimAPI_MakeCylinder(gp_Ax2(p,o.kind==K::CylinderX?gp_Dir(1,0,0):gp_Dir(0,0,1)),o.a,o.b).Shape();
    BRepBuilderAPI_MakePolygon polygon;
    for(int i=0;i<6;++i){const double t=std::numbers::pi*i/3;polygon.Add(gp_Pnt(o.at.x+o.a*std::cos(t),o.at.y+o.a*std::sin(t),o.at.z));}
    polygon.Close();return BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(polygon.Wire()).Face(),gp_Vec(0,0,o.b)).Shape();
}
}
bool SceneDocument::createIndustrialShaft35(const shaft35::Dimensions& dimensions,const QString& moduleName,
    double x,double y,double z,QString* report,QString* error){
    auto fail=[&](const QString& message){if(error)*error=message;return false;};
    if(!report)return fail("Provide an assembly creation report.");
    if(hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Insert this tree assembly into a scene without live constraint networks.");
    const QString label=moduleName.trimmed();
    if(!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,39}$").match(label).hasMatch())return fail("Use a unique module name of 1-40 letters, numbers, spaces, underscores or hyphens.");
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>100000||std::abs(y)>100000||std::abs(z)>100000)return fail("Module origin must be finite and within +/-100000 mm.");
    shaft35::Layout plan;std::string why;
    if(!shaft35::make(dimensions,&plan,&why))return fail(QString::fromStdString(why));
    if(parts_.size()+static_cast<qsizetype>(plan.bodies.size())>2000)return fail("Scene object limit reached.");
    const QString root=QStringLiteral("Shaft modules/")+label;
    const auto equal=[](const QString& a,const QString& b){return a.compare(b,Qt::CaseInsensitive)==0;};
    for(const auto& p:parts_){
        if(equal(p.assemblyPath,root)||p.assemblyPath.startsWith(root+"/",Qt::CaseInsensitive))return fail("That module group already exists. Choose another name.");
        for(const auto& o:plan.bodies)if(equal(p.name,label+" - "+QString::fromStdString(o.name)))return fail("A proposed occurrence name already exists.");
    }
    try{
        // Geometry is authored in local definition coordinates. No Boolean tool bodies enter the scene.
        QVector<TopoDS_Shape> definitions;QString issue;
        for(const auto& def:plan.definitions){
            TopoDS_Shape s;
            for(const auto& op:def.ops){
                const auto tool=tool35(op);if(!validShape(tool,&issue))return fail(issue);
                const double before=volume35(s);
                if(s.IsNull()){if(op.cut)return fail("Invalid part recipe.");s=tool;}
                else if(op.cut){BRepAlgoAPI_Cut cut(s,tool);cut.Build();if(!cut.IsDone()||cut.HasErrors())return fail(QStringLiteral("Machining failed: %1").arg(QString::fromStdString(def.name)));s=cut.Shape();}
                else {BRepAlgoAPI_Fuse fuse(s,tool);fuse.Build();if(!fuse.IsDone()||fuse.HasErrors())return fail(QStringLiteral("Solid fusion failed: %1").arg(QString::fromStdString(def.name)));s=fuse.Shape();}
                if(!validShape(s,&issue))return fail(issue);
                const double after=volume35(s);
                if((op.cut&&after>=before-1e-7)||(!op.cut&&after<=before+1e-7))return fail("A machining or additive operation did not change material as expected.");
            }
            int solids=0;for(TopExp_Explorer e(s,TopAbs_SOLID);e.More();e.Next())++solids;
            if(solids!=1)return fail("A part definition did not produce exactly one solid.");
            if(def.volume>0&&std::abs(volume35(s)-def.volume)>std::max(1e-5,def.volume*1e-6))return fail(QStringLiteral("Analytical volume mismatch: %1").arg(QString::fromStdString(def.name)));
            definitions.append(s);
        }
        SceneDocument staged;QStringList ids;QMap<int,QString> first;
        for(const auto& o:plan.bodies){
            const int index=static_cast<int>(o.definition);const auto& def=plan.definitions[o.definition];
            const auto name=label+" - "+QString::fromStdString(o.name);
            const double px=x+o.at.x,py=y+o.at.y,pz=z+o.at.z;
            if(first.contains(index)){
                if(!staged.insertComponentOccurrence(first.value(index),px,py,pz,&issue))return fail(issue);
            }else{
                Part part;part.id=QUuid::createUuid().toString(QUuid::WithoutBraces);part.name=name;part.shape=definitions[index];
                staged.parts_.append(part);
                if(!staged.makeComponent(part.id,QString::fromStdString(def.name),&issue)||!staged.translate(part.id,px,py,pz,&issue))return fail(issue);
                if(!staged.setPartMetadata(part.id,QStringLiteral("SM-")+QString::fromStdString(def.number),QString::fromStdString(def.description),"A",root+"/"+QString::fromStdString(def.group),def.purchased?"Purchased":"Manufactured",QString(),QString(),&issue))return fail(issue);
                if(!staged.setColor(part.id,def.group=="Rotor"?"#d0a35b":def.group=="Mounting hardware"?"#8d98a4":index==2?"#ba8156":"#648da9",&issue))return fail(issue);
                first.insert(index,part.id);
            }
            const auto id=staged.parts_.last().id;
            if(!staged.rename(id,name,&issue))return fail(issue);
            if(o.roll!=0&&!staged.setFreeOccurrenceOrientation(id,o.roll,0,0,&issue))return fail(issue);
            ids.append(id);
        }
        // Exact nominal pair interference of the NEW module only. Broad phase removes distant pairs.
        QVector<Bnd_Box> boxes;for(const auto& p:staged.parts_){Bnd_Box b;BRepBndLib::Add(p.shape,b,false);boxes.append(b);}
        int evaluated=0;
        for(qsizetype i=0;i<staged.parts_.size();++i)for(qsizetype j=i+1;j<staged.parts_.size();++j){
            if(boxes[i].IsOut(boxes[j]))continue;
            ++evaluated;const auto& a=staged.parts_[i];const auto& b=staged.parts_[j];
            BRepAlgoAPI_Common common(a.shape,b.shape);common.Build();
            if(!common.IsDone()||common.HasErrors()||common.Shape().IsNull())return fail(QStringLiteral("Nominal overlap check failed for %1 / %2").arg(a.name,b.name));
            double overlap=0;for(TopExp_Explorer e(common.Shape(),TopAbs_SOLID);e.More();e.Next())overlap+=std::abs(volume35(e.Current()));
            if(!std::isfinite(overlap)||std::abs(overlap)>1e-4)return fail(QStringLiteral("Nominal overlap exceeds 0.0001 mm^3: %1 / %2").arg(a.name,b.name));
        }
        for(std::size_t i=1;i<plan.bodies.size();++i){
            const auto& o=plan.bodies[i];const auto& parent=ids[static_cast<qsizetype>(o.parent)];const auto& child=ids[static_cast<qsizetype>(i)];
            if(o.rotating){if(!staged.addRevoluteJoint(parent,child,x,y,z,0,0,1,-180,180,&issue))return fail(issue);
                if(!staged.setJointMotionKeyframesBatch(QMap<QString,QVector<JointMotionKeyframe>>{{child,{{0,0},{2,90},{4,0}}}},&issue))return fail(issue);
            }else if(!staged.addRigidJoint(parent,child,&issue))return fail(issue);
        }
        QString result=QStringLiteral("Created %1 occurrences from %2 machined/formed solid definitions. %3 candidate pairs checked at nominal pose; no shared volume above 0.0001 mm^3. Existing scene parts, dynamic motion, threads, material fits and loads were not certified.").arg(ids.size()).arg(definitions.size()).arg(evaluated);
        QVector<Part> merged=parts_;for(const auto& p:staged.parts_)merged.append(p);
        checkpoint();parts_=std::move(merged);*report=std::move(result);if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Industrial shaft kernel error: %1").arg(e.what()));}
    catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
} // namespace cad
