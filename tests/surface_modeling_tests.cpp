#include "core/SurfaceModeling.h"

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopoDS.hxx>
#include <gp_Pnt.hxx>
#include <gp_Circ.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>

#include <cstdlib>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
int assertions=0;
void require(bool condition,const char* message){
    ++assertions;
    if(!condition)throw std::runtime_error(message);
}

TopoDS_Wire regularWire(int count,double z){
    if(count<3)throw std::runtime_error("Invalid regular-wire test fixture.");
    BRepBuilderAPI_MakePolygon wire;
    for(int i=0;i<count;++i){
        const double theta=2.0*std::numbers::pi*i/count;
        wire.Add(gp_Pnt(5.0*std::cos(theta),5.0*std::sin(theta),z));
    }
    wire.Close();
    if(!wire.IsDone())throw std::runtime_error("Regular-wire test fixture could not close.");
    return wire.Wire();
}
TopoDS_Wire squareWire(double z){
    const gp_Pnt points[]={{0,0,z},{10,0,z},{10,10,z},{0,10,z}};
    BRepBuilderAPI_MakeWire wire;
    for(int i=0;i<4;++i)wire.Add(BRepBuilderAPI_MakeEdge(points[i],points[(i+1)%4]).Edge());
    if(!wire.IsDone())throw std::runtime_error("Could not make surface-shell test wire.");
    return wire.Wire();
}
}

int main(){
    try{
        const TopoDS_Edge first=BRepBuilderAPI_MakeEdge(gp_Pnt(0,0,0),gp_Pnt(10,0,0)).Edge();
        const TopoDS_Edge second=BRepBuilderAPI_MakeEdge(gp_Pnt(0,0,5),gp_Pnt(10,0,5)).Edge();
        TopoDS_Face face;QString error;
        require(cad::makeRuledSurface(first,second,&face,&error),"Could not create ruled face between parallel edges.");
        require(!face.IsNull()&&BRepCheck_Analyzer(face).IsValid(),"Ruled edge surface is null or invalid.");
        GProp_GProps faceProperties;BRepGProp::SurfaceProperties(face,faceProperties);
        require(std::abs(faceProperties.Mass()-50.0)<1e-7,"Ruled face area is not the expected 50 mm².");

        TopoDS_Shell shell;
        require(cad::makeRuledSurfaceShell(squareWire(0),squareWire(5),&shell,&error),
                "Could not create ruled shell between matching closed wires.");
        require(!shell.IsNull()&&BRepCheck_Analyzer(shell).IsValid(),"Ruled surface shell is null or invalid.");
        GProp_GProps shellProperties;BRepGProp::SurfaceProperties(shell,shellProperties);
        require(std::abs(shellProperties.Mass()-200.0)<1e-6,"Ruled shell area is not the expected 200 mm².");

        TopoDS_Face extrudedSurface;
        require(cad::makeExtrudedSurface(first,gp_Vec(0,0,5),&extrudedSurface,&error),
                "Could not extrude a surface from a profile edge.");
        require(!extrudedSurface.IsNull()&&BRepCheck_Analyzer(extrudedSurface).IsValid(),
                "Extruded surface face is null or invalid.");
        GProp_GProps extrusionProperties;BRepGProp::SurfaceProperties(extrudedSurface,extrusionProperties);
        require(std::abs(extrusionProperties.Mass()-50.0)<1e-7,
                "Extruded surface area is not the expected 50 mm².");
        TopoDS_Face preservedExtrusion=extrudedSurface;
        require(!cad::makeExtrudedSurface(first,gp_Vec(0,0,0),&preservedExtrusion,&error)&&
                preservedExtrusion.IsSame(extrudedSurface),
                "Zero-length extrusion was accepted or changed the existing output face.");

        const TopoDS_Edge revolveProfile=BRepBuilderAPI_MakeEdge(gp_Pnt(2,0,0),gp_Pnt(2,0,5)).Edge();
        const gp_Ax1 revolveAxis(gp_Pnt(0,0,0),gp_Dir(0,0,1));
        TopoDS_Face revolvedSurface;
        require(cad::makeRevolvedSurface(revolveProfile,revolveAxis,std::numbers::pi/2,&revolvedSurface,&error),
                "Could not revolve a surface profile around an axis.");
        require(!revolvedSurface.IsNull()&&BRepCheck_Analyzer(revolvedSurface).IsValid(),
                "Revolved surface face is null or invalid.");
        GProp_GProps revolutionProperties;BRepGProp::SurfaceProperties(revolvedSurface,revolutionProperties);
        require(std::abs(revolutionProperties.Mass()-5.0*std::numbers::pi)<1e-6,
                "Quarter-turn revolved surface area is incorrect.");
        TopoDS_Face preservedRevolution=revolvedSurface;
        require(!cad::makeRevolvedSurface(revolveProfile,revolveAxis,0.0,&preservedRevolution,&error)&&
                preservedRevolution.IsSame(revolvedSurface),
                "Zero-angle revolution was accepted or changed the existing output face.");

        const TopoDS_Face planarFace=BRepBuilderAPI_MakeFace(squareWire(0)).Face();
        TopoDS_Shape offsetSurface;
        require(cad::makeOffsetSurface(planarFace,2.0,1e-5,&offsetSurface,&error),
                "Could not offset a planar surface face.");
        require(!offsetSurface.IsNull()&&BRepCheck_Analyzer(offsetSurface).IsValid(),
                "Offset surface is null or invalid.");
        GProp_GProps offsetProperties;BRepGProp::SurfaceProperties(offsetSurface,offsetProperties);
        require(std::abs(offsetProperties.Mass()-100.0)<1e-6,
                "Offsetting a planar surface changed its expected area.");
        TopoDS_Shape preservedOffset=offsetSurface;
        require(!cad::makeOffsetSurface(planarFace,0.0,1e-5,&preservedOffset,&error)&&
                preservedOffset.IsSame(offsetSurface),
                "Zero-distance surface offset was accepted or changed the existing output shape.");

        TopoDS_Face extendedSurface;
        require(cad::extendSurfaceFace(planarFace,1.0,true,true,true,true,&extendedSurface,&error),
                "Could not extend the planar surface face on all four UV sides.");
        require(!extendedSurface.IsNull()&&BRepCheck_Analyzer(extendedSurface).IsValid(),
                "Extended surface face is null or invalid.");
        GProp_GProps extensionProperties;BRepGProp::SurfaceProperties(extendedSurface,extensionProperties);
        require(extensionProperties.Mass()>100.0,
                "Extending all sides did not increase the planar face area.");
        TopoDS_Face preservedExtension=extendedSurface;
        require(!cad::extendSurfaceFace(planarFace,1.0,false,false,false,false,&preservedExtension,&error)&&
                preservedExtension.IsSame(extendedSurface),
                "An extension without selected sides was accepted or changed the output face.");

        TopoDS_Shell loftedShell;
        const std::vector<TopoDS_Wire> sections{squareWire(0),squareWire(5),squareWire(10)};
        require(cad::makeLoftedSurfaceShell(sections,&loftedShell,&error),
                "Could not loft a surface through three ordered section wires.");
        require(!loftedShell.IsNull()&&BRepCheck_Analyzer(loftedShell).IsValid(),
                "Lofted surface shell is null or invalid.");
        GProp_GProps loftedProperties;BRepGProp::SurfaceProperties(loftedShell,loftedProperties);
        require(std::abs(loftedProperties.Mass()-400.0)<1e-5,
                "Three-section square loft did not produce the expected lateral surface area.");
        // A real loft must accept unlike section topologies instead of
        // imposing a rectangle-only or equal-edge-count restriction.
        TopoDS_Shell mixedLoft;
        require(cad::makeLoftedSurfaceShell({regularWire(3,0),regularWire(4,8),regularWire(6,16)},
                                             &mixedLoft,&error),
                "Mixed triangle/square/hexagon section loft failed.");
        require(!mixedLoft.IsNull()&&BRepCheck_Analyzer(mixedLoft).IsValid(),
                "Mixed-profile loft returned invalid geometry.");
        GProp_GProps mixedArea;BRepGProp::SurfaceProperties(mixedLoft,mixedArea);
        require(std::isfinite(mixedArea.Mass())&&mixedArea.Mass()>1e-6,
                "Mixed-profile loft must have positive surface area.");
        TopoDS_Shell mixedRuled;
        require(cad::makeRuledSurfaceShell(regularWire(3,0),regularWire(4,8),
                                           &mixedRuled,&error),
                "Ruled shell must accept different polygon edge counts.");
        require(!mixedRuled.IsNull()&&BRepCheck_Analyzer(mixedRuled).IsValid(),
                "Mixed-profile ruled shell is invalid.");
        TopoDS_Shell preservedLoft=loftedShell;
        require(!cad::makeLoftedSurfaceShell({squareWire(0)},&preservedLoft,&error)&&
                preservedLoft.IsSame(loftedShell)&&error.contains("at least two"),
                "A single loft section was accepted or changed the existing output shell.");
        require(!cad::makeLoftedSurfaceShell({squareWire(0),TopoDS_Wire{}},&preservedLoft,&error)&&
                preservedLoft.IsSame(loftedShell),
                "An invalid loft section was accepted or changed the existing output shell.");
        require(!cad::makeLoftedSurfaceShell(sections,nullptr,&error),
                "Null loft-shell output was accepted.");

        TopoDS_Face preserved=face;
        require(!cad::makeRuledSurface(TopoDS_Edge{},second,&preserved,&error)&&preserved.IsSame(face),
                "Rejected edge input changed the caller's existing output face.");
        require(!cad::makeRuledSurface(first,second,nullptr,&error),"Null ruled-face output was accepted.");

        BRepBuilderAPI_MakeWire mismatchedWire;
        mismatchedWire.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(0,0,10),gp_Pnt(5,0,10)).Edge());
        mismatchedWire.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(5,0,10),gp_Pnt(10,0,10)).Edge());
        // A *closed* square and an *open* line cannot form one coherent ruled
        // shell. This is different from valid closed triangle/square lofts.
        require(!mismatchedWire.Wire().Closed()&&squareWire(0).Closed(),
                "The open/closed regression fixture has the wrong topology.");
        TopoDS_Shell preservedShell=shell;
        require(!cad::makeRuledSurfaceShell(squareWire(0),mismatchedWire.Wire(),&preservedShell,&error)&&
                preservedShell.IsSame(shell)&&error.contains("both be closed or both be open"),
                "An open/closed ruled shell was accepted or changed the existing output.");
        TopoDS_Shell preservedMixedLoft=loftedShell;
        require(!cad::makeLoftedSurfaceShell({squareWire(0),mismatchedWire.Wire()},
                                               &preservedMixedLoft,&error)&&
                preservedMixedLoft.IsSame(loftedShell)&&error.contains("all be closed or all be open"),
                "An open/closed loft was accepted or changed the existing output.");
        // Unlike edge counts are still supported for matching open boundaries.
        BRepBuilderAPI_MakeWire secondOpen;
        secondOpen.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(0,0,15),gp_Pnt(10,0,15)).Edge());
        TopoDS_Shell openRuledShell;
        require(cad::makeRuledSurfaceShell(mismatchedWire.Wire(),secondOpen.Wire(),
                                            &openRuledShell,&error),
                "Open ruled-shell boundaries with unequal edge counts were rejected.");
        require(!openRuledShell.IsNull()&&BRepCheck_Analyzer(openRuledShell).IsValid(),
                "Open ruled-shell geometry with unequal edge counts is invalid.");
        require(!cad::makeRuledSurfaceShell(squareWire(0),squareWire(5),nullptr,&error),
                "Null ruled-shell output was accepted.");
        std::vector<TopoDS_Edge> boundary;
        const std::vector<gp_Pnt> points{{0,0,0},{10,0,0},{10,8,0},{0,8,0}};
        for(size_t i=0;i<points.size();++i)boundary.push_back(BRepBuilderAPI_MakeEdge(points[i],points[(i+1)%points.size()]).Edge());
        boundary[1].Reverse();TopoDS_Face patch;
        require(cad::makeBoundaryPatch64(boundary,&patch,&error),"S64 boundary fill failed.");
        GProp_GProps patchArea;BRepGProp::SurfaceProperties(patch,patchArea);
        require(BRepCheck_Analyzer(patch).IsValid()&&std::abs(patchArea.Mass()-80)<1e-3,"S64 planar patch area.");
        // Reproduce a non-cyclic selection enumeration (opposite edges first).
        std::vector<TopoDS_Edge> shuffled{boundary[0],boundary[2],boundary[1],boundary[3]};
        TopoDS_Face shuffledPatch;
        require(cad::makeBoundaryPatch64(shuffled,&shuffledPatch,&error),"S65 HF1 unordered boundary fill failed.");
        GProp_GProps shuffledArea;BRepGProp::SurfaceProperties(shuffledPatch,shuffledArea);
        require(BRepCheck_Analyzer(shuffledPatch).IsValid()&&std::abs(shuffledArea.Mass()-80)<1e-3,"S65 HF1 shuffled patch area.");
        // Exercise the exact construction class in the recorded UI fixture:
        // an extruded edge, whose kernel traversal is not necessarily cyclic.
        TopoDS_Face rectangleFixture;
        const auto fixtureEdge=BRepBuilderAPI_MakeEdge(gp_Pnt(60,40,10),gp_Pnt(0,40,10)).Edge();
        require(cad::makeExtrudedSurface(fixtureEdge,gp_Vec(0,40,0),&rectangleFixture,&error),"S65 HF1 extruded fixture.");
        std::vector<TopoDS_Edge> fixtureEdges;
        for(TopExp_Explorer exp(rectangleFixture,TopAbs_EDGE);exp.More();exp.Next())fixtureEdges.push_back(TopoDS::Edge(exp.Current()));
        TopoDS_Face fixturePatch;require(fixtureEdges.size()==4&&cad::makeBoundaryPatch64(fixtureEdges,&fixturePatch,&error),"S65 HF1 fixture traversal fill.");
        GProp_GProps fixtureArea;BRepGProp::SurfaceProperties(fixturePatch,fixtureArea);
        require(BRepCheck_Analyzer(fixturePatch).IsValid()&&std::abs(fixtureArea.Mass()-2400)<1e-3,"S65 HF1 actual fixture area.");
        auto duplicate=boundary;duplicate.push_back(boundary[0]);TopoDS_Face preservedBoundaryPatch=patch;
        require(!cad::makeBoundaryPatch64(duplicate,&preservedBoundaryPatch,&error)&&preservedBoundaryPatch.IsSame(patch),"S65 HF1 duplicate rejection preserves output.");
        auto openBoundary=boundary;openBoundary.pop_back();TopoDS_Face preservePatch=patch;
        require(!cad::makeBoundaryPatch64(openBoundary,&preservePatch,&error)&&preservePatch.IsSame(patch),"S64 open boundary rejection preserves output.");
        // S66: explicit face topology is independent of camera/edge picking.
        TopoDS_Face explicitPatch;
        require(cad::makeFaceBoundaryPatch66(rectangleFixture,&explicitPatch,&error)&&!explicitPatch.IsSame(rectangleFixture),"S66 detached face boundary.");
        GProp_GProps explicitArea;BRepGProp::SurfaceProperties(explicitPatch,explicitArea);
        require(std::abs(explicitArea.Mass()-2400)<1e-6,"S66 exact planar area.");
        const auto circleWire=BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(0,0,0),gp_Dir(0,0,1)),2)).Edge()).Wire();
        const auto disk=BRepBuilderAPI_MakeFace(circleWire).Face();
        TopoDS_Face diskPatch;require(cad::makeFaceBoundaryPatch66(disk,&diskPatch,&error)&&!diskPatch.IsSame(disk),"S66 single-edge circular boundary.");
        GProp_GProps diskArea;BRepGProp::SurfaceProperties(diskPatch,diskArea);
        require(std::abs(diskArea.Mass()-4*std::numbers::pi)<1e-6,"S66 exact circular area.");
        BRepBuilderAPI_MakeFace annulusBuilder(squareWire(0));
        // Hole loop lies within the 10 x 10 square and is oriented oppositely.
        auto hole=BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(5,5,0),gp_Dir(0,0,1)),2)).Edge()).Wire();hole.Reverse();annulusBuilder.Add(hole);
        TopoDS_Face retained=explicitPatch;require(!cad::makeFaceBoundaryPatch66(annulusBuilder.Face(),&retained,&error)&&retained.IsSame(explicitPatch),"S66 inner loop rejection preserves output.");
        require(!cad::makeFaceBoundaryPatch66(TopoDS_Face{},&retained,&error)&&retained.IsSame(explicitPatch),"S66 null source rejection.");
        require(!cad::makeFaceBoundaryPatch66(rectangleFixture,nullptr,&error),"S66 null output rejection.");
        auto mixed=boundary;mixed[0]=BRepBuilderAPI_MakeEdge(gp_Pnt(0,0,10),gp_Pnt(10,0,10)).Edge();
        require(!cad::makeBoundaryPatch64(mixed,&retained,&error)&&error.contains("nearest")&&retained.IsSame(explicitPatch),"S66 mixed-depth edge diagnostics.");
        // C78: detached sewing, real pcurve witnesses, sharp seam and rollback.
        const auto edgeA=BRepBuilderAPI_MakeEdge(gp_Pnt(0,0,0),gp_Pnt(10,0,0)).Edge();
        const auto edgeB=BRepBuilderAPI_MakeEdge(gp_Pnt(0,5,0),gp_Pnt(10,5,0)).Edge();
        TopoDS_Face planarA,planarB,sharpB;
        require(cad::makeExtrudedSurface(edgeA,gp_Vec(0,5,0),&planarA,&error)&&cad::makeExtrudedSurface(edgeB,gp_Vec(0,5,0),&planarB,&error)&&cad::makeExtrudedSurface(edgeB,gp_Vec(0,0,5),&sharpB,&error),"C78 seam fixtures");
        TopoDS_Shell reviewed;QString seamReport;
        require(cad::reviewSewnSurface78({planarA,planarB},.01,.001,1,11,&reviewed,&seamReport,&error)&&!reviewed.IsNull(),"C78 detached sewing");
        require(seamReport.contains("SAMPLED_TANGENT")&&seamReport.contains("free edges: 6"),"C78 planar tangent seam");
        const auto before=reviewed;const auto reportBefore=seamReport;
        require(!cad::reviewSewnSurface78({planarA,planarB},.01,.001,1,2,&reviewed,&seamReport,&error)&&reviewed.IsSame(before)&&seamReport==reportBefore,"C78 review rollback");
        require(cad::reviewSewnSurface78({planarA,sharpB},.01,.001,1,11,&reviewed,&seamReport,&error)&&seamReport.contains("SAMPLED_POSITION_ONLY"),"C78 sharp seam witness");
        require(BRepCheck_Analyzer(planarA).IsValid()&&BRepCheck_Analyzer(planarB).IsValid(),"C78 sources remain valid");
        std::vector<TopoDS_Face> split78;QString splitReport;
        require(cad::splitSurfaceAtPlane78(planarA,gp_Pln(gp_Pnt(4,0,0),gp_Dir(1,0,0)),&split78,&splitReport,&error)&&split78.size()==2,"C78 plane split");
        double total78=0;for(const auto& f:split78){GProp_GProps p;BRepGProp::SurfaceProperties(f,p);total78+=p.Mass();}
        require(std::abs(total78-50)<1e-6,"C78 split area conservation");
        require(!cad::splitSurfaceAtPlane78(planarA,gp_Pln(gp_Pnt(100,0,0),gp_Dir(1,0,0)),&split78,&splitReport,&error)&&split78.size()==2,"C78 no-op split rollback");
        require(cad::reviewSewnSurface78({planarA,planarB},.01,.001,1,11,&reviewed,&seamReport,&error),"C80 shell fixture");
        // The adjoining faces occupy successive Y strips; X=4 crosses both.
        require(cad::splitSurfaceAtPlane80(reviewed,gp_Pln(gp_Pnt(4,0,0),gp_Dir(1,0,0)),&split78,&splitReport,&error)&&split78.size()==4,"C80 shell face fragments");
        require(cad::splitSurfaceAtPlane80(reviewed,gp_Pln(gp_Pnt(0,2,0),gp_Dir(0,1,0)),&split78,&splitReport,&error)&&split78.size()==3,"C81 split one of two adjoining faces");
        // C81: cut across both adjoining faces, retain two connected shells.
        std::vector<TopoDS_Shape> regions;QString groupReport;
        require(cad::splitSurfaceRegions81(reviewed,gp_Pln(gp_Pnt(4,0,0),gp_Dir(1,0,0)),&regions,&groupReport,&error)&&regions.size()==2,"C81 connected trimmed regions");
        double area81=0;for(const auto& r:regions){require(r.ShapeType()==TopAbs_SHELL&&BRepCheck_Analyzer(r).IsValid(),"C81 valid connected trimmed shell");GProp_GProps props;BRepGProp::SurfaceProperties(r,props);area81+=props.Mass();}
        require(std::abs(area81-100)<1e-6,"C81 connected region area");
        require(!cad::splitSurfaceRegions81(reviewed,gp_Pln(gp_Pnt(100,0,0),gp_Dir(1,0,0)),&regions,&groupReport,&error)&&regions.size()==2,"C81 invalid split rollback");
        std::cout<<"PASS: "<<assertions<<" surface-modeling assertions\n";
        return EXIT_SUCCESS;
    }catch(const std::exception& error){
        std::cerr<<"FAIL after "<<assertions<<" assertions: "<<error.what()<<'\n';
        return EXIT_FAILURE;
    }
}
