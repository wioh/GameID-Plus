# How GameID+ was developed

Developed with help from Claude (Anthropic's AI model). The commits split the finished code into logical parts; they are not a day-by-day record.

1. **Probe.** A temporary plugin logged the text and pages SceShell requested while the information screen was open (firmware 3.65).
2. **Analysis.** The log led to the row builder in SceShell's code, the per-app-type row list and the app record behind the screen.
3. **Plugin.** One row was added to that list and built with Sony's own row widget.
4. **Fix before release.** A PC test against the code dump caught a wrong expected instruction in a safety check, which would have stopped the plugin installing.
5. **Hardware testing.** The pre-rename build was tested on 3.65 with Vita, PSP and PS1 titles, ports and homebrew. Later renames (BubbleID, then GameID+) changed names only.
