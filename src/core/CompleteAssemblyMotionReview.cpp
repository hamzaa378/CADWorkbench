#include "CompleteAssemblyMotionReview.h"
#include "SceneDocument.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <set>
namespace cad {
bool reviewCompleteSavedAssemblyMotionExact(const SceneDocument& doc,
    const std::vector<complete_motion::BodyEnvelope>& bodyEnvelopes,
    const articulated_review::Settings& settings,const SavedJointPoseAt& poseAt,
    QByteArray* reportJson,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!reportJson||doc.path().isEmpty()||doc.dirty()||!poseAt)
        return fail("Complete motion review requires a saved clean scene and pose solver.");
    std::set<std::string> solidIds;
    QJsonArray excludedSurfaces;
    for(const auto& part:doc.parts()){
        if(part.isSurfaceBody){excludedSurfaces.append(part.id);continue;}
        if(part.shape.IsNull())return fail("Solid body has no geometry: "+part.id);
        if(!solidIds.insert(part.id.toUtf8().toStdString()).second)
            return fail("Duplicate saved solid-body identity.");
    }
    if(solidIds.size()<2||solidIds.size()>32||bodyEnvelopes.size()!=solidIds.size())
        return fail("Supply certified speed and position-error envelopes for every saved solid.");
    for(const auto& b:bodyEnvelopes){
        if(!solidIds.contains(b.bodyId))return fail("Certified motion envelope refers to an unrelated body.");
        const Part* part=doc.find(QString::fromStdString(b.bodyId));
        if(!part||part->geometryToken.toUtf8().toStdString()!=b.geometryToken)
            return fail("Certified envelope is stale relative to saved CAD geometry.");
    }
    std::vector<articulated_review::Pair> pairs;
    std::string why;
    if(!complete_motion::generateAllPairs(bodyEnvelopes,&pairs,&why))
        return fail(QString::fromStdString(why));
    const auto before=doc.designGeometryFingerprint();
    QByteArray original;
    if(!reviewSavedArticulatedPathExact(doc,pairs,settings,poseAt,&original,error))return false;
    if(doc.designGeometryFingerprint()!=before||doc.dirty())
        return fail("Saved CAD document changed while motion was being assessed.");
    QJsonParseError parseError;
    const auto parsed=QJsonDocument::fromJson(original,&parseError);
    if(parseError.error!=QJsonParseError::NoError||!parsed.isObject())
        return fail("Native exact motion report could not be verified.");
    QJsonObject wrapped=parsed.object();
    wrapped.insert("schema","cad-sprint26-full-assembly-motion-review-v1");
    wrapped.insert("source_design_geometry_fingerprint",before);
    wrapped.insert("all_saved_solids_included",true);
    wrapped.insert("pair_count",static_cast<int>(pairs.size()));
    wrapped.insert("excluded_surface_bodies",excludedSurfaces);
    wrapped.insert("status",wrapped.value("all_pairs_certified_clear").toBool(false)?
        "CLEAR_UNDER_INDEPENDENT_BOUNDS":"ENGINEERING_REVIEW_REQUIRED");
    wrapped.insert("manufacturing_or_safety_certification",false);
    *reportJson=QJsonDocument(wrapped).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
} // namespace cad
