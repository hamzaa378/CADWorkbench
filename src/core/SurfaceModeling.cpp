#include "SurfaceModeling.h"
#include "BoundaryLoop64.h"
#include "ManufacturingReview78.h"
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRep_Builder.hxx>
#include <TopoDS_Shell.hxx>
#include <gp_Ax3.hxx>
#include <gp_Trsf.hxx>
#include <algorithm>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepAlgoAPI_Splitter.hxx>
#include <Bnd_Box.hxx>
#include <BRepBndLib.hxx>
#include <NCollection_List.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <Geom2d_Curve.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <BRepOffsetAPI_MakeFilling.hxx>
#include <BRep_Tool.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_Copy.hxx>
#include <BRepTools.hxx>
#include <QStringList>
#include <TopExp.hxx>
#include <TopoDS_Vertex.hxx>
#include <GeomAbs_Shape.hxx>

#include <BRepCheck_Analyzer.hxx>
#include <BRepFill.hxx>
#include <BRepGProp.hxx>
#include <BRepLib.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepOffsetAPI_MakeOffsetShape.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <BRepOffset_Mode.hxx>
#include <GProp_GProps.hxx>
#include <Standard_Failure.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <GeomAbs_JoinType.hxx>

#include <cmath>
#include <exception>
#include <numbers>

namespace cad {
namespace {
bool fail(QString* error,const QString& message) {
    if(error)*error=message;
    return false;
}

bool validEdge(const TopoDS_Edge& edge) {
    if(edge.IsNull()||!BRepCheck_Analyzer(edge).IsValid())return false;
    GProp_GProps properties;
    BRepGProp::LinearProperties(edge,properties);
    return std::isfinite(properties.Mass())&&properties.Mass()>1e-9;
}

bool validWire(const TopoDS_Wire& wire,int* edgeCount) {
    if(wire.IsNull()||!BRepCheck_Analyzer(wire).IsValid())return false;
    int count=0;
    for(TopExp_Explorer edges(wire,TopAbs_EDGE);edges.More();edges.Next()){
        if(!validEdge(TopoDS::Edge(edges.Current())))return false;
        ++count;
    }
    if(edgeCount)*edgeCount=count;
    return count>0;
}

bool validSurface(const TopoDS_Shape& shape) {
    if(shape.IsNull()||!BRepCheck_Analyzer(shape).IsValid())return false;
    GProp_GProps properties;
    BRepGProp::SurfaceProperties(shape,properties);
    return std::isfinite(properties.Mass())&&properties.Mass()>1e-9;
}

bool validSurfaceOnly(const TopoDS_Shape& shape) {
    if(shape.IsNull())return false;
    const TopAbs_ShapeEnum type=shape.ShapeType();
    return (type==TopAbs_FACE||type==TopAbs_SHELL)&&validSurface(shape);
}
} // namespace

bool makeBoundaryPatch64(const std::vector<TopoDS_Edge>& edges,TopoDS_Face* result,QString* error){
    if(!result||edges.size()<3||edges.size()>16)return fail(error,"Select 3–16 boundary edges.");
    constexpr double tolerance=1e-5;
    try{
        std::vector<boundary64::Ends> endpoints;
        for(size_t i=0;i<edges.size();++i){const auto& edge=edges[i];if(!validEdge(edge))return fail(error,"Invalid patch edge.");for(size_t j=0;j<i;++j)if(edge.IsSame(edges[j]))return fail(error,"Duplicate patch edge.");TopoDS_Vertex a,b;TopExp::Vertices(edge,a,b,true);if(a.IsNull()||b.IsNull())return fail(error,"Missing patch endpoint.");const auto x=BRep_Tool::Pnt(a),y=BRep_Tool::Pnt(b);endpoints.push_back({{x.X(),x.Y(),x.Z()},{y.X(),y.Y(),y.Z()}});}
        std::vector<size_t> order;
        if(!boundary64::orderSimpleLoop(endpoints,tolerance,&order)){
            QStringList details;std::vector<boundary64::EndpointIssue> issues;
            if(boundary64::endpointIssues(endpoints,tolerance,&issues)){
                for(const auto& issue:issues){
                    details<<QStringLiteral("Selection %1 %2: %3 matching endpoints; nearest %4 mm")
                        .arg(static_cast<qulonglong>(issue.edge+1)).arg(issue.end?QStringLiteral("end"):QStringLiteral("start"))
                        .arg(static_cast<qulonglong>(issue.matches)).arg(issue.nearest,0,'g',8);
                }
                if(details.isEmpty())details<<QStringLiteral("Endpoints pair locally but form disconnected or ambiguous cycles.");
            }
            return fail(error,QStringLiteral("Selected edges must form one unambiguous closed loop; check gaps, branches or disconnected edges.\n%1\nFor overlapping projected edges, select the intended face and use Fill selected face boundary.").arg(details.join('\n')));
        }
        std::vector<boundary64::Ends> ordered;ordered.reserve(order.size());for(size_t i:order)ordered.push_back(endpoints[i]);
        std::vector<bool> reversed;if(!boundary64::orient(ordered,tolerance,&reversed))return fail(error,"Cannot orient the selected closed loop.");
        BRepOffsetAPI_MakeFilling fill;
        for(size_t i=0;i<order.size();++i){auto edge=edges[order[i]];if(reversed[i])edge.Reverse();fill.Add(edge,GeomAbs_C0,true);}
        fill.Build();if(!fill.IsDone()||fill.Shape().IsNull()||fill.Shape().ShapeType()!=TopAbs_FACE||!std::isfinite(fill.G0Error())||fill.G0Error()>tolerance||!validSurface(fill.Shape()))return fail(error,"Surface patch failed validity or positional tolerance checks.");
        *result=TopoDS::Face(fill.Shape());if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(error,QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(error,QString::fromUtf8(e.what()));}
}

bool makeFaceBoundaryPatch66(const TopoDS_Face& source,TopoDS_Face* result,QString* error){
    if(!result)return fail(error,"Missing boundary face output.");
    try{
        if(!validSurface(source))return fail(error,"Select a valid, nonzero-area source face.");
        int wires=0;for(TopExp_Explorer it(source,TopAbs_WIRE);it.More();it.Next())++wires;
        if(wires!=1)return fail(error,"Select a face with one outer loop; inner holes are not silently filled.");
        const auto wire=BRepTools::OuterWire(source);int count=0;
        if(!validWire(wire,&count)||!wire.Closed())return fail(error,"The selected face has no valid closed outer wire.");
        if(BRepAdaptor_Surface(source,true).GetType()==GeomAbs_Plane){
            BRepBuilderAPI_Copy copy(source,true,false);
            if(!copy.IsDone()||copy.Shape().IsNull()||copy.Shape().ShapeType()!=TopAbs_FACE||!validSurface(copy.Shape()))
                return fail(error,"Could not make an independent planar boundary surface.");
            *result=TopoDS::Face(copy.Shape());if(error)error->clear();return true;
        }
        if(count<3||count>16)return fail(error,"Nonplanar face filling requires 3–16 nondegenerate outer edges.");
        std::vector<TopoDS_Edge> edges;edges.reserve(static_cast<size_t>(count));
        for(TopExp_Explorer it(wire,TopAbs_EDGE);it.More();it.Next())edges.push_back(TopoDS::Edge(it.Current()));
        return makeBoundaryPatch64(edges,result,error);
    }catch(const Standard_Failure& e){return fail(error,QString::fromUtf8(e.what()));}
     catch(const std::exception& e){return fail(error,QString::fromUtf8(e.what()));}
}

bool makeRuledSurface(const TopoDS_Edge& firstBoundary,const TopoDS_Edge& secondBoundary,
                      TopoDS_Face* result,QString* error) {
    if(!result)return fail(error,"Provide an output face for the ruled surface.");
    if(!validEdge(firstBoundary)||!validEdge(secondBoundary))
        return fail(error,"Both ruled-surface boundaries must be valid, non-degenerate edges.");
    try{
        const TopoDS_Face candidate=BRepFill::Face(firstBoundary,secondBoundary);
        if(candidate.IsNull()||candidate.ShapeType()!=TopAbs_FACE||!validSurface(candidate))
            return fail(error,"OCCT could not create a valid ruled surface between those edges.");
        *result=candidate;
        return true;
    }catch(const Standard_Failure& failure){
        return fail(error,QStringLiteral("Ruled-surface kernel error: %1").arg(failure.GetMessageString()));
    }catch(const std::exception& failure){
        return fail(error,QStringLiteral("Ruled-surface construction failed: %1").arg(QString::fromUtf8(failure.what())));
    }
}

bool makeRuledSurfaceShell(const TopoDS_Wire& firstBoundary,const TopoDS_Wire& secondBoundary,
                           TopoDS_Shell* result,QString* error) {
    if(!result)return fail(error,"Provide an output shell for the ruled surface.");
    int firstEdgeCount=0,secondEdgeCount=0;
    if(!validWire(firstBoundary,&firstEdgeCount)||!validWire(secondBoundary,&secondEdgeCount))
        return fail(error,"Both ruled-surface boundaries must be valid wires with non-degenerate edges.");
    // Unequal edge counts are supported, but an open section cannot be
    // paired with a closed section: such a loft has no consistent seam.
    if(firstBoundary.Closed()!=secondBoundary.Closed())
        return fail(error,"Ruled-surface boundaries must both be closed or both be open.");
    try{
        TopoDS_Shell candidate;
        if(firstEdgeCount==secondEdgeCount){
            candidate=BRepFill::Shell(firstBoundary,secondBoundary);
        }else{
            // BRepFill assumes one-to-one edge correspondence. OCCT's
            // compatible-section builder can divide unequal wire topologies.
            BRepOffsetAPI_ThruSections loft(false,true,1e-6);
            loft.CheckCompatibility(true);
            loft.AddWire(firstBoundary);
            loft.AddWire(secondBoundary);
            loft.Build();
            if(!loft.IsDone()||loft.Shape().IsNull()||loft.Shape().ShapeType()!=TopAbs_SHELL)
                return fail(error,"OCCT could not match the ruled-surface boundary profiles.");
            candidate=TopoDS::Shell(loft.Shape());
        }
        if(candidate.IsNull()||candidate.ShapeType()!=TopAbs_SHELL||!validSurface(candidate))
            return fail(error,"OCCT could not create a valid ruled shell between those wires.");
        *result=candidate;
        return true;
    }catch(const Standard_Failure& failure){
        return fail(error,QStringLiteral("Ruled-shell kernel error: %1").arg(failure.GetMessageString()));
    }catch(const std::exception& failure){
        return fail(error,QStringLiteral("Ruled-shell construction failed: %1").arg(QString::fromUtf8(failure.what())));
    }
}

bool makeLoftedSurfaceShell(const std::vector<TopoDS_Wire>& sectionWires,
                            TopoDS_Shell* result,QString* error) {
    if(!result)return fail(error,"Provide an output shell for the lofted surface.");
    if(sectionWires.size()<2)
        return fail(error,"A lofted surface needs at least two section wires.");
    const bool firstClosed=sectionWires.front().Closed();
    for(const TopoDS_Wire& section:sectionWires){
        if(!validWire(section,nullptr))
            return fail(error,"Every loft section must be a valid wire with non-degenerate edges.");
        if(section.Closed()!=firstClosed)
            return fail(error,"Loft sections must all be closed or all be open.");
    }
    try{
        BRepOffsetAPI_ThruSections loft(false,false,1e-6);
        // The OCCT compatibility algorithm can split edges to pair unlike
        // profiles. It does not guarantee success for self-crossing sections.
        loft.CheckCompatibility(true);
        for(const TopoDS_Wire& section:sectionWires)loft.AddWire(section);
        loft.Build();
        if(!loft.IsDone())return fail(error,"OCCT could not build a surface through those loft sections.");
        const TopoDS_Shape candidate=loft.Shape();
        if(candidate.IsNull()||candidate.ShapeType()!=TopAbs_SHELL||!validSurface(candidate))
            return fail(error,"OCCT loft result was not a valid non-zero-area surface shell.");
        *result=TopoDS::Shell(candidate);
        return true;
    }catch(const Standard_Failure& failure){
        return fail(error,QStringLiteral("Surface-loft kernel error: %1").arg(failure.what()));
    }catch(const std::exception& failure){
        return fail(error,QStringLiteral("Surface-loft construction failed: %1").arg(QString::fromUtf8(failure.what())));
    }
}

bool makeExtrudedSurface(const TopoDS_Edge& profile,const gp_Vec& translation,
                         TopoDS_Face* result,QString* error) {
    if(!result)return fail(error,"Provide an output face for the extruded surface.");
    if(!validEdge(profile))return fail(error,"The extrusion profile must be a valid, non-degenerate edge.");
    if(!std::isfinite(translation.X())||!std::isfinite(translation.Y())||!std::isfinite(translation.Z())||
       translation.SquareMagnitude()<=1e-18)
        return fail(error,"The surface extrusion vector must be finite and non-zero.");
    try{
        BRepPrimAPI_MakePrism prism(profile,translation,false,true);
        if(!prism.IsDone())return fail(error,"OCCT could not extrude the selected surface profile.");
        const TopoDS_Shape candidate=prism.Shape();
        if(candidate.ShapeType()!=TopAbs_FACE||!validSurface(candidate))
            return fail(error,"Surface extrusion did not produce a valid non-zero-area face.");
        *result=TopoDS::Face(candidate);
        return true;
    }catch(const Standard_Failure& failure){
        return fail(error,QStringLiteral("Surface-extrusion kernel error: %1").arg(failure.what()));
    }catch(const std::exception& failure){
        return fail(error,QStringLiteral("Surface extrusion failed: %1").arg(QString::fromUtf8(failure.what())));
    }
}

bool makeRevolvedSurface(const TopoDS_Edge& profile,const gp_Ax1& axis,double angleRadians,
                         TopoDS_Face* result,QString* error) {
    if(!result)return fail(error,"Provide an output face for the revolved surface.");
    if(!validEdge(profile))return fail(error,"The revolution profile must be a valid, non-degenerate edge.");
    constexpr double fullTurn=2.0*std::numbers::pi;
    if(!std::isfinite(angleRadians)||angleRadians<1e-6||angleRadians>fullTurn)
        return fail(error,"The surface revolution angle must be finite and between 0.000001 and 2π radians.");
    try{
        BRepPrimAPI_MakeRevol revol(profile,axis,angleRadians,false);
        if(!revol.IsDone())return fail(error,"OCCT could not revolve the selected surface profile.");
        const TopoDS_Shape candidate=revol.Shape();
        if(candidate.ShapeType()!=TopAbs_FACE||!validSurface(candidate))
            return fail(error,"Surface revolution did not produce a valid non-zero-area face.");
        *result=TopoDS::Face(candidate);
        return true;
    }catch(const Standard_Failure& failure){
        return fail(error,QStringLiteral("Surface-revolution kernel error: %1").arg(failure.what()));
    }catch(const std::exception& failure){
        return fail(error,QStringLiteral("Surface revolution failed: %1").arg(QString::fromUtf8(failure.what())));
    }
}

bool makeOffsetSurface(const TopoDS_Face& source,double offsetMm,double toleranceMm,
                       TopoDS_Shape* result,QString* error) {
    if(!result)return fail(error,"Provide an output shape for the offset surface.");
    if(source.IsNull()||source.ShapeType()!=TopAbs_FACE||!validSurface(source))
        return fail(error,"The offset source must be a valid, non-degenerate surface face.");
    if(!std::isfinite(offsetMm)||std::abs(offsetMm)<1e-6||std::abs(offsetMm)>1e6)
        return fail(error,"Surface offset must be finite, non-zero, and no greater than 1,000,000 mm in magnitude.");
    if(!std::isfinite(toleranceMm)||toleranceMm<1e-7||toleranceMm>1.0)
        return fail(error,"Offset tolerance must be finite and between 0.0000001 and 1 mm.");
    try{
        BRepOffsetAPI_MakeOffsetShape offsetter;
        offsetter.PerformByJoin(source,offsetMm,toleranceMm,BRepOffset_Skin,false,false,GeomAbs_Arc,false);
        if(!offsetter.IsDone())return fail(error,"OCCT could not construct the offset surface; the offset may be singular or self-intersecting.");
        const TopoDS_Shape candidate=offsetter.Shape();
        if(!validSurfaceOnly(candidate))
            return fail(error,"Offset operation did not produce a valid non-zero-area face or shell.");
        *result=candidate;
        return true;
    }catch(const Standard_Failure& failure){
        return fail(error,QStringLiteral("Surface-offset kernel error: %1").arg(failure.what()));
    }catch(const std::exception& failure){
        return fail(error,QStringLiteral("Surface offset failed: %1").arg(QString::fromUtf8(failure.what())));
    }
}

bool extendSurfaceFace(const TopoDS_Face& source,double extensionMm,
                       bool extendUMin,bool extendUMax,bool extendVMin,bool extendVMax,
                       TopoDS_Face* result,QString* error) {
    if(!result)return fail(error,"Provide an output face for the extended surface.");
    if(source.IsNull()||source.ShapeType()!=TopAbs_FACE||!validSurface(source))
        return fail(error,"The extension source must be a valid, non-degenerate surface face.");
    if(!std::isfinite(extensionMm)||extensionMm<1e-6||extensionMm>1e6)
        return fail(error,"Surface extension must be finite and between 0.000001 and 1,000,000 mm.");
    if(!extendUMin&&!extendUMax&&!extendVMin&&!extendVMax)
        return fail(error,"Select at least one U or V side to extend.");
    try{
        TopoDS_Face candidate;
        BRepLib::ExtendFace(source,extensionMm,extendUMin,extendUMax,extendVMin,extendVMax,candidate);
        if(candidate.IsNull()||candidate.ShapeType()!=TopAbs_FACE||!validSurface(candidate))
            return fail(error,"OCCT could not extend that surface without producing invalid geometry.");
        *result=candidate;
        return true;
    }catch(const Standard_Failure& failure){
        return fail(error,QStringLiteral("Surface-extension kernel error: %1").arg(failure.what()));
    }catch(const std::exception& failure){
        return fail(error,QStringLiteral("Surface extension failed: %1").arg(QString::fromUtf8(failure.what())));
    }
}

bool reviewSewnSurface78(const std::vector<TopoDS_Shape>& sources,double sewTolerance,
                         double gapLimit,double angleLimit,int sampleCount,
                         TopoDS_Shell* output,QString* report,QString* error){
    if(!output||!report||sources.empty()||sources.size()>100||!std::isfinite(sewTolerance)||sewTolerance<1e-7||sewTolerance>1||!std::isfinite(gapLimit)||gapLimit<=0||gapLimit>1||!std::isfinite(angleLimit)||angleLimit<0||angleLimit>90||sampleCount<3||sampleCount>101)
        return fail(error,"Invalid seam review inputs.");
    try {
        BRepBuilderAPI_Sewing sewing(sewTolerance,true,true,true,false);
        TopTools_IndexedMapOfShape inputFaces;
        for(const auto& source:sources){
            if(!validSurfaceOnly(source))return fail(error,"Review requires valid face or shell sources.");
            TopExp::MapShapes(source,TopAbs_FACE,inputFaces);
            BRepBuilderAPI_Copy copy(source);if(!copy.IsDone()||copy.Shape().IsNull())return fail(error,"Cannot detach source surface.");
            sewing.Add(copy.Shape());
        }
        if(inputFaces.Extent()>128)return fail(error,"Surface review exceeds 128 faces.");
        sewing.Perform();const auto sewn=sewing.SewedShape();
        if(sewn.IsNull())return fail(error,"Sewing produced no shape.");
        TopoDS_Shell shell;int shellCount=0;
        if(sewn.ShapeType()==TopAbs_SHELL){shell=TopoDS::Shell(sewn);shellCount=1;}
        else for(TopExp_Explorer it(sewn,TopAbs_SHELL);it.More();it.Next()){shell=TopoDS::Shell(it.Current());++shellCount;}
        TopTools_IndexedMapOfShape allFaces,faces,edges;
        TopExp::MapShapes(sewn,TopAbs_FACE,allFaces);
        if(shellCount!=1||!validSurfaceOnly(shell))return fail(error,"Review needs one connected valid sewn shell.");
        TopExp::MapShapes(shell,TopAbs_FACE,faces);TopExp::MapShapes(shell,TopAbs_EDGE,edges);
        if(faces.Extent()!=inputFaces.Extent()||allFaces.Extent()!=faces.Extent()||edges.Extent()>2048)return fail(error,"Sewing changed face inventory or exceeds edge budget.");
        int freeEdges=0,degenerate=0,unreviewed=0,nonmanifold=0,reviewed=0,position=0,tangent=0;
        QStringList rows;
        for(int i=1;i<=edges.Extent();++i){
            const auto edge=TopoDS::Edge(edges(i));
            if(BRep_Tool::Degenerated(edge)){++degenerate;continue;}
            std::vector<TopoDS_Face> adjacent;
            for(int j=1;j<=faces.Extent();++j){const auto f=TopoDS::Face(faces(j));for(TopExp_Explorer it(f,TopAbs_EDGE);it.More();it.Next())if(it.Current().IsSame(edge))adjacent.push_back(f);}
            if(adjacent.size()==1){++freeEdges;continue;}
            if(adjacent.size()!=2){++nonmanifold;continue;}
            if(adjacent[0].IsSame(adjacent[1])||!BRep_Tool::SameParameter(edge)){++unreviewed;continue;}
            try {
                double a0=0,a1=0,b0=0,b1=0;
                const auto ca=BRep_Tool::CurveOnSurface(edge,adjacent[0],a0,a1);
                const auto cb=BRep_Tool::CurveOnSurface(edge,adjacent[1],b0,b1);
                if(ca.IsNull()||cb.IsNull()||!std::isfinite(a0)||!std::isfinite(a1)||!std::isfinite(b0)||!std::isfinite(b1)||a1<=a0||std::abs(a0-b0)>1e-8||std::abs(a1-b1)>1e-8){++unreviewed;continue;}
                BRepAdaptor_Surface sa(adjacent[0]),sb(adjacent[1]);std::vector<review78::SeamSample> samples;
                for(int k=0;k<sampleCount;++k){
                    const double t=a0+(a1-a0)*(k+.5)/sampleCount;const auto u=ca->Value(t),v=cb->Value(t);
                    gp_Pnt pa,pb;gp_Vec ua,va,ub,vb;sa.D1(u.X(),u.Y(),pa,ua,va);sb.D1(v.X(),v.Y(),pb,ub,vb);
                    const auto na=ua.Crossed(va),nb=ub.Crossed(vb);
                    samples.push_back({{pa.X(),pa.Y(),pa.Z()},{pb.X(),pb.Y(),pb.Z()},{na.X(),na.Y(),na.Z()},{nb.X(),nb.Y(),nb.Z()}});
                }
                review78::SeamReview r;if(!review78::seam(samples,gapLimit,angleLimit,&r)){++unreviewed;continue;}
                ++reviewed;if(r.positional)++position;if(r.tangent)++tangent;
                rows<<QStringLiteral("Edge %1: gap %2 mm, tangent-plane angle %3 deg, %4").arg(i).arg(r.gap,0,'g',8).arg(r.angle,0,'g',8).arg(r.tangent?QStringLiteral("SAMPLED_TANGENT"):r.positional?QStringLiteral("SAMPLED_POSITION_ONLY"):QStringLiteral("GAP_LIMIT_EXCEEDED"));
            }catch(const Standard_Failure&){++unreviewed;}
        }
        const QString summary=QStringLiteral("Detached sewing review — sampled evidence only\nFaces: %1; free edges: %2; degenerate edges: %3; nonmanifold/unpaired edges: %4\nReviewed shared edges: %5; positional passes: %6; tangent-plane passes: %7; unreviewed seams: %8\nNo continuous G1, orientation, watertightness or manufacturing certification.\n\n").arg(faces.Extent()).arg(freeEdges).arg(degenerate).arg(nonmanifold).arg(reviewed).arg(position).arg(tangent).arg(unreviewed)+rows.join('\n');
        if(nonmanifold)return fail(error,"Nonmanifold or unpaired sewn edge; no candidate returned.");
        *output=shell;*report=summary;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(error,QString::fromUtf8(e.what()));}
     catch(const std::exception& e){return fail(error,QString::fromUtf8(e.what()));}
}

bool splitSurfaceAtPlane80(const TopoDS_Shape& source,const gp_Pln& plane,
                           std::vector<TopoDS_Face>* fragments,QString* report,QString* error){
    if(!fragments||!report||!validSurfaceOnly(source))return fail(error,"Plane splitting requires one valid surface face or shell.");
    try{
        BRepBuilderAPI_Copy copy(source);if(!copy.IsDone()||copy.Shape().IsNull())return fail(error,"Cannot detach split source.");
        Bnd_Box bounds;BRepBndLib::Add(copy.Shape(),bounds);if(bounds.IsVoid()||bounds.IsOpen())return fail(error,"Plane split needs finite source bounds.");
        double xmin,ymin,zmin,xmax,ymax,zmax;bounds.Get(xmin,ymin,zmin,xmax,ymax,zmax);
        const auto o=plane.Location();double extent=0;
        for(double x:{xmin,xmax})for(double y:{ymin,ymax})for(double z:{zmin,zmax})extent=std::max(extent,o.Distance(gp_Pnt(x,y,z)));
        if(!std::isfinite(extent)||extent>1e7)return fail(error,"Plane tool exceeds supported coordinate extent.");
        const double span=extent+std::max(1.,extent*.01);BRepBuilderAPI_MakeFace tool(plane,-span,span,-span,span);
        if(!tool.IsDone())return fail(error,"Cannot construct covering planar tool.");
        NCollection_List<TopoDS_Shape> args,tools;args.Append(copy.Shape());tools.Append(tool.Face());
        BRepAlgoAPI_Splitter splitter;splitter.SetArguments(args);splitter.SetTools(tools);splitter.SetNonDestructive(true);splitter.Build();
        if(!splitter.IsDone()||splitter.Shape().IsNull())return fail(error,"Plane split did not produce a valid partition.");
        const auto split=splitter.Shape();TopTools_IndexedMapOfShape faces;TopExp::MapShapes(split,TopAbs_FACE,faces);
        TopTools_IndexedMapOfShape originalFaces;TopExp::MapShapes(source,TopAbs_FACE,originalFaces);
        if(faces.Extent()<=originalFaces.Extent()||faces.Extent()>128)return fail(error,"Plane did not divide any source face or exceeded fragment budget.");
        GProp_GProps original;BRepGProp::SurfaceProperties(source,original);double sum=0;std::vector<TopoDS_Face> result;QStringList lines;
        for(int i=1;i<=faces.Extent();++i){const auto face=TopoDS::Face(faces(i));if(!validSurfaceOnly(face))return fail(error,"Invalid plane-split fragment.");GProp_GProps props;BRepGProp::SurfaceProperties(face,props);sum+=props.Mass();result.push_back(face);const auto c=props.CentreOfMass();lines<<QStringLiteral("Fragment %1: %2 mm²; centroid (%3, %4, %5)").arg(i).arg(props.Mass(),0,'g',10).arg(c.X(),0,'g',8).arg(c.Y(),0,'g',8).arg(c.Z(),0,'g',8);}
        if(!std::isfinite(sum)||std::abs(sum-original.Mass())>std::max(1e-7,original.Mass()*1e-7))return fail(error,"Plane fragments failed area conservation.");
        *report=QStringLiteral("Detached plane split: original %1 mm², fragments %2 mm². Source unchanged.\n").arg(original.Mass(),0,'g',10).arg(sum,0,'g',10)+lines.join('\n');*fragments=std::move(result);if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(error,QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(error,QString::fromUtf8(e.what()));}
}

bool splitSurfaceAtPlane78(const TopoDS_Face& source,const gp_Pln& plane,
                           std::vector<TopoDS_Face>* fragments,QString* report,QString* error){
    return splitSurfaceAtPlane80(source,plane,fragments,report,error);
}
bool splitSurfaceRegions81(const TopoDS_Shape& source,const gp_Pln& plane,
    std::vector<TopoDS_Shape>* regions,QString* report,QString* error){
    if(!regions||!report)return fail(error,"Provide outputs for the connected trim review.");
    std::vector<TopoDS_Face> faces;QString splitReport;
    if(!splitSurfaceAtPlane80(source,plane,&faces,&splitReport,error))return false;
    try{
        gp_Trsf toPlane;toPlane.SetTransformation(plane.Position());
        const auto n=faces.size();std::vector<int> side(n),group(n,-1);
        TopTools_IndexedMapOfShape edges;std::vector<std::vector<size_t>> adjacent;
        // Use a tight geometry-derived signed Z bound in the splitting plane.
        // An uncertain or coplanar fragment is not silently assigned to a side.
        for(size_t i=0;i<n;++i){
            BRepBuilderAPI_Transform placed(faces[i],toPlane,true);if(!placed.IsDone())return fail(error,"Trim side transformation failed.");
            Bnd_Box b;BRepBndLib::AddOptimal(placed.Shape(),b,false,false);if(b.IsVoid()||b.IsOpen())return fail(error,"Trim fragment bounds are unbounded.");
            double x,y,z,u,v,w;b.Get(x,y,z,u,v,w);constexpr double tol=1e-6;
            if(z>=-tol&&w>tol)side[i]=1;else if(w<=tol&&z< -tol)side[i]=-1;
            else return fail(error,"Coplanar or unresolved fragment side; use individual face review instead.");
            TopTools_IndexedMapOfShape unique;TopExp::MapShapes(faces[i],TopAbs_EDGE,unique);
            for(int j=1;j<=unique.Extent();++j){const auto edge=TopoDS::Edge(unique(j));if(BRep_Tool::Degenerated(edge))continue;
                const int k=edges.Add(edge);if(edges.Extent()>4096)return fail(error,"Trim connectivity exceeds edge budget.");
                if(adjacent.size()<static_cast<size_t>(k))adjacent.resize(static_cast<size_t>(k));adjacent[static_cast<size_t>(k-1)].push_back(i);}
        }
        std::vector<std::vector<size_t>> links(n);
        for(const auto& edge:adjacent){if(edge.size()>2)return fail(error,"Nonmanifold trim partition.");if(edge.size()==2&&side[edge[0]]==side[edge[1]]){links[edge[0]].push_back(edge[1]);links[edge[1]].push_back(edge[0]);}}
        std::vector<TopoDS_Shape> result;QStringList lines;double total=0;
        for(size_t root=0;root<n;++root){if(group[root]>=0)continue;const int id=static_cast<int>(result.size());
            std::vector<size_t> queue{root};group[root]=id;
            for(size_t at=0;at<queue.size();++at)for(size_t j:links[queue[at]])if(group[j]<0){group[j]=id;queue.push_back(j);}
            TopoDS_Shape region;if(queue.size()==1)region=faces[root];else{
                BRep_Builder builder;TopoDS_Shell shell;builder.MakeShell(shell);for(size_t j:queue)builder.Add(shell,faces[j]);region=shell;
            }
            if(!validSurfaceOnly(region))return fail(error,"Connected trim group is not a valid face or shell; no region created.");
            GProp_GProps props;BRepGProp::SurfaceProperties(region,props);total+=props.Mass();result.push_back(region);
            lines<<QStringLiteral("Region %1: %2 side, %3 faces, %4 mm²").arg(id+1).arg(side[root]>0?QStringLiteral("positive"):QStringLiteral("negative")).arg(static_cast<qulonglong>(queue.size())).arg(props.Mass(),0,'g',10);
        }
        GProp_GProps original;BRepGProp::SurfaceProperties(source,original);
        if(result.size()<2||!std::isfinite(total)||std::abs(total-original.Mass())>std::max(1e-7,original.Mass()*1e-7))return fail(error,"Connected trim area or partition audit failed.");
        *report=QStringLiteral("Connected trim groups based on shared edges (no gap stitching). Source unchanged.\n")+lines.join('\n');*regions=std::move(result);if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(error,QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(error,QString::fromUtf8(e.what()));}
}
} // namespace cad
