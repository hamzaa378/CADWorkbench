#pragma once
#include "SceneDocument.h"
#include "NominalDatum86.h"
#include <BRepAdaptor_Surface.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <gp_Pln.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_Orientation.hxx>
#include <Standard_Failure.hxx>
#include <QJsonArray>
#include <QJsonObject>
#include <QSet>
#include <array>
namespace cad::datum86 {
inline bool capture(const SceneDocument& doc,const QVector<FaceReference>& refs,QJsonObject* output,QString* error){
    const auto fail=[&](const QString& message){if(error)*error=message;return false;};
    if(!output||refs.size()!=3)return fail("Select exactly three planar faces in primary, secondary, tertiary order.");
    const auto* part=doc.find(refs.first().partId);if(!part||part->isSurfaceBody)return fail("Select three faces of one solid body.");
    std::array<Plane,3> planes;QSet<int> seen;QJsonArray references;
    const auto arr=[](Vec v){return QJsonArray{v.x,v.y,v.z};};
    try{
        for(int i=0;i<3;++i){
            const auto& r=refs.at(i);
            if(r.partId!=part->id||r.geometryToken!=part->geometryToken||r.faceIndex<1||seen.contains(r.faceIndex))return fail("Face references are stale, repeated, or belong to different bodies.");
            seen.insert(r.faceIndex);TopoDS_Face face;int index=0;
            for(TopExp_Explorer ex(part->shape,TopAbs_FACE);ex.More();ex.Next())if(++index==r.faceIndex){face=TopoDS::Face(ex.Current());break;}
            if(face.IsNull())return fail("Selected face no longer exists.");
            BRepAdaptor_Surface surface(face);if(surface.GetType()!=GeomAbs_Plane)return fail("Each selected datum face must be planar.");
            const gp_Pln p=surface.Plane();const auto point=p.Location();auto n=p.Axis().Direction();if(face.Orientation()==TopAbs_REVERSED)n.Reverse();
            planes[static_cast<std::size_t>(i)]={{point.X(),point.Y(),point.Z()},{n.X(),n.Y(),n.Z()}};
            references.append(QJsonObject{{"face_index",r.faceIndex},{"plane_point_mm",arr(planes[static_cast<std::size_t>(i)].point)},{"plane_normal",arr(planes[static_cast<std::size_t>(i)].normal)}});
        }
    }catch(const Standard_Failure&){return fail("OpenCascade could not resolve the selected plane geometry.");}
    Frame f;std::string why;if(!build(planes[0],planes[1],planes[2],&f,&why))return fail(QString::fromStdString(why));
    *output=QJsonObject{{"schema","cadworkbench.nominal-datum.v1"},{"body_id",part->id},{"geometry_token",part->geometryToken},{"ordered_planes_primary_secondary_tertiary",references},{"origin_mm",arr(f.origin)},{"x_axis",arr(f.x)},{"y_axis",arr(f.y)},{"z_axis",arr(f.z)},{"tertiary_normal_sense",f.tertiarySense},{"intersection_residual_mm",f.residual},{"formal_approval",false}};
    if(error)error->clear();return true;
}
}
