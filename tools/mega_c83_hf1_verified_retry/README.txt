CADWorkbench C83 HF1 external UI recovery (29 November 2026)

Do not copy these files into the source repository or rebuild. This is an external
UI-only overlay. It pins the original C83 source manifest, runner, executable and
original 53-case evidence archive. The existing native gate still validates CTest
inventory, XML and all 19 native fixture files. The original case functions and
all modelling assertions are unchanged. Three nonpassing scenarios only.

1. D53_package_roundtrip: three bounded attempts to locate the exact File menu,
   submenu and leaf. Never redispatch a package command after a leaf click.
2. C83_linked_slots: click within the tree's name column; verify the exact saved
   body ID and single-body context summary before invoking the command. This also
   applies when selecting the hidden editable source for subsequent flange edits.
3. C83_variable_fillet_edit: detect the observed named QDoubleSpinBox Spinner
   controls, require the anchor index to remain disabled, and retain both radius
   readbacks and the original dry-run, commit and persistence assertions.

The observed sheet warning establishes a missing/incorrect selection, not its
underlying cause. The package submenu timeout is a navigation symptom; precise
cause is unproven. Windows live retry has not been run. No C++ changes.

Run RUN_C83_HF1_RETRY.ps1 from a fresh extracted folder on Windows, with the
original C83 source/build, A+B executable and UI evidence folder intact. Keep
the desktop unlocked and do not interact with it while testing. The script
runs the offline tests first, then the three focused scenarios, then merges
results against the pinned original ZIP. Exit code 3 means incomplete UI gate.
Upload both resulting files and console output. Native raw evidence expected:
MegaC83_Native_Evidence_20261129_223653_89afb4.zip

Offline verification: 6 overlay self-tests and 7 original integration tests
passed, original 1214 tracked hashes passed, 53-case baseline verified. Synthetic
retry files used only inside disposable self-test directories are not acceptance.
