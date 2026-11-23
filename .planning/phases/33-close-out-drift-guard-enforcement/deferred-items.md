# Phase 33 deferred items

Out-of-scope discoveries logged by executors. Nothing here was fixed in Phase 33; each line names the owner it should go to.

| Found in | Item | Evidence at PIN `762c74d40376` | Route |
|---|---|---|---|
| 33-11 Task 2 | `modules/effects/analog-eq-unit` `process()` also builds each parameter ID by `juce::String` concatenation (`paramPrefix + "lf_freq"`, 16 lookups at the top of `process()`) on every block before `getRawParameterValue`, a second audio-thread allocation beside the coefficient maker the RT hub now lists; O-Marimba runs it | `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` (grep `parameters.getRawParameterValue(paramPrefix + "lf_freq")`) | /improve (module fix, then O-Marimba rebuild); not a research-doc row |
