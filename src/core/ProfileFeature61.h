#pragma once
// Versioned, exact-reference profile definition. No implicit index rebinding.
#include "ProfileRecipe60.h"
#include "ProfileDependencies61.h"
#include <QMap>
namespace cad::profile61 {
inline QJsonObject encode(const QString& owner,const QString& outputToken,const ProfileSolidRequest54& request){
    return {{"schema","cad-profile-feature-61-v1"},{"owner",owner},{"outputToken",outputToken},{"recipe",profile60::encode(request)}};
}
inline bool decode(const QJsonObject& object,const QString& owner,QString* outputToken,ProfileSolidRequest54* request,QString* error=nullptr){
    auto fail=[&](const QString& text){if(error)*error=text;return false;};
    if(!outputToken||!request||object.size()!=4||object.value("schema").toString()!="cad-profile-feature-61-v1"||owner.isEmpty()||object.value("owner").toString()!=owner||!object.value("outputToken").isString()||object.value("outputToken").toString().isEmpty()||object.value("outputToken").toString().size()>64||!object.value("recipe").isObject())return fail("Invalid tracked profile definition or owner.");
    ProfileSolidRequest54 parsed;
    if(!profile60::decode(object.value("recipe").toObject(),&parsed,error))return false;
    if(parsed.replaceTarget)return fail("Tracked profile definitions cannot replace their input target.");
    std::vector<profiledeps61::Reference> refs;
    auto add=[&](const QString& id,const QString& token){refs.emplace_back(id.toStdString(),token.toStdString());};
    for(const auto& ref:parsed.sections)add(ref.partId,ref.geometryToken);
    for(const auto& ref:parsed.path)add(ref.partId,ref.geometryToken);
    if(parsed.resultMode!=ProfileResult54::NewBody)add(parsed.targetId,parsed.targetToken);
    profiledeps61::Bindings checked;
    if(!profiledeps61::collect(owner.toStdString(),refs,&checked))return fail("Self-reference, inconsistent revision or invalid source identity.");
    *outputToken=object.value("outputToken").toString();*request=std::move(parsed);if(error)error->clear();return true;
}
inline QMap<QString,QString> sources(const ProfileSolidRequest54& request){
    QMap<QString,QString> result;
    for(const auto& ref:request.sections)result.insert(ref.partId,ref.geometryToken);
    for(const auto& ref:request.path)result.insert(ref.partId,ref.geometryToken);
    if(request.resultMode!=ProfileResult54::NewBody)result.insert(request.targetId,request.targetToken);
    return result;
}
inline bool eligible(const Part& p){
    return !p.isSurfaceBody&&!p.shape.IsNull()&&!p.hasParametricDefinition&&!p.hasConstrainedPolygonDefinition&&!p.hasShapeFeatureTree&&!p.hasInterleavedHistory&&!p.hasLinkedBoolean&&!p.hasLinkedSketchExtrusion&&!p.hasInPlaceSketchFeature&&!p.hasFoldedSheetMetalDefinition&&p.linkedFoldedFlatSourceId.isEmpty()&&p.componentDefinitionId.isEmpty()&&p.occurrenceId.isEmpty()&&p.assemblyPath.isEmpty()&&p.assemblyJointType.isEmpty()&&p.industrialStageRecipe36.isEmpty()&&p.cartesianMachineRecipe37.isEmpty()&&p.industrialRobotRecipe38.isEmpty()&&p.bridgeGantryRecipe40.isEmpty()&&p.frameMemberRecipe41.isEmpty();
}
}
