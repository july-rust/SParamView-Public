# 033_11 Windows ILD PNG responsiveness

At f7222cf the measured GUI call includes destination validation, widget grab,
PNG encoding and atomic file replacement. In [Windows x64 job 155584874858](https://github.com/july-rust/SParamView-Public/actions/runs/50422666015/job/155584874858)
the three native requests had heartbeat gaps of 14.5848, 19.3558 and 17.0983 ms,
each with just one tick. This passing sample cannot attribute any historical
outlier to a particular system call.

Keep grab and the five metadata fields on the GUI thread. The shared export
pool performs destination checks, encoding and protected commit. Revocation
before beginCommit cancels publication. The scheduler guards callback lifetime.
The GUI capture can still vary with plot complexity and scheduling.

Run si_channel_gui_tests on native Windows x64 and ARM64. Keep both 200 ms
limits through terminal completion for ild_png and ild_png_slow. The second
holds the worker for 300 ms before authorization. Compare decoded pixels,
metadata, button restoration, duplicate rejection, protected source and revoked
destination hashes. The 033_11_ILD line reports capture, validation/open,
encode/write and commit separately, excluding the injected wait.
