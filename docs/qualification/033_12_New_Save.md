# 033_12 Cocoa New with Save

[Original attempt](https://github.com/july-rust/SParamView-Public/actions/runs/50422666015/job/155578522427)
recorded 640.263 ms heartbeat and 632.601 ms dispatch in 900.98 ms of
work. That attempt has no New subspans. The precise call is unknown.

[Main f7222cf](https://github.com/july-rust/SParamView-Public/actions/runs/50438917630/job/155634593720)
and [main cbdd137](https://github.com/july-rust/SParamView-Public/actions/runs/50459369353/job/155696969997)
each passed nine New/Save checks. In seven of eight traced samples the
longest heartbeat interval started inside project_save_prompt and extended
into or beyond workspace_reset_inclusive. For example, relative to prompt
entry in the second cbdd137 profile, the gap spans roughly +44 to +118 ms,
prompt return +68 ms, save completion +71 ms and reset completion +93 ms.
The synchronous question unwinds, destroys the dialog, saves and resets
before returning to the caller. This can compound delays. Neither disk
latency nor a particular Cocoa call is established as the original cause.

On macOS, show an application-modal message box and return to the event
loop. Handle the choice once, retaining the guard through save and reset.
Defer destruction until after the callback. Save and reset remain synchronous.
Other platforms, Exit and project loading retain their synchronous question.

Run si_workspace_tests with Cocoa, including five untraced repeats and
three profiles. Check duplicate New, Cancel, failed Save, successful Save,
Discard and cache isolation. The two 200 ms limits cover trigger through
response, cleanup and settle. A separate watchdog catches stuck dialogs.
Compare new_prompt_show, new_prompt_click and new_response_inclusive
with heartbeat_gap and queued_dispatch. Inclusive spans overlap.
