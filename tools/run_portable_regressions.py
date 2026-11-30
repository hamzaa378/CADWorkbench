#!/usr/bin/env python3
"""Build and execute C++ standard-library-only regression suites.

Never replaces the 130 native Windows CTests. Artifacts go in a temporary
folder, not inside the source tree.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor, as_completed

ROOT=Path(__file__).resolve().parents[1]
SOURCES=(
    "planar_placement87_portable_tests.cpp",
    "d88_engineering_portable_tests.cpp",
    "d89_engineering_portable_tests.cpp",
    "pocket_profiles90_portable_tests.cpp",
    "dimensional_inspection86_portable_tests.cpp",
    "nominal_datum86_portable_tests.cpp",
    "manufacturing_job85_portable_tests.cpp",
    "manufacturing82_portable_tests.cpp",
    "manufacturing81_portable_tests.cpp",
    "folded_manufacture79_portable_tests.cpp",
    "manufacturing_stock80_portable_tests.cpp",
    "manufacturing_review78_portable_tests.cpp",
    "assembly_gap_closure76_portable_tests.cpp",
    "articulated_assembly_v170_tests.cpp",
    "joint_reassociation75_portable_tests.cpp",
    "geometry_witness74_portable_tests.cpp",
    "arbitrary_axis_pattern73_portable_tests.cpp",
    "assembly_pattern72_portable_tests.cpp",
    "cylinder_joint_anchor71_portable_tests.cpp",
    "multi_loop_history70_portable_tests.cpp",
    "multi_loop_review69_portable_tests.cpp",
    "engineering66_69_portable_tests.cpp",
    "integration64_portable_tests.cpp",
    "mechanical_geometry63_portable_tests.cpp",
    "component_revision62_portable_tests.cpp",
    "profile_dependencies61_portable_tests.cpp",
    "planar_engineering60_portable_tests.cpp",
    "metric_clearance_and_search_portable_tests.cpp",
    "directional_hole_span_portable_tests.cpp",
    "face_machining_datum_portable_tests.cpp",
    "assembly_network_structure_audit_tests.cpp",
    "sheet_metal_bend_sequence_audit_tests.cpp",
    "sketch_constraint_diagnostics_portable_tests.cpp",
    "stock_sheet_layout_portable_tests.cpp",
    "stock_material_compatibility_portable_tests.cpp",
    "joint_drive_coupling_portable_tests.cpp",
    "joint_motion_interpolation_portable_tests.cpp",
    "joint_keyframe_rate_audit_portable_tests.cpp",
    "stock_contour_metrics_portable_tests.cpp",
    "stock_contour_nesting_portable_tests.cpp",
    "simultaneous_proximity_portable_tests.cpp",
    "articulated_frame_euler_portable_tests.cpp",
    "folded_contour_topology_portable_tests.cpp",
    "refold_geometry_audit_portable_tests.cpp",
    "manufacturing_hole_patterns_portable_tests.cpp",
    # The real model-dependency DAG and its causal rebuild trace are kernel-
    # independent but split across a .h/.cpp pair, so compile both here.
    "linked_body_graph_v170_tests.cpp",
    "plane_offset_mate_portable_tests.cpp",
    "five_feature_engineering_portable_tests.cpp",
    "bend_coupon_calibration_portable_tests.cpp",
    "design_browser_query_portable_tests.cpp",
    # Backend-only engineering increment: mate mobility, synchronized bounded
    # quintic motion and deterministic incremental regeneration waves.
    "backend_mobility_portable_tests.cpp",
    "backend_quintic_motion_portable_tests.cpp",
    "backend_rebuild_waves_portable_tests.cpp",
    "assembly_tolerance_budget_portable_tests.cpp",
    # Sprint 3: actual new engineering worksheet + drawing freshness APIs,
    # randomized deterministic property suites, and sheet bend stress.
    "tolerance_rescue_plan_portable_tests.cpp",
    "drawing_reference_audit_portable_tests.cpp",
    "tolerance_rescue_properties_portable_tests.cpp",
    "drawing_reference_stress_portable_tests.cpp",
    "sheet_metal_bend_properties_portable_tests.cpp",
    # Development pass 1: numeric witness and fit arithmetic hardening.
    "geometry_numeric_stability_portable_tests.cpp",
    # Development pass 2: constrained shop tolerance allocation.
    "shop_tolerance_allocation_portable_tests.cpp",
    # Development pass 3: continuous translational broad-phase motion safety.
    "motion_swept_clearance_portable_tests.cpp",
    # Sprint 6: production route-consensus check and staged commit invariants.
    "reference_route_consensus_portable_tests.cpp",
    "atomic_rebuild_guard_portable_tests.cpp",
    "hole_position_inspection_portable_tests.cpp",
    "rigid_motion_speed_bound_portable_tests.cpp",
    "hole_inspection_workflow_portable_tests.cpp",
    "order_invariant_swept_portable_tests.cpp",
    "hole_revision_impact_portable_tests.cpp",
    "drawing_revision_impact_portable_tests.cpp",
    "linked_flat_development_audit_portable_tests.cpp",
    # Sprint 20: backend-only engineering source additions, no UI/CAD build.
    "feature_rebuild_transaction_portable_tests.cpp",
    "hole_pattern_tolerance_review_portable_tests.cpp",
    "drawing_review_gate_portable_tests.cpp",
    "bend_process_planner_portable_tests.cpp",
    "thermal_assembly_fit_portable_tests.cpp",
    # Sprint 21: real revision impact, continuous multi-body safety screening
    # and cross-discipline manufacturing work order preflight.
    "production_change_impact_portable_tests.cpp",
    "assembly_trajectory_risk_portable_tests.cpp",
    "production_work_order_gate_portable_tests.cpp",
    # Sprint 22: detached artifact rebuild, curved-motion conservative
    # envelopes, revision-controlled release review and randomized stress.
    "detached_feature_artifact_portable_tests.cpp",
    "articulated_motion_safety_portable_tests.cpp",
    "manufacturing_release_review_portable_tests.cpp",
    "sprint22_engineering_stress_portable_tests.cpp",
    # Sprint 23: real SceneDocument review gates, portable policy tests.
    "reviewed_feature_commit_policy_portable_tests.cpp",
    "change_handoff_gate_portable_tests.cpp",
    "configuration_release_matrix_portable_tests.cpp",
    # Sprint 24: exact translational narrow phase and paired-revision source binding.
    "rigid_transfer_narrowphase_portable_tests.cpp",
    "change_release_preflight_portable_tests.cpp",
    # Sprint 25: high-impact integrated workflows and reliability stress.
    "articulated_exact_path_portable_tests.cpp",
    "topology_revision_ledger_portable_tests.cpp",
    "drawing_fabrication_trace_portable_tests.cpp",
    "assembly_configuration_safety_portable_tests.cpp",
    "document_recovery_policy_portable_tests.cpp",
    "sprint25_complex_stress_portable_tests.cpp",
    # Sprint 26: review-bound edits, comprehensive solid motion and safe recovery.
    "feature_edit_session_policy_portable_tests.cpp",
    "complete_assembly_motion_policy_portable_tests.cpp",
    "recovery_restore_policy_portable_tests.cpp",
    # Sprint 27: stable sketch entity topology and multi-sketch review permits.
    "sketch_topology_revision_portable_tests.cpp",
    "sketch_batch_review_portable_tests.cpp",
    # Sprint 28: staged kernel lineage, 1,024-node failure triage,
    # 300-body revision propagation and unified review policy.
    "topology_lineage_review_portable_tests.cpp",
    "dependency_repair_advisor_portable_tests.cpp",
    "engineering_revision_cascade_portable_tests.cpp",
    "engineering_change_gate_portable_tests.cpp",
    # Sprint 29: strict multi-witness kernel lineage, articulated world poses,
    # and full revision-chain evidence before any engineering release.
    "multi_witness_lineage_29_portable_tests.cpp",
    "assembly_joint_pose_planner_29_portable_tests.cpp",
    "engineering_revision_chain_29_portable_tests.cpp",
    # Sprint 30: memory-budgeted incremental rebuild, verified revision journal,
    # shop multi-flange policy, and manual drawing reattachment review.
    "incremental_regeneration_30_portable_tests.cpp",
    "revision_journal_30_portable_tests.cpp",
    "sheet_metal_workflow_30_portable_tests.cpp",
    "drawing_reassociation_30_portable_tests.cpp",
    "large_document_load_30_portable_tests.cpp",
    # Sprint 31: staged execution, drawing revision obligations and real autosave cadence.
    "atomic_regeneration_31_portable_tests.cpp",
    "drawing_cascade_31_portable_tests.cpp",
    "autosave_policy_31_portable_tests.cpp",
    "autosave_journal_31_portable_tests.cpp",
    # Sprint 32: audited recoverability and safe restore selection.
    "recovery_catalog_32_portable_tests.cpp",
    "robot_arm_34_portable_tests.cpp",
    "industrial_shaft_35_portable_tests.cpp",
    "industrial_linear_stage_36_portable_tests.cpp",
    "cartesian_machine_37_portable_tests.cpp",
    "industrial_robot_38_portable_tests.cpp",
    "engineering_equations_39_portable_tests.cpp",
    "robot_pose_ik_39_portable_tests.cpp",
    "linear_stock_plan_39_portable_tests.cpp",
    "bridge_gantry_40_portable_tests.cpp",
    "industrial_design_41_portable_tests.cpp",
    "conveyor_engineering_45_portable_tests.cpp",
    "conveyor_machine_46_portable_tests.cpp",
    "assembly_composition_47_portable_tests.cpp",
    "gap_closure_48_portable_tests.cpp",
    "engineering_foundations_49_portable_tests.cpp",
    "engineering_integration_50_portable_tests.cpp",
    "engineering_reuse_52_portable_tests.cpp",
)

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--compiler",default=None,help="g++ or clang++ (default: auto-detect)")
    parser.add_argument("--jobs",type=int,default=1,help="Parallel compile jobs (1-4; default sequential)")
    parser.add_argument("--only",default=None,
        help="Comma-separated portable source basenames for a focused rerun")
    args=parser.parse_args()
    selected=SOURCES
    if args.only:
        requested=[part.strip() for part in args.only.split(",") if part.strip()]
        if not requested or len(requested)!=len(set(requested)) or any(x not in SOURCES for x in requested):
            parser.error("--only must contain unique names registered in SOURCES")
        selected=tuple(requested)
    if args.jobs<1 or args.jobs>4:
        parser.error("--jobs must be between 1 and 4")
    compiler=args.compiler or next((name for name in ("g++","clang++") if shutil.which(name)),None)
    if not compiler or not shutil.which(compiler):
        raise SystemExit("Missing g++/clang++: portable regressions NOT run")
    with tempfile.TemporaryDirectory(prefix="cad_v170_portable_") as folder:
        def compile_and_run(name):
            source=ROOT/"tests"/name
            if not source.is_file():
                raise RuntimeError(f"Missing portable regression: {source}")
            executable=Path(folder)/source.stem
            extra=[str(ROOT/"src/core/LinkedBodyGraph.cpp")] if name in ("linked_body_graph_v170_tests.cpp","backend_rebuild_waves_portable_tests.cpp","profile_dependencies61_portable_tests.cpp") else []
            if name in ("engineering_equations_39_portable_tests.cpp","engineering_foundations_49_portable_tests.cpp","engineering_reuse_52_portable_tests.cpp"):
                extra=[str(ROOT/"src/core/ParametricStudy.cpp")]
            if name=="production_work_order_gate_portable_tests.cpp":
                extra=[str(ROOT/"src/core/WorkshopEngineering.cpp")]
            if name in ("detached_feature_artifact_portable_tests.cpp",
                        "sprint22_engineering_stress_portable_tests.cpp"):
                extra=[str(ROOT/"src/core/FeatureDependencyPlan.cpp")]
            if name in ("manufacturing_release_review_portable_tests.cpp",
                        "configuration_release_matrix_portable_tests.cpp"):
                extra=[str(ROOT/"src/core/WorkshopEngineering.cpp")]
            if name=="change_release_preflight_portable_tests.cpp":
                extra=[str(ROOT/"src/core/WorkshopEngineering.cpp")]
            if name in ("feature_rebuild_transaction_portable_tests.cpp",
                        "sprint25_complex_stress_portable_tests.cpp"):
                extra=[str(ROOT/"src/core/FeatureDependencyPlan.cpp")]
            if name in ("assembly_tolerance_budget_portable_tests.cpp",
                        "tolerance_rescue_plan_portable_tests.cpp",
                        "tolerance_rescue_properties_portable_tests.cpp",
                        "geometry_numeric_stability_portable_tests.cpp",
                        "shop_tolerance_allocation_portable_tests.cpp",
                        "thermal_assembly_fit_portable_tests.cpp"):
                extra=[str(ROOT/"src/core/WorkshopEngineering.cpp")]
            if name in ("rigid_motion_speed_bound_portable_tests.cpp", "joint_reassociation75_portable_tests.cpp"):
                extra=[str(ROOT/"src/core/AdaptiveMotionScan.cpp")]
            if name=="plane_offset_mate_portable_tests.cpp":
                extra=[str(ROOT/"src/core/AssemblyMateSolver.cpp"),
                       str(ROOT/"src/core/AssemblyConstraintNetwork.cpp")]
            if name in ("assembly_gap_closure76_portable_tests.cpp", "articulated_assembly_v170_tests.cpp"):
                extra=[str(ROOT/"src/core"/x) for x in ("ArticulatedAssemblyNetwork.cpp", "AssemblyConstraintNetwork.cpp", "AssemblyMateSolver.cpp", "AdaptiveMotionScan.cpp")]
            command=[compiler,"-std=c++20","-O1","-I",str(ROOT/"src"),str(source),*extra,"-o",str(executable)]
            build=subprocess.run(command,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
            if build.returncode:
                raise RuntimeError(f"COMPILE FAILURE {name} (exit {build.returncode})\n{build.stdout}")
            run=subprocess.run([str(executable)],text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
            if run.returncode:
                raise RuntimeError(f"TEST FAILURE {name} (exit {run.returncode})\n{run.stdout}")
            return f"PASS {name}\n{run.stdout.strip()}"
        # Parallel jobs speed development feedback but every executable must
        # finish successfully before reporting a single aggregate PASS.
        if args.jobs==1:
            for name in selected:
                print(compile_and_run(name),flush=True)
        else:
            with ThreadPoolExecutor(max_workers=args.jobs) as executor:
                futures={executor.submit(compile_and_run,name):name for name in selected}
                errors=[]
                for future in as_completed(futures):
                    try:
                        print(future.result(),flush=True)
                    except Exception as exc:
                        errors.append((futures[future],str(exc)))
                if errors:
                    raise RuntimeError('\n'.join(f'{name}: {msg}' for name,msg in errors))
    print(f"PASS: {len(selected)} portable C++ regression executables",flush=True)

if __name__=="__main__":
    main()
