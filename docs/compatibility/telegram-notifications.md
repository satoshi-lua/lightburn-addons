# Telegram completion notifications: static investigation

Investigation date: 2026-11-27. This is a design and compatibility assessment, not an implemented notification feature.

Implementation follow-up: version 0.4.0 now contains a [notification candidate](../../addons/telegram-notifications/README.md). The findings below describe the preceding static investigation. Protocol/service tests and an isolated Qt 6.11.2 observer test have passed; the user subsequently confirmed real Telegram notifications in the LightBurn 2.2.01 rotary/split workflow.

## Target and method

- LightBurn 2.2.01, Windows x64, executable SHA-256 `1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b`.
- Matching PDB identity previously established in [the compatibility review](lightburn-2.2.01.md): CodeView GUID `990ae889-f6c8-43a2-b6f5-b8c9a7f750ed`, age 1.
- REA `open_binary` confirmed the installed executable's architecture and SHA-256. REA `analyze_function` returned `provider_unavailable`; no native decompilation result is claimed.
- Behavioral findings below use existing matching PDB symbols, targeted local objdump disassembly, and PE data reads. Raw evidence and helper scripts stay outside Git under the local `work` directory. No LightBurn launch, attach, injection, UI operation, or installed-file modification was performed.
- Only 2.2.01 was investigated for this feature. Do not copy these addresses or event assumptions into the 2.1.04 profile without verification.

## Main result

LightBurn has a native completion event that is a better starting point than watching the Start button or treating every busy-to-idle transition as success. In this build, event type **1025 (`0x401`)** reaches the main window's completion-sound branch. An addon-owned QObject event filter on that window is the proposed observation mechanism. The filter must return false so LightBurn continues handling the event normally.

This establishes a practical implementation route. It does not establish that the event certifies successful physical engraving under every controller fault or disconnection condition.

## Evidence ledger

Addresses are RVAs relative to this exact executable's image base.

| Finding | Static evidence | Interpretation and boundary |
| --- | --- | --- |
| Completion event producer | JCZ `EndExecution` at `0x8bf470`; call at `0x8bf68b` posts event `0x401` | Normal end path can emit the event after waiting for completion and cleaning up controller state. |
| Explicit Stop is a separate path | JCZ `Stop` at `0x92deb0` writes worker command 5 at worker `+0x20`; `EndExecution` checks command 5 at `0x8bf4f4`, calls `TerminateExecution`, and skips its completion-post block | The inspected explicit cancellation branch does not post this event. This is stronger evidence than the method names alone. |
| Pausing is not completion in the inspected wait loop | JCZ `WaitForCompletion` at `0x9368e0` handles pause command 3 and resume command 4 separately, including a wait loop before continuing | A pause should not itself be treated as a completed job. |
| Other Galvo producers exist | EZCad3 `DoExecute` posts `0x401` at `0x8b39b9`; BSL `FinishExecution` posts it at `0x8c0ff9` | Candidate coverage beyond JCZ, with separate manual controller verification still required. |
| Completion sound is downstream of the event | `MainWindow::event` at `0xa336d0`; jump table at `0xa34680` maps type 1025 to `0xa34589`; branch reads `PlayCompletionSound` before calling `QSoundEffect::play` | The event can be observed even when the user's completion-sound setting is disabled. No microphone or sound interception is needed. |
| Receiver is the main window | `PostLaserEvent` at `0x120fe0` posts to global `0x1f73f60`; main-window constructor stores `this` there at `0xa0d669` | Subscribe to the existing main-window QObject rather than searching for a separate event hub. |
| Synchronous laser events use the same receiver | `SendLaserEvent(LaserEvent*)` at `0x122790` sends to that same global | An event filter handles Qt delivery, independent of whether an event was posted or sent. |
| No general job-finished signal was established | Decoded Protocol metaobject at `0x12c83e0` contains two lidar signals; MainWindow metaobject at `0x136ef70` has zero signals | Do not invent a `jobFinished` signal or assume the existing callback helper can connect to one. |

`SetJobFinishedStates` and `PulseMarkingFinished` are controller-facing routines, not passive notification APIs. They send commands or pulses and must not be called by the notification observer.

## Rotary, repeat marking, and advanced framing

LightBurn uses `g_SuppressCompletionMsg` at RVA `0x1f73ee2` to suppress completion posts during some compound operations. This flag is separate from the sound preference.

- JCZ checks the suppression flag at `0x8bf673`; EZCad3 at `0x8b39a1`; BSL at `0x8c0fe9`.
- `RotaryRunner_Galvo::on_pbStart_clicked` enables suppression. Its `ExecuteStep` clears suppression when the current slice index equals the last slice index, immediately before submitting that slice (`0xad471f` followed by the virtual call at `0xad474c`). This supports a final-slice completion notification rather than one notification for each intermediate slice.
- Repeat marking and split marking have analogous final-index checks (`0xad3c47` and `0xad5e39`). Their full success, cancellation, and empty-job behavior still require manual verification.
- `FrameAdvanced::timerEvent` independently posts `0x401` at `0xc11480`, after its execution-state checks and job-counter update. Its constructor suppresses the lower-level posts. This means advanced framing cannot be excluded merely because the dialog is open: it also manages real marking jobs.

Use the host's completion event as the initial notification boundary. Do not clear its suppression flag or synthesize additional completion events. Verify compound jobs manually before promising exactly one notification for every supported workflow.

## Proposed implementation

1. Add a separate `Addons > Telegram Notifications...` configuration window, independent of the warp tools.
2. Create an addon-owned, ABI-correct QObject event filter on the GUI thread and install it on the main window. Installed Qt6Core exports for `installEventFilter`, `removeEventFilter`, and `eventFilter` are present. Implementing and validating the filter object's ABI remains work; export presence alone is not an implementation.
3. For type 1025, capture minimal notification data and enqueue a background request. Return false without changing the event or the document. Keep Qt object access on the GUI thread; never retain the QEvent pointer for asynchronous work.
4. Maintain delivery state per observed completion. Avoid duplicate observer registration. Do not suppress two separate short jobs with a broad time-based debounce.
5. Send Telegram HTTPS requests outside the GUI thread with bounded timeouts and retries. A lost HTTP response can leave delivery ambiguous; Telegram `sendMessage` has no addon-defined idempotency key, so do not promise exactly-once delivery under network failure.
6. Store the bot token using Windows credential protection, separately from portable geometry profiles and source control. Redact credentials and token-bearing request URLs from diagnostics.
7. Start with completion text and local completion time. Native job-time getters are state-dependent and may return `-1` after cleanup; duration and project/device names need their own verified capture path before being advertised.

No notification code, credential configuration, executable build, or ZIP was created as part of this assessment.

## Manual validation record and regression checklist

### 0.4.1 duplicate-announcement follow-up

The user reported three delivered notices for two rotary operations, with two notices having the same completion second. The workflow opens the split-size/rotary dialog from Start and starts marking from there. This establishes the observed duplicate, not which individual producer emitted it. The sender originally enqueued every completion announcement independently.

The fix keys known Galvo completions to the current worker's execution-start timer, rather than adding a wall-clock debounce. Static reads in this exact 2.2.01 build establish the active protocol global at RVA `0x1f74490` and these layouts:

| Protocol | Primary vtable RVA | Worker pointer | Execution timer |
| --- | --- | --- | --- |
| JCZ | `0x13481f8` | protocol `+0x68` | worker `+0x210` |
| EZCad3 | `0x1345278` | protocol `+0x68` | worker `+0x2e0` |
| BSL | `0x133f918` | protocol `+0x258` | worker `+0x90` |

The matching GetJobTime methods establish the pointer/timer offsets. JCZ BeginExecution starts its timer at RVA `0x8a591c`; EZCad3 at `0x8a55f0`. Qt6Core's QElapsedTimer::start writes the timer's native start state. The notification observer reads a stable two-word snapshot without calling the state-dependent GetJobTime getter. Access uses ReadProcessMemory on the current process, checks the exact protocol vtable, rejects invalid/unstable reads, and never changes controller state.

A bounded history suppresses repeated known identities. Unidentified announcements are preserved; this may still allow duplicates on an unrecognized layout. Static matching and synthetic regression tests do not establish the exact runtime cause of the user's report. The user subsequently confirmed notification behavior in the rotary/split workflow. The history is process-local and the user must close LightBurn before loading the new DLL; an old loaded observer is not replaced by compilation.

The user performs these checks after implementation, using a disposable project:

| Scenario | Expected result to validate |
| --- | --- |
| Ordinary completed marking | One completion notification |
| Same marking with completion sound disabled | Notification still arrives |
| Pause, wait, resume, finish | No notification during pause; one after completion |
| Stop during marking, including external Stop | No success notification |
| Framing without marking | No completion notification |
| Real marking from advanced framing | Completion notification; cancellation excluded |
| Rotary job with multiple slices | Notification after the final slice |
| Repeat/split marking | Agreed job-level notification boundary, no intermediate spam |
| Empty job, transfer failure, controller disconnection | No falsely successful notification; fault handling is not yet established |
| Two short jobs in succession | Neither completion is discarded |
| Offline PC or Telegram error | LightBurn remains responsive; delivery error reported locally |

The user confirmed working notifications in the rotary/split workflow. This confirmation is not an itemized report of every scenario above and does not establish universal controller support. Keep this checklist for regression testing and compatibility investigations.
