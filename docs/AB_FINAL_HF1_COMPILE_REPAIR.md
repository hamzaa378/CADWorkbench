# A+B Final Pass 6 HF1 — compile repair

Reported Windows configure PASS, native compile failed with C3861 at IndustrialLinearStage36.cpp:955 and C1128 in SceneDocument.cpp. The static helper is now a private SceneDocument member, preserving the same solid validator. MSVC cadcore uses target-scoped /bigobj. No engineering algorithm or UI automation behavior is intentionally changed. Native compilation, CTests and UI acceptance are not established by this patch.

The opt-in ResumeFailedBuild switch checks the original failed gate and CMake cache source/build identity, refuses a pre-existing application executable, and archives previous verification before reconfiguration and incremental compilation. Fresh builds remain supported. Use UiOnly only after the full native PASS gate.
