#include "ReviewedTopologyCommit31.h"
#include "ShapeFeatureTree.h"
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <Standard_Failure.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <cmath>
namespace cad {
namespace {
QByteArray hashProposals(const QMap<QString,QVector<ShapeFeatureNode>>& proposals){
    QJsonObject project;
    for(auto it=proposals.cbegin();it!=proposals.cend();++it){
        QJsonArray array;
        for(const auto& node:it.value()){
            QJsonObject obj;obj.insert("id",node.id);obj.insert("type",node.type);
            obj.insert("suppressed",node.suppressed);
            QJsonArray parents;for(const auto& p:node.inputs)parents.append(p);
            obj.insert("parents",parents);
            QJsonObject params;
            for(auto p=node.parameters.cbegin();p!=node.parameters.cend();++p)
                params.insert(p.key(),p.value());
            obj.insert("params",params);array.append(obj);
        }
        project.insert(it.key(),array);
    }
    return QCryptographicHash::hash(QJsonDocument(project).toJson(QJsonDocument::Compact),
                                     QCryptographicHash::Sha256).toHex();
}
bool prepareChoice(const Part& part,const ManualFeatureReference31& choice,
                   QVector<ShapeFeatureNode>* proposal,QString* error){
    const auto fail=[&](const QString& message){if(error)*error=message;return false;};
    if(!proposal||!part.hasShapeFeatureTree||part.shapeFeatureBase.IsNull()||
       part.geometryToken!=choice.expectedGeometryToken||!choice.engineerSelected||
       choice.explicitlySelectedInputSubshape.IsNull()||
       !std::isfinite(choice.maximumWitnessDistanceMm)||
       choice.maximumWitnessDistanceMm<=0||choice.maximumWitnessDistanceMm>1.0)
        return fail("Missing, changed, or unverified feature reference source.");
    int target=-1;
    for(int i=0;i<proposal->size();++i)
        if((*proposal)[i].id==choice.featureId){target=i;break;}
    if(target<0)return fail("Selected stable feature ID no longer exists.");
    ShapeFeatureNode& node=(*proposal)[target];
    // Only a sequential input can be recovered with the ordinary prefix.
    // A branched or explicitly routed input requires a separate stage selector.
    if(!node.inputs.isEmpty()||node.suppressed)
        return fail("Reference recovery requires an active sequential feature input.");
    const bool edgeTool=node.type=="Fillet selected edge"||node.type=="Chamfer selected edge";
    const bool faceTool=node.type.startsWith("Face ")||node.type=="Open-face shell"||
                        node.type=="Draft face Z";
    if((choice.edge&&!edgeTool)||(!choice.edge&&!faceTool)||
       choice.explicitlySelectedInputSubshape.ShapeType()!=
          (choice.edge?TopAbs_EDGE:TopAbs_FACE))
        return fail("Reference type and supported feature operation disagree.");
    TopoDS_Shape input=part.shapeFeatureBase;
    if(target>0){
        QVector<ShapeFeatureNode> prefix=proposal->mid(0,target);
        if(!rebuildShapeFeatureTree(part.shapeFeatureBase,part.isSurfaceBody,prefix,&input,error))
            return fail("Cannot reconstruct the exact pre-feature B-rep: "+(error?*error:QString()));
    }
    if(input.IsNull()||!BRepCheck_Analyzer(input,true).IsValid())
        return fail("Feature input B-rep is invalid.");
    int index=0;
    if(choice.edge){
        TopTools_IndexedMapOfShape edges;TopExp::MapShapes(input,TopAbs_EDGE,edges);
        index=edges.FindIndex(choice.explicitlySelectedInputSubshape);
    }else{
        for(TopExp_Explorer ex(input,TopAbs_FACE);ex.More();ex.Next()){
            ++index;
            if(ex.Current().IsSame(choice.explicitlySelectedInputSubshape))break;
        }
        bool found=false;
        for(TopExp_Explorer ex(input,TopAbs_FACE);ex.More();ex.Next())
            if(ex.Current().IsSame(choice.explicitlySelectedInputSubshape)){found=true;break;}
        if(!found)index=0;
    }
    if(index<=0)return fail("Selected edge/face is not part of the pre-feature B-rep.");
    try{
        for(int i=0;i<3;++i){
            for(int j=0;j<i;++j)
                if(choice.independentlyVerifiedWitnesses[i].Distance(
                   choice.independentlyVerifiedWitnesses[j])<1e-8)
                    return fail("Independent witnesses must be distinct.");
            BRepExtrema_DistShapeShape distance(
                BRepBuilderAPI_MakeVertex(choice.independentlyVerifiedWitnesses[i]).Shape(),
                choice.explicitlySelectedInputSubshape);
            distance.Perform();
            if(!distance.IsDone()||distance.NbSolution()==0||
               !std::isfinite(distance.Value())||
               distance.Value()>choice.maximumWitnessDistanceMm)
                return fail("Selected reference failed the three OCCT witness checks.");
        }
    }catch(const Standard_Failure&){return fail("OpenCascade witness evaluation failed.");}
    QMap<QString,double> anchor;
    if(choice.edge){
        if(!captureStableEdgeAnchor(input,index,&anchor,error))return false;
        for(auto it=node.parameters.begin();it!=node.parameters.end();)
            if(it.key().startsWith("edge_")||it.key()=="edge_index")it=node.parameters.erase(it);
            else ++it;
        node.parameters.insert("edge_index",index);
    }else{
        if(!capturePlanarFaceAnchor(input,index,&anchor,error))
            return fail("Only independently capturable planar faces can be reselected: "+
                        (error?*error:QString()));
        for(auto it=node.parameters.begin();it!=node.parameters.end();)
            if(it.key().startsWith("face_anchor_")||it.key().startsWith("curved_")||
               it.key()=="face_index")it=node.parameters.erase(it);
            else ++it;
        node.parameters.insert("face_index",index);
    }
    for(auto it=anchor.cbegin();it!=anchor.cend();++it)
        node.parameters.insert(it.key(),it.value());
    return true;
}
}
bool previewReviewedTopologyEdits31(const SceneDocument& document,
        const std::vector<ManualFeatureReference31>& choices,
        FeatureReferenceSession31* session,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!session||choices.empty()||choices.size()>32)
        return fail("Select 1-32 feature references and an output review.");
    FeatureReferenceSession31 next;
    next.designFingerprint=document.designGeometryFingerprint();
    next.documentRevision=document.documentRevisionSerial();
    if(next.designFingerprint.isEmpty())return fail("Document identity unavailable.");
    QSet<QString> selected;
    for(const auto& choice:choices){
        const QString key=choice.bodyId+"/"+choice.featureId;
        if(choice.bodyId.isEmpty()||choice.featureId.isEmpty()||selected.contains(key))
            return fail("Duplicate or invalid feature reference request.");
        selected.insert(key);
        const Part* part=document.find(choice.bodyId);
        if(!part||!document.shapeFeatureTreeCurrent(choice.bodyId))
            return fail("Feature body missing or its saved history is stale.");
        if(!next.proposals.contains(choice.bodyId)){
            next.proposals.insert(choice.bodyId,part->shapeFeatureNodes);
            next.expectedBodyTokens.insert(choice.bodyId,part->geometryToken);
        }
        auto& proposed=next.proposals[choice.bodyId];
        if(!prepareChoice(*part,choice,&proposed,error))return false;
    }
    if(!document.previewShapeFeatureTreesBatch(next.proposals,&next.detachedPreview,error))return false;
    if(next.designFingerprint!=document.designGeometryFingerprint()||
       next.documentRevision!=document.documentRevisionSerial())
        return fail("Document changed during the detached geometry preview.");
    next.proposalDigest=hashProposals(next.proposals);
    *session=std::move(next);
    if(error)error->clear();return true;
}
bool commitReviewedTopologyEdits31(SceneDocument& document,
    const FeatureReferenceSession31& session,const QStringList& acknowledgedSheets,
    const QStringList& acknowledgedAnnotations,
    ReviewedFeatureCommitReceipt* receipt,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!receipt||session.proposals.isEmpty()||
       session.proposalDigest!=hashProposals(session.proposals)||
       document.documentRevisionSerial()!=session.documentRevision||
       document.designGeometryFingerprint()!=session.designFingerprint)
        return fail("Reference-reselection review is stale or has been modified.");
    QString preview;
    if(!document.previewShapeFeatureTreesBatch(session.proposals,&preview,error))return false;
    if(preview!=session.detachedPreview)return fail("Dependent rebuild preview changed after review.");
    ReviewedFeatureCommitReceipt completed;
    if(!commitReviewedFeatureTreesBatch(document,session.proposals,
       session.designFingerprint,session.expectedBodyTokens,
       acknowledgedSheets,acknowledgedAnnotations,&completed,error))return false;
    *receipt=std::move(completed);
    if(error)error->clear();return true;
}
} // namespace cad
