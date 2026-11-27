#include "core/DrawingFabricationTrace.h"
#include <iostream>
#include <stdexcept>
using namespace cad::production;
int checks=0;void req(bool b,const char* m){++checks;if(!b)throw std::runtime_error(m);}
int main(){try{
    std::vector<BodyRecord> old={{"body","geom-old","meta","P-9","A","assembly","type",{}}};
    auto now=old;now[0].geometryToken="geom-new";now[0].revision="B";
    std::vector<SheetRecord> drawingsOld={{"drawing","body",{"body"},true,{},"drawing-old"}};
    auto drawingsNow=drawingsOld;drawingsNow[0].contentToken="drawing-new";
    DrawingInspectionEvidence evidence{"measurement-1","body","geom-new","drawing","drawing-new","caliper-37","inspector-a"};
    FabricationTraceResult report;std::string err;
    req(reviewDrawingToFabricationTrace(old,now,drawingsOld,drawingsNow,{evidence},{"drawing"},&report,&err),"trace valid");
    req(report.readyForUnissuedReview&&report.affectedSheets.size()==1,"full provenance ready for REVIEW only");
    auto unadvancedDrawing=drawingsNow;
    unadvancedDrawing[0].contentToken="drawing-old";
    auto oldEvidence=evidence;oldEvidence.sheetContentToken="drawing-old";
    req(reviewDrawingToFabricationTrace(old,now,drawingsOld,unadvancedDrawing,
        {oldEvidence},{"drawing"},&report,&err),"unchanged drawing revision yields review report");
    req(!report.readyForUnissuedReview,"outdated drawing revision blocks fabrication review");
    req(reviewDrawingToFabricationTrace(old,now,drawingsOld,drawingsNow,{}, {"drawing"},&report,&err),"missing evidence is blocked report");
    req(!report.readyForUnissuedReview,"missing inspection blocked");
    req(reviewDrawingToFabricationTrace(old,now,drawingsOld,drawingsNow,{evidence},{},&report,&err),"missing acknowledgement returned as blocker");
    req(!report.readyForUnissuedReview,"drawing acknowledgement blocked");
    auto prior=report;
    auto stale=evidence;stale.geometryToken="geom-old";
    req(!reviewDrawingToFabricationTrace(old,now,drawingsOld,drawingsNow,{stale},{"drawing"},&report,&err),"stale inspection rejected");
    req(report.blockers==prior.blockers,"stale inspection does not mutate prior report");
    auto invalid=now;invalid[0].revision="A";
    req(reviewDrawingToFabricationTrace(old,invalid,drawingsOld,drawingsNow,{evidence},{"drawing"},&report,&err),"unchanged revision captured as blocker");
    req(!report.readyForUnissuedReview,"unadvanced body revision cannot ship");
    std::cout<<checks<<" drawing-to-fabrication assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
