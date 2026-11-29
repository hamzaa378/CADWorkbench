#include "SceneDocument.h"
#include "ManufacturingStock80.h"
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <BRepBuilderAPI_Copy.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepGProp.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <GProp_GProps.hxx>
#include <Standard_Failure.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Wire.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Dir.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <exception>
namespace cad {
bool SceneDocument::prepareNominalStock80(const std::vector<neutral49::Move>& moves,double safe,double depth,double width,double length,double thickness,double radius,double flute,SceneDocument* destination,QString* report,QString* error) const{
    return prepareStockFromShape82(TopoDS_Shape{},moves,safe,depth,width,length,thickness,radius,flute,destination,report,error);
}
bool SceneDocument::prepareCadStock82(const QString& stockId,const std::vector<neutral49::Move>& moves,double safe,double depth,double radius,double flute,SceneDocument* destination,QString* report,QString* error) const{
    const auto* p=find(stockId);
    if(!p||p->isSurfaceBody||p->shape.IsNull()||!validShape(p->shape,error)){setError(error,"Choose an actual valid stock solid.");return false;}
    try{
        Bnd_Box bounds;BRepBndLib::AddOptimal(p->shape,bounds,false,false);if(bounds.IsVoid()||bounds.IsOpen()){setError(error,"Unbounded stock.");return false;}
        double x0,y0,z0,x1,y1,z1;bounds.Get(x0,y0,z0,x1,y1,z1);
        if(!review78::finite({x0,y0,z0})||!review78::finite({x1,y1,z1})||std::abs(x0)>1e-6||std::abs(y0)>1e-6||std::abs(z1)>1e-6){setError(error,"Stock must already be in the toolpath frame: Xmin=0, Ymin=0, Zmax=0. No automatic alignment.");return false;}
        return prepareStockFromShape82(p->shape,moves,safe,depth,x1-x0,y1-y0,z1-z0,radius,flute,destination,report,error);
    }catch(const Standard_Failure& e){setError(error,QString::fromUtf8(e.what()));}catch(const std::exception& e){setError(error,QString::fromUtf8(e.what()));}return false;
}
bool SceneDocument::prepareStockFromShape82(const TopoDS_Shape& source,const std::vector<neutral49::Move>& moves,double safe,double depth,double width,double length,double thickness,double radius,double flute,SceneDocument* destination,QString* report,QString* error) const{
    if(!destination||destination==this||!destination->parts_.isEmpty()||!destination->path_.isEmpty()||!report){setError(error,"Provide an empty independent stock preview destination.");return false;}
    stock80::Plan plan;std::string why;if(!stock80::plan(moves,safe,depth,width,length,thickness,radius,flute,&plan,&why)){setError(error,QString::fromStdString(why));return false;}
    try{
        TopoDS_Shape stock;
        if(source.IsNull())stock=BRepPrimAPI_MakeBox(gp_Pnt(0,0,-thickness),width,length,thickness).Shape();
        else{BRepBuilderAPI_Copy copy(source);if(!copy.IsDone())return false;stock=copy.Shape();}
        auto volume=[](const TopoDS_Shape& s){GProp_GProps p;BRepGProp::VolumeProperties(s,p);return p.Mass();};
        auto single=[&](const TopoDS_Shape& s){if(!validShape(s,error))return false;int n=0;for(TopExp_Explorer x(s,TopAbs_SOLID);x.More();x.Next())++n;return n==1;};
        if(!single(stock))return false;
        const double envelope=width*length*thickness,start=volume(stock),tol=std::max(1e-7,envelope*1e-9);double previous=start;int nonAir=0;
        if(!std::isfinite(start)||start<=tol||start>envelope+tol||(source.IsNull()&&std::abs(start-envelope)>tol)){setError(error,"Stock volume/envelope audit failed.");return false;}
        for(const auto& sweep:plan.cuts){
            const auto& a=sweep.a;const auto& b=sweep.b;const double z=b[2],height=1-z;TopoDS_Shape tool;
            if(sweep.plunge)tool=BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(b[0],b[1],z),gp_Dir(0,0,1)),radius,height).Shape();
            else{
                const double dx=b[0]-a[0],dy=b[1]-a[1],l=std::hypot(dx,dy),ux=dx/l,uy=dy/l,nx=-uy*radius,ny=ux*radius;
                const gp_Pnt a1(a[0]+nx,a[1]+ny,z),b1(b[0]+nx,b[1]+ny,z),b2(b[0]-nx,b[1]-ny,z),a2(a[0]-nx,a[1]-ny,z);
                GC_MakeArcOfCircle end(b1,gp_Pnt(b[0]+ux*radius,b[1]+uy*radius,z),b2),begin(a2,gp_Pnt(a[0]-ux*radius,a[1]-uy*radius,z),a1);
                if(!end.IsDone()||!begin.IsDone()){setError(error,"Capsule arc failed.");return false;}
                BRepBuilderAPI_MakeEdge e1(a1,b1),e2(end.Value()),e3(b2,a2),e4(begin.Value());if(!e1.IsDone()||!e2.IsDone()||!e3.IsDone()||!e4.IsDone())return false;
                BRepBuilderAPI_MakeWire wire(e1.Edge(),e2.Edge(),e3.Edge(),e4.Edge());if(!wire.IsDone())return false;
                BRepBuilderAPI_MakeFace face(wire.Wire());if(!face.IsDone())return false;
                BRepPrimAPI_MakePrism prism(face.Face(),gp_Vec(0,0,height));if(!prism.IsDone())return false;tool=prism.Shape();
            }
            if(!single(tool)){setError(error,"Invalid swept cutter geometry.");return false;}
            BRepAlgoAPI_Cut cut(stock,tool);cut.SetNonDestructive(true);cut.Build();if(!cut.IsDone()||!single(cut.Shape())){setError(error,"Stock Boolean failed or separated the retained solid. No preview created.");return false;}
            const double after=volume(cut.Shape());if(!std::isfinite(after)||after<=tol||after>previous+tol){setError(error,"Stock volume audit failed.");return false;}
            if(previous-after>tol)++nonAir;previous=after;stock=cut.Shape();
        }
        if(start-previous<=tol){setError(error,"No material removed from the stock.");return false;}
        const QString text=QStringLiteral("UNISSUED ideal 3-axis stock preview (rectangular or actual aligned stock): %1 cutter sweeps, %2 material-removing sweeps; initial %3 mm3, remaining %4 mm3, removed %5 mm3. One retained valid solid. Flat-end vertical cutter; no feeds/forces, machine collision, holder contact or controller approval.").arg(static_cast<qulonglong>(plan.cuts.size())).arg(nonAir).arg(start,0,'f',6).arg(previous,0,'f',6).arg(start-previous,0,'f',6);
        Part p{QUuid::createUuid().toString(QUuid::WithoutBraces),QStringLiteral("Unissued Machined Stock Preview"),stock,true,QStringLiteral("#8ba6b8")};destination->checkpoint();destination->parts_.append(std::move(p));*report=text;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){setError(error,QString::fromUtf8(e.what()));}catch(const std::exception& e){setError(error,QString::fromUtf8(e.what()));}return false;
}
}
