# Mega B Pass 5 — critical gap closure

Cumulative source candidate based on Mega B Pass 4 ZIP SHA-256 `b4c3582ba11e4e7bf795925a2c4c0899b6d9986c26d00a2052038e39b2363436`. Preserve S65 HF1 CompileFix1 executable and all original project files. 70% B / 30% A is a prioritization target, not measured engineering time.

## Implemented source changes
* Live driven revolute/prismatic cylinder binding: selected current analytic faces, coaxial pair, saved pivot in parent correction frame, current-coordinate rebase, full graph closure, unchanged current poses, nominal all-solid fit. Zero index proposes the unique same-axis replacement of a previous witness. Ambiguity fails closed. Version 2 network persistence stores pivot and radii; unmodified legacy networks keep version 1. Current geometry is checked on subsequent live solves.
* Rigid live network face editing: batch planar/coaxial observations, retaining existing constraints and offsets, staged rigid solve and all-solid fit. Only independent frozen components. Observations are persisted in the existing local coordinate representation, not a persistent topology identifier.
* Circular fixed-subassembly patterns: arbitrary axis, entire nested fixed assembly transformed, existing count changes and source refresh, surviving IDs retained. Legacy three-coordinate linear receipts remain readable; seven-coordinate circular receipts require this candidate or later.
* Conditional continuous clearance bounds for supported piecewise-linear ordinary rigid-tree tracks: derive point-speed upper bounds from BRep enclosing boxes, joint origin separations, maximum angular rates and prismatic excursions. The adaptive review reports unresolved intervals; no sampled gap is used to infer a speed bound. Live-network and transmission-linked trajectories remain sampled. Numerical/kernel tolerance and motion-model assumptions apply; not industrial safety certification.
* Nonzero prismatic coordinate: supported reviewed same-axis cylinder radius reassociation for compatible tree joints; preserve displacement and reject unsafe fit or unsupported dependencies.
* Conservative unchanged-face recovery: same analytic surface type (plane/cylinder/cone/sphere/torus), face orientation, area, centroid and full trimmed common area; ambiguous or changed geometry requires explicit selection. Downstream operations keep their existing geometry restrictions.

## Outstanding critical requirements
Moving planar joints with independent in-plane degrees of freedom; independently editable nested assembly documents; unrestricted changed-axis/nonzero revolute tree edits; arbitrary passive live-joint recovery; fully persistent rigid live face identity; physical gear tooth contact and geometry-linked transmission; continuous proof for general live networks and linked motion; robot velocity/acceleration planning; general drawing dimension/annotation reassociation; arbitrary changed or freeform face recovery; original boundary surface UI blocker. No 90% maturity claim. Native Qt6/OCCT compile and native UI have NOT been run in this pass.

## Verification and later Windows build
See MEGA_B_PASS5_VERIFICATION.json for actual portable results. New native test cases are candidates, not execution evidence. All predecessor native CTest registrations retained. Keep source ZIP separate from the protected baseline. Extract into a new Downloads folder. From a fresh PowerShell session:

```powershell
$ErrorActionPreference = 'Stop'
Set-Location "$env:USERPROFILE\Downloads\CADWorkbench_MegaB_Pass5_S70_72_Source_20261128"
python -B VERIFY_SOURCE.py
# Only when consolidated native build is authorized:
# .\BUILD_MEGA_B_PASS5_NATIVE.ps1 -ExistingDependencyPrefix '<existing vcpkg installed x64-windows prefix>' -VcpkgRoot '<existing vcpkg root>'
```

Native acceptance: bind driven offset cylinder at nonzero coordinate, save/reopen and drive; reject stale selections/ambiguous auto matches; verify rigid plane/cylinder batch rollback and undo; rotate and resize tilted nested fixed patterns; verify radius editing with displaced guide; compare continuous interval bounds to independently dense sampled geometry, report uncertain intervals and evaluate hidden fixtures. Validate previous UI workflows, including boundary patch selection. This source must not replace a verified installed binary before native verification.
