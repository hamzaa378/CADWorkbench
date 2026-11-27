#pragma once
// Native Windows/OCCT compilation still pending. Manual selection is performed
// against the exact input B-rep of a feature, never against the final body.
// Preview and commit are separate, revision-bound operations.
#include "SceneDocument.h"
#include "ReviewedFeatureCommit.h"
#include <QMap>
#include <QByteArray>
#include <QStringList>
#include <TopoDS_Shape.hxx>
#include <gp_Pnt.hxx>
#include <array>
#include <vector>
namespace cad {
struct ManualFeatureReference31 {
    QString bodyId,featureId,expectedGeometryToken;
    TopoDS_Shape explicitlySelectedInputSubshape;
    std::array<gp_Pnt,3> independentlyVerifiedWitnesses;
    bool edge=false;
    double maximumWitnessDistanceMm=0.001;
    bool engineerSelected=false;
};
struct FeatureReferenceSession31 {
    QString designFingerprint;
    quint64 documentRevision=0;
    QByteArray proposalDigest;
    QString detachedPreview;
    QMap<QString,QString> expectedBodyTokens;
    QMap<QString,QVector<ShapeFeatureNode>> proposals;
};
bool previewReviewedTopologyEdits31(const SceneDocument& document,
    const std::vector<ManualFeatureReference31>& choices,
    FeatureReferenceSession31* session,QString* error=nullptr);
bool commitReviewedTopologyEdits31(SceneDocument& document,
    const FeatureReferenceSession31& session,
    const QStringList& acknowledgedSheets,
    const QStringList& acknowledgedAnnotations,
    ReviewedFeatureCommitReceipt* receipt,QString* error=nullptr);
}
