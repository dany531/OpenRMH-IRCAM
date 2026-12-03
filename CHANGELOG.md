# Changelog

Tags look like `v<upstream version>-community.<n>`: the first part is the version of IRCAM Thermal Viewer the source came from,
the number counts builds of this repository.

## Unreleased

- **Change (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_47`, not tested yet, not compiled yet): the information area messages are no longer written to a text file.** The folder `IRCAMThermalViewer_InfoLogs` in the Documents folder and the `InfoLog_...txt` files (branch 45 / 46) were only needed to find the calibration and data log problems, which are solved and tested. Removed: `RMH_Winforms_InfoLog_AppendLine` and its call in `RMH_Winforms_RichTextBox_WriteLine` (`RMH_Winforms_Library.cpp`), `GlobalVariables::InfoLogFilePath` and `InfoLogFailedFlag` (`GlobalObjectsAndVariables.h`). The information area itself is not changed (it keeps its history, about 5000 lines, and scrolls as before). Old files are not deleted by the program. Tested in branch 46 before: the data log time fix (1 hour at 0.04 s: last time stamp 3 599 965 ms, average interval 40.001 ms, 89 997 of 90 000 samples, no spikes). The real build was not made.

- **Fix (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_46`, not tested yet, not compiled yet): the time of the data log is the real time.** `RMH_ThermalViewer_DataLoggingThreadProcess` added up the waits it had asked for (40 ms per sample) as the time. Windows sleeps longer than asked (Thread::Sleep(40) takes about 41 - 47 ms), so the samples came at about 24 Hz instead of 25 Hz and the time stamps (log file, time axis of the Data Log graph, timer of the 2D plot) were about 3.6 % shorter than the real time (seen in the 1:14:04 and 1:06:00 logs: calibrations 180 s apart were about 173 s apart on the axis; a session set to 1:06:00 ran about 1:08:30). Now the thread has a stopwatch (`SessionClock`). The time stamp of a sample is the real time at the sample (`DataLoggingDurationTimerMilliSec`, ms). A sample is due one interval after the ideal time of the previous sample (`PreviousSampleDueMilliSec`), so the average rate is exactly the set rate (the time between two samples varies by up to about one timer tick, about 16 ms); a sample that comes more than one interval late (a stall, or an interval made shorter during a long wait) restarts the schedule from that moment, so no burst of samples follows. The session ends when the ideal time of the next sample is later than the set duration: a 1:06:00 session at 0.04 s still has 99 000 samples and now really lasts 1:06:00. The interval is still read again in every wait step (at most 50 ms), so a changed interval is used at once. The log file format is not changed; log files made before keep their old time stamps. Checked only in a stand-alone program with a mock clock (15.625 ms timer resolution): 99 000 samples, last time stamp 3 960 000 ms, mean spacing 40.00 ms, no burst after an interval change or a 700 ms stall; the real build was not made. Changed: `RMH_Application_ThermalViewer.cpp`.

- **Fix (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_46`, not tested yet, not compiled yet): scrolling up in the information area no longer gets pulled back to the bottom.** The first version of the history (above) decided about the scrolling after it had moved the selection to the end of the text, which can scroll the view itself, and the text append can scroll it too, so the view always went to the bottom. Now `RMH_Winforms_RichTextBox_WriteLine` (`RMH_Winforms_Library.cpp`) reads the state of the view first (`GetCharIndexFromPosition` / `GetLineFromCharIndex`: is the line at the bottom edge the last text line, and which character is at the top-left), then trims, sets the color and appends. When the newest line was visible it scrolls down (`ScrollToCaret`) as before; otherwise it puts the view back to the character that was at the top (`Select` + `ScrollToCaret`, moved up by the number of characters that were removed from the start). Not tested; if the view still jumps, the scroll position has to be saved and restored with the `EM_GETSCROLLPOS` / `EM_SETSCROLLPOS` messages. Changed: `RMH_Winforms_Library.cpp`.

- **Change (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_46`, not tested yet, not compiled yet): the information area keeps its history and every message is also saved in a text file with a time stamp.** The information area was cleared completely every 35 messages (about 5 shutter calibrations), so most messages of a long session were lost. Now `RMH_Winforms_RichTextBox_WriteLine` (`RMH_Winforms_Library.cpp`) keeps all messages; above about 5000 lines (`_InfoAreaMaxCharacters` 400 000 characters) only the oldest 1000 lines (`_InfoAreaTrimCharacters` 80 000) are removed (the box is cleared as a whole only if that fails). Connecting to a camera still clears the box (`RMH_IRThermalCamera_ConnectToThermalCameraOrAnalysisMode`, not changed). The routine scrolls down to a new message only when the last line is visible, so older lines can be read while messages arrive. Every message is also appended, with the time `[HH:mm:ss.fff]`, to `InfoLog_ddMMMyyyy_HH-mm-ss.txt` in `Documents\IRCAMThermalViewer_InfoLogs` (new `RMH_Winforms_InfoLog_AppendLine`; the file is opened and closed per message; one file per program run; a write error switches the file off without disturbing the text box). The counter `RichTextBoxNumberOfLines` is removed; the text color is now set after the selection moved to the end (before, the first message after a clear could lose its color). Changed: `RMH_Winforms_Library.cpp`, `GlobalObjectsAndVariables.h` (`InfoLogFilePath`, `InfoLogFailedFlag`). The real build was not made; whether the view really stays when scrolled up is not tested (if it jumps, the scroll position needs to be saved and restored with the `EM_GETSCROLLPOS` / `EM_SETSCROLLPOS` messages).

- **Fix (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_46`, not tested yet, not compiled yet): changing the Auto Calibration Period [Sec] while the periodic shutter calibration is running now takes effect.** The period was only read when the periodic calibration was switched on (`RMH_ThermalViewer_ToggleCameraAutoShutterCalibrationTimer`), so changing the number while it ran did nothing (e.g. 180 to 60 s: it kept calibrating every 180 s), while the exported Data Log graph, which reads the number, showed the new value. New `AutoCalPeriodUpDown_ValueChanged` (`ThermalCameraGUI.h`, hooked in `InitializeComponent`) calls the new `RMH_ThermalViewer_ApplyAutoCalibrationPeriod()`: when the periodic calibration is on, the timer is stopped, set to the new period and started again (the next calibration comes one new period after the change) and the information area shows *Auto Calibration Period Changed To ... s - The Next Automatic Calibration Is In ... s.* When it is off nothing happens; the period is used when it is enabled. The period is now rounded to the nearest millisecond instead of cut to whole seconds (60.5 s was 60 s) in both places (`RMH_ThermalViewer_AutoCalibrationPeriodMilliSec()`). Not changed: the exported graph shows the period set at the time of the export, not the periods used earlier in the session. Changed: `RMH_Application_ThermalViewer.cpp/.h`, `ThermalCameraGUI.h`. The real build was not made.

- **Change (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_46`, not tested yet, not compiled yet): the calibration hold message now explains a long hold, and a hold that was only checked late is reported as the time limit.** In a 4 hour test the plot and the log file had no spikes, but the *Calibration Hold Released ... ms* lines showed 300 to 6000 ms and no time limit warning. Reason: the values are released by the time limit (4000 ms) in `RMH_IsCalibrationFreezeActive`, but the report is written when the video thread checks the next new frame - which can be much later when the video processing is slow (the video thread only processes a frame when the user interface has taken the previous one) - and such a late check that found normal frames was reported as a normal release. Now a check at or after the time limit is always reported as the time limit (warning), and every line shows what the check saw: frames checked, frames not stable, frames flat (closed shutter) and the longest gap between checked frames (for the first frame: since the calibration finished). The decision of when the hold ends is not changed. Changed: `RMH_Application_ThermalViewer.cpp` (`RMH_CalibrationFreeze_ProcessFrame`, `RMH_ThermalViewer_ReportCalibrationHold`), `GlobalObjectsAndVariables.h/.cpp` (four report values). Simulated on its own, the real build was not made.

- **Change (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_46`, not tested yet, not compiled yet): the hold after a shutter calibration ends when the camera frames look normal again, not after a fixed 300 ms.** In long data logging sessions single spikes / dips (maximum down, minimum and center up) came back at some of the 180 s calibrations, in the plot and in the log file: the first frames after the shutter reopens were sometimes still bad when the fixed 300 ms were over. Now the video thread (`RMH_CalibrationFreeze_ProcessFrame`, called for every frame right after the maximum / minimum / center / average temperatures are read) judges every **new** frame after the calibration: it counts as normal when the four temperatures are close to those of the previous new frame (`_CalibrationFreezeToleranceMaxC` 1.0, `_CalibrationFreezeToleranceOtherC` 0.5 deg C) and, unless the scene before the calibration was flatter than `_CalibrationFreezeSpreadCheckMinC` (3 deg C), its spread (maximum - minimum) is at least `_CalibrationFreezeMinSpreadRatio` (0.8) of the spread before the calibration (a closed shutter gives a flat image). The hold ends after `_CalibrationFreezeStableFrames` (5) normal frames in a row, but not before `_CalibrationFreezeSettleTimeMs` (300 ms, now the shortest hold) and never later than `_CalibrationFreezeMaxSettleTimeMs` (4000 ms), also when no new frames arrive (checked in `RMH_IsCalibrationFreezeActive`). After every calibration the information area shows one line with the hold time and the number of normal frames, or a warning when the time limit was reached (the video thread only stores the result; `RMH_ThermalViewer_ReportCalibrationHold` writes it from the user interface thread, called in `MainGUIUpdateTimer_Tick`). The decision logic was compiled and run on its own against simulated calibrations (flat closed-shutter frames, transition frames, repeated frames, time limit, flat scene, Fahrenheit, an odd frame during the settling); the real build was not made. Not changed: only the plot and the data logging file use the hold (alarms, trigger events, live view readouts and the statistics window do not), and a bad frame after the hold has ended is not caught. Changed: `RMH_SupportedIRCameras_Resources.h` (settings), `GlobalObjectsAndVariables.h/.cpp` (`CalibrationSettlingFlag`, `CalibrationSettleStartTick` and the report values replace `CalibrationSettleUntilTick`), `RMH_ThermalCameraSupport_Library.cpp` (end of `RMH_IRThermalCamera_CalibrateThermalCamera`), `RMH_Application_ThermalViewer.cpp/.h`, `MainGUI.h`.

- **Fix (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_46`, not tested yet, not compiled yet): the distance of the T2S+ V2 (Pool 3) no longer shows 2 m instead of 1 m at start-up.** `RMH_IRThermalCamera_ReadCameraConfigParameters()` added `+ 1.0` to the distance read from the camera for Pool 3, while the write routine sends the value as it is, so the read value was 1 m too high (and could grow by 1 m per write and restart). The `+ 1.0` is removed; the distance is now the value stored in the camera. The temperature look-up table uses this value, so readings of hot targets change slightly (about 0.3 - 0.4 °C lower at 60 °C with the old 2 m, compared with 1 m). Not checked against a reference. Changed: `RMH_ThermalCameraSupport_Library.cpp`.

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_45`, not tested yet, not compiled yet): the application asks "Do you want to save the session before closing?", and all buttons of the Data Log window have a short hint.** **Closing:** when the application is closed, a Yes / No / Cancel question is asked when the session was never saved in this run, or when it has changes since it was last saved or opened (the text names the session). **Yes** runs Save Session (a session without a file opens Save Session As first; a cancelled window or a failed save keeps the application open), **No** closes without saving, **Cancel** keeps it open. The question comes after the data logging question, so the saved session holds the logging data. No question for Windows shutting down. A change is found by comparing a SHA-256 of everything a session file holds (settings, live view measurements, data set sources, tracking, palette / histogram, Data Log graph and logged data) with the state at the last save, or for an opened session with its state after it settled (nothing waiting to be applied and no change between two checks one second apart, at most 30 s). The time of saving and the window layout (window positions, window state, shown page, pulled-out pages) do not count as changes; a changed log file counts by size and time. New settings at the top of `MainGUI.h`: `_SessionClose_AskWhenNeverSaved` (1; 0 = ask only for a session file with changes), `_SessionClose_BaselineTickMs`, `_SessionClose_BaselineMaxTicks`. **Data Log hints:** Start Logging (hot key M), Stop Logging (N), Show Log File, Reset Zoom, Add Notes, Export Graph Image and the Auto-scroll check box now have a hint (before only Open Log File, Save Log File and Show Graph Title); the hints of Open Log File and Save Log File are shortened to one sentence. Changed: `MainGUI.h` (`SaveSessionToFile` split into `CollectSessionValues` + write; new `ComputeSessionSignature`, `MarkSessionAsSaved`, `StartSessionBaselineWait`, `SessionBaselineTimer_Tick`, `SessionHasUnsavedChanges`, `ConfirmSessionBeforeClose`; `MainGUI_FormClosing`, `SaveSessionAndReport`, `OpenSessionFromFile`), `DataLogGUI.h` (hints; new `SessionStateIsStillApplying`). The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_45.md` (the `_44` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_44`, not tested yet, not compiled yet): a short title bar with the session name in the middle of the menu bar, and session files also hold the dual color palette, inverted palettes, colorbar range scaling and the histogram settings.** **Title bar:** the title bar of the main window showed one long text: the application name, "[Developed & Written By: ..., September 2026 - Version 3.0.0]", "CUSTOM BUILD FOR THE INFIRAY T2S+ V2 (T2S+_A2)" and, with a session, "- Session: <name>". It now shows only **`IRCAM Thermal Viewer - Version 3.0.0`** at the left. The name of the session is shown as **`Session: <name>`** in the **middle of the Session menu bar**, directly under the title bar (a Windows title bar can only show text at the left; a centered text there would need a self-drawn title bar with its own minimize / maximize / close buttons, dragging and resizing). The label has no text until a session is opened or saved, and it stays in the middle when the window is resized (a very narrow window puts it right behind the Session menu). `ApplicationInformationString` is not changed (it is still written to the session files as `meta.program`); the title bar uses the new `ApplicationTitleBarString`. The developer text and the custom build text are no longer shown in the window (`_CustomBuild_TitleSuffix` is still defined but not used). **Session files:** the Live View settings that you switch with a **button or a context menu item** were not saved, because the session file only walks through check boxes, number boxes, drop-down lists, track bars and text boxes; the color palette lists were saved, but not whether the dual color palette was on. A session file now also holds (new `view.*` entries, `view.count` and `view.000`, `view.001` ... as `name;value`): the **dual color palette** on / off (button, hot key 9), the three **'Invert ...' palette items** (live view palette, dual palette, colorbar background palette), the **colorbar range scaling** of the live view palette and of the dual palette, the **histogram** shown / hidden (button, hot key 6), the **histogram source** (line 1-5, ROI 1-10, live view or split view), the **number of bins** (4 - 512) and the **histogram palette** (live view or dual palette, ranged or full palette). **Opening a session** sets them after the controls and after the live view measurements (a histogram source can be a line or a ROI), and runs the same routine as the click on the button / menu item, only when the setting is different (the buttons and items toggle, so a blind click would switch a correct setting off). The dual color palette button is run directly through its routine in the live view tools form, because a click on a button does nothing while its page is not the shown page. A setting whose button is disabled at that moment is skipped, like the controls of the forms (whether these two buttons are disabled without a camera was not checked); a histogram source whose line or ROI is not on the live view is left as it is. A session file without `view.*` entries (saved by an older version) leaves these settings as they are, and the file format version stays 1. Not saved (as before): split view on / off, whether the tools panel and the color bar panel are shown, image sharpening; the temperature values of a manually set colorbar range were not looked at in this branch. Changed: `MainGUI.h` (`UpdateSessionTitleBar`, new `CenterSessionNameLabel` and `SessionMenuStrip_Resize`, `SessionNameLabel` in `BuildSessionMenu`, `view.*` in `SaveSessionToFile` and `OpenSessionFromFile`), `RMH_Application_ThermalViewer.cpp` / `.h` (new `RMH_ThermalViewer_GetLiveViewSettingsForSession` and `RMH_ThermalViewer_SetLiveViewSettingsFromSession`, include of `RMH_Application_ColorBarAndPalette.h`), `RMH_OpenGL_Histogram.h` (new `RMH_OpenGL_GetHistogramNumberOfBins` and `RMH_OpenGL_SetHistogramNumberOfBinsValue`), `RMH_Application_Information.h` (new `ApplicationTitleBarString`), `SessionFile.h` (comment only: the `view.*` key group). The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_44.md` (the `_43` file is replaced by it).

- **Fix and change (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_43`, not tested yet, not compiled yet): Open Log File no longer says that a saved session is not saved; an opened log file shows its title and opens its notes.** **Bug fixed:** stop a data logging session, answer No to "Do you want to save this data logging session?", save it with **Save Log File**, then click **Open Log File**: the question "The data of the last data logging session is not saved. It is lost when another log file is opened." still came. After No the data is in the graph cache and the Data Log window follows the cache file; Save Log File copied it to the chosen file but the window kept following the cache file, and Open Log File and Start Logging took every cache file for unsaved data. Now Save Log File remembers that the cache file was saved and where (`RMH_ThermalViewer_MarkGraphCacheFileSaved`); Open Log File and Start Logging use the new `RMH_ThermalViewer_GraphCacheFileIsNotSaved` and ask nothing about the data (the unsaved-changes question of branch 42 still applies, also after a 'data only' save), Start Logging names the saved file, and the data counts as not saved again when the saved file is gone or the graph cache is emptied. The window does not switch to the saved file, so the markers, cursors and zoom stay as they are. **Title:** no change (an opened log file whose `#graph.showTitle` says shown already ticked Show Graph Title and showed the title). **Notes:** after **Open Log File**, when the file has notes (`#graph.notes` not empty), the Graph Notes window opens when the file has been read (opened from a one-shot timer shortly after the refresh; Open Log File always reads the file again, also when the graph already follows it; once per opened file; not after a save of the same file, a stopped session, a session file or crash recovery; not for a file without notes). Changed: `DataLogGUI.h` (`SaveLogFileWithDialog`, `OpenLogButton_Click`, `ApplyFileState`, `RefreshLogView`, new `ShowNotesOfOpenedLogFile`, `NotesOpenTimer_Tick`, new members `ShowNotesWhenFileRead` / `NotesOpenTimer`), `RMH_Application_ThermalViewer.cpp` / `.h` (three new functions, `RMH_ThermalViewer_StartDataLogging`), `GlobalObjectsAndVariables.h` (new `DataLoggingSavedCacheFilePath` and `DataLoggingSavedCacheCopyPath`; managed handles cannot be global variables in C++/CLI). The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_43.md` (the `_42` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_42`, not tested yet, not compiled yet): Open Log File and Start Logging ask "Save them first?" when the graph has unsaved changes; the Save window has its four file types again.** A log file keeps the markers, cursors, title and notes only from the time it was saved, but Open Log File and Start Logging replaced the graph without a question, so changes made after the save were lost. Now they ask (Yes / No / Cancel; Yes opens the Save window first, and a cancelled Save window cancels the action) when the markers, cursors, title (or whether it is shown), notes or hidden lines were changed since the log file was read or saved; a zoom or the measure mode does not count. The comparison is with the state of the graph when the file was read and its graph state was set, or when it was last saved with the `#graph.` lines (a 'data only' save does not count); nothing is asked while a long file is still being read, when nothing was changed, or when the graph shows no log file. A session that was never saved keeps its old question. Start Logging asks the same question instead of "Are you sure" when there are changes, and the text of its question for a saved log file is clearer ("Starting a new session removes it from the graph and shows the new session instead. The file stays on your computer unchanged, and you can open it again with Open Log File."). **Save Log File:** the two file types and the check box "Include markers, cursors, title and notes" of branch 41 are taken back: the Save window has the four file types again (`.csv` and `.txt`, each 'with markers, cursors and zoom' (the default) or 'data only'); the Data Log toolbar has its old height. The other changes of branch 41 (the log file inside a session file keeps the graph state, a session never replaces a different `_DataLog.csv`) stay. Changed: `DataLogGUI.h`, `MainGUI.h`, `GlobalObjectsAndVariables.h` (two new delegates), `RMH_Application_ThermalViewer.cpp` (Start Logging). The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_42.md` (the `_41` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_41`, not tested yet, not compiled yet): the log file inside a session file keeps the markers, cursors, title and notes, opening a session never replaces a different log file, and Save Log File has two file types and a check box.** **Session files:** a session file stores the log file of the Data Log window, and opening the session writes it out again as `<session name>_DataLog.csv`. The stored copy was the file as it was on disk, so it only had the `#graph.` lines (markers, cursors, zoom, title, notes, hidden lines) when an earlier Save Log File or a Yes to Save Data Logging Session had written them; the session keys brought the markers back once, but the restored `_DataLog.csv` showed none when it was opened again with Open Log File. Save Session now stores the data of the file plus the `#graph.` lines of the graph at that moment (data copied as bytes, old `#graph.` lines replaced, never doubled; the file on disk is not changed). The session keys stay (they hold more, and are the only copy for a log file over 50 MB, which is only referred to by its path). While the graph is still reading the file the file is stored as it is on disk (the state of the graph would replace the one of the file); while a logging session runs only complete lines are stored. **No replacing (fix):** opening a session wrote `<session name>_DataLog.csv` over an existing file of that name without asking, so a newer version saved under that name was lost. Now a file with the same content is used as it is, and a file with other content is not replaced: the data goes to `<session name>_DataLog_2.csv` (then `_3` ...) and the status text says so. **Save Log File:** the Save window now has two file types, `.csv` and `.txt` (it had four: each with and without markers), and the content is set with the new check box **Include markers, cursors, title and notes** in a second row under the Save Log File button (ticked at every start of the program, not stored in a session; the Data Log toolbar is 24 pixels higher). Not ticked saves the plain data (for Excel, MATLAB, Python), also when the shown file is saved under its own name. The check box is beside the button because the standard Windows Save window cannot hold a control of its own without native code. The file saved after a logging session stops always gets the `#graph.` lines, whatever the check box says. **Not changed yet:** Open Log File and Start Logging do not ask about markers, notes etc. that were changed after the last save. Changed: `DataLogGUI.h` (new `GetLogFileBytesForSession`, new `IncludeGraphStateCheckBox`, `SaveLogFileWithDialog`, `BuildLayout`), `MainGUI.h` (session save and session open). The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_41.md` (the `_40` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_40`, not tested yet, not compiled yet): Start Logging asks before it replaces the log on the graph.** When the Data Log window already shows a log (a logged session or an opened log file), pressing Start Logging (main window, Data Log window, hotkey M) asks "Are you sure you want to start a new data logging session?" (default No); the text says that a saved file is not changed or deleted, and that the data of a session that was not saved is lost. No does not start the session and leaves the graph as it is. No question when the graph is empty, and not for an automatic start by a temperature alarm or trigger event. **Export Graph Image (fix):** the new button text of branch 38 was cut off to "Export Graph" with a Windows display scaling above 100% (the text was wrapped in a button of a fixed width); the button width now follows the size of the text and the two check boxes next to it move with it (only the layout changed). Changed: `DataLogGUI.h` (`BuildLayout`), `GlobalObjectsAndVariables.h` (new `DataLoggingGraphLogFileGetter`), `MainGUI.h` (sets it), `RMH_Application_ThermalViewer.cpp` (`RMH_ThermalViewer_StartDataLogging`). The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_40.md` (the `_39` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_39`, not tested yet, not compiled yet): you choose the file of a saved logging session, and Save Log File can replace the file that the graph shows.** **Choose the file:** answering **Yes** to "Save Data Logging Session" now opens a Save window (starting in the save folder with the name of the session file) so the file name and the folder are chosen by the user, not set automatically; the file gets the `#graph.` lines as in branch 38, the graph follows it, the question is not asked again and the save folder in the settings is not changed. Cancelling the window asks whether to choose again; No handles the session as answered No (the data stays in the graph cache). **Notes after saving:** the notes, title, markers, cursors and zoom are written into the file when the question is answered and by Save Log File, so notes added after the session was saved were not in the file, and Save Log File refused the file that the graph shows. Save Log File can now replace that file (written next to it as `<name>.saving` and copied over it when complete; the graph reads the file again), except while the data logging runs and for the data of a session that was answered No. **Title and notes belong to the file:** the title and notes of the graph stayed when another log file was opened, so a file without its own could show (and Save Log File could write) the ones of the previous file, which made the saving look inconsistent; Open Log File now starts with the default title and empty notes before the ones of the file are set. Save Log File waits while the graph is still reading the file (it wrote the graph as it was and lost the title, notes, markers and cursors of the file). The status text tells what graph state a file had (`Graph State Read From The Log File: ...`). **Session with an empty graph:** a session saved while the Data Log graph was empty has no logged data, and opening it left the graph as it was (the log file that was shown before); it now opens with an empty graph (new `DataLogGUI::ShowEmptyGraphForSession`, called from the session open in `MainGUI.h`), also when the log file that the session only referred to is not found (warning). Changed: `RMH_Application_ThermalViewer.cpp` (`RMH_ThermalViewer_AskToSaveDataLoggingSession`), `MainGUI.h` (session open), `DataLogGUI.h` (`ShowEmptyGraphForSession`, `OpenLogFileWithDialog`, `SaveLogFileWithDialog`, `ApplyFileState`, tooltip). The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_39.md`.

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_38`, not tested yet, not compiled yet): the log file of a stopped data logging session holds the markers, cursors and zoom of the graph, and the Export Graph button is now called Export Graph Image.** **Saved logging session:** when a data logging session stops and the question "Save Data Logging Session" is answered **Yes**, the file in the save folder now ends with the same `#graph.` lines that **Save Log File** writes with 'markers, cursors and zoom' (`#graph.title`, `#graph.showTitle`, `#graph.notes`, `#graph.hidden`, `#graph.marker`, `#graph.cursorA`, `#graph.cursorB`, `#graph.measure`, `#graph.zoomX`, `#graph.zoomY`), taken from the graph at the moment the question is answered. Before, those lines were only written by Save Log File, so the markers, cursors, zoom, title, notes and hidden lines were lost when another log file was opened (the Data Log window resets when it follows another file); now Open Log File shows each saved file as you left it, so you can switch between `.csv` files. It is the same for every way a session stops (Stop Logging, hotkey N, alarm / trigger, end of the duration, closing the program). The lines are no samples (number of samples, table and graph are the same with or without them). If they cannot be written the session is still saved and the status text shows a warning. **Answering No (fix):** the data moves to the graph cache and the graph restarted on it, which cleared the markers and cursors; the cached file now gets the same `#graph.` lines, so the graph shows them again (and an IRCAM session stores them). The running session is not changed. **Export Graph Image:** the **Export Graph** button is renamed **Export Graph Image**; only the text changed, the function is the same (the button is 7 pixels wider, 122 instead of 115, so the longer text fits). The titles of the windows it opens still say Export Graph. Changed / new: `DataLogGUI.h` (new public `AppendGraphStateToLogFile`, text and width of `ExportGraphButton`), `GlobalObjectsAndVariables.h` (new `GlobalVariables::DataLoggingGraphStateWriter`), `MainGUI.h` (sets the writer when the Data Log window is created), `RMH_Application_ThermalViewer.cpp` (both branches of `RMH_ThermalViewer_AskToSaveDataLoggingSession` call the writer). The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_38.md` (the `_37` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_37`, not tested yet, not compiled yet): title, notes and hidden lines in log files, hidden lines in sessions, and the Add Marker and Clear Graph buttons are removed.** **Log files:** Save Log File ('with markers, cursors and zoom') now also writes `#graph.title`, `#graph.showTitle`, `#graph.notes` (new lines as `\n`, backslash as `\\`) and `#graph.hidden` (line numbers of the hidden lines); Open Log File sets them when the file has been read, before the zoom (the range of the axes follows the shown lines). A file without them leaves the current title and notes. The values of an opened IRCAM session still win. **Sessions:** the hidden lines were never stored, so every line was shown again after opening a session; the session now stores them (`datalog.HiddenLines`). **Removed:** the **Add Marker** button (markers: right-click the graph -> Add Marker Here..., also for a running session at the right end of the graph) and the **Clear Graph** button (it hid the data in the window only, while sessions and Save Log File still held the whole file; use zoom, Open Log File or a new session). The other buttons and the two check boxes moved left. Changed / new in `DataLogGUI.h`: `EscapeGraphText`, `UnescapeGraphText`, `GetHiddenLinesText`, `ParseHiddenLinesText`, `ApplyHiddenLines`, `BuildGraphStateLines`, `ReadGraphStateLine`, `ApplyFileState`, `GetSessionSettings`, `ApplySessionSettings`, `TryApplyPendingSessionState`; removed `AddMarkerButton*`, `ClearViewButton*`. The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_37.md` (the `_36` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_36`, not tested yet, not compiled yet): Open Log File and Save Log File buttons in the Data Log window.** **Save Log File** saves the log file that the graph shows (running, saved, opened, or the data of a session that was not saved) as `.csv` or `.txt`, with the choice 'with markers, cursors and zoom' (default) or 'data only'. The markers, cursors A / B, measure mode and zoom are written as `#graph.marker=`, `#graph.cursorA=`, `#graph.cursorB=`, `#graph.measure=`, `#graph.zoomX=`, `#graph.zoomY=` lines after the data (elapsed times); they start with `#` like the other note lines, so they are no samples and older versions ignore them. **Open Log File** loads a log file in the graph and table (delimiter from the header line; a file without the header line of a log file or without samples is refused; not while logging runs; with unsaved data it asks Yes / No / Cancel first) and sets the markers, cursors and zoom of the `#graph.` lines when the file has been read; the markers, cursors and zoom of an opened IRCAM session win over them. The file is copied line by line, also while logging runs. The buttons of the row moved to make room. New: `OpenLogButton`, `SaveLogButton`, `SaveLogFileWithDialog`, `BuildGraphStateLines`, `ReadGraphStateLine`, `ApplyFileState`, `ClearFileState` in `DataLogGUI.h`; `RMH_ThermalViewer_FileIsInDataLoggingGraphCache` in `RMH_Application_ThermalViewer.cpp` / `.h`. The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_36.md` (the `_35` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_35`, not tested yet, not compiled yet): session files also hold the Data Set Source of all plot data sets, the Maximum / Minimum / Center Temperature tracking buttons and the zoom of the Data Log graph.** **Data Set Source:** the drop-down list of each of the 10 data sets (Temperature Plot Data Set Settings) is saved with slot, list position and name; opening a session shows the saved source and always sets the data source of the plot (and so of data logging and the plot legend), also when the list already showed it. The source is found by its name first (a session still opens right when the list of sources has another order), then by its list position. It is set after the live view measurements, so a data set that uses a Temp Point, Line or ROI is connected to the restored measurement. **Tracking buttons:** the on / off state of **Track Maximum Temperature**, **Track Minimum Temperature**, **Track Center Temperature** (hotkeys 1, 2, 3) and the mouse cursor temperature button, which were plain switches without a place in the file, is saved and set (a button is only toggled when its state differs, so the green border and the tracking follow like after a click). **Zoom of the Data Log graph:** the zoomed time range (elapsed seconds) and temperature range (values) are saved per axis and set when the log file of the session has been read into the graph (same moment as the markers and cursors); scroll bars, + / - buttons and the orange Reset Zoom border are back, a zoom outside the data or over the whole range is left out, a zoom over the end of the data is moved inside it. Before, the graph always opened with the whole view (the zoom was reset on purpose). **Fix in the same branch (after the first test):** the temperature zoom came back but the time zoom did not (the time axis opened at the whole range). The automatic range of the time axis is not calculated yet right after the log is put in the graph, so the saved zoom was taken for 'outside the data' and left out. `ApplySessionZoom` now recalculates the axes (`RecalculateAxesScale`), takes the whole time range from the logged data, checks that the axis really shows the zoom, and tries again at the next refreshes (up to `_SessionZoomMaxTries` = 20) when it did not take. **Second fix in the same branch: the graph is always stored in the session.** When a data logging session was stopped and the question 'Do you want to save this data logging session?' was answered **No**, the temporary log file was deleted, but the graph of the Data Log window still showed the data. A saved IRCAM session only stores the log file that the window follows, found no file and stored no data, so the graph was empty after opening that session. Now **No** moves the data to a hidden graph cache (`%TEMP%\IRCAMThermalViewer_DataLogging\GraphCache`, a sub folder that the crash recovery at start-up does not offer) and the window follows it there, so every session that is saved while the graph shows data holds that data (embedded and compressed as before; only the path when the file is bigger than `SessionFile::MaxEmbeddedFileBytes`). The cache is emptied by the next unsaved logging session and at start-up. The question now says so: 'No: the file is not saved. The graph keeps showing the data, and the data is still stored when you save an IRCAM session.' New in `RMH_Application_ThermalViewer.cpp`: `RMH_ThermalViewer_GetDataLoggingGraphCacheFolder`, `RMH_ThermalViewer_ClearDataLoggingGraphCache`; changed: `RMH_ThermalViewer_AskToSaveDataLoggingSession`, `RMH_ThermalViewer_CheckForUnsavedDataLoggingSessions`. File format stays version 1: files of branches 33 and 34 open in branch 35 (the missing settings are left as they are) and the other way round. New: `RMH_ThermalViewer_GetPlotDataSetSourcesForSession` / `RMH_ThermalViewer_SetPlotDataSetSourcesFromSession` and `RMH_ThermalViewer_GetTemperatureTrackingForSession` / `RMH_ThermalViewer_SetTemperatureTrackingFromSession` (`RMH_Application_ThermalViewer.cpp` / `.h`), keys `plot.ds.*` and `track.*` in the save / open routines of `MainGUI.h`, `ApplySessionZoom` and the `datalog.Zoom*` keys in `DataLogGUI.h`, key group description in `SessionFile.h`. The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_35.md` (the `_34` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_34`, not tested yet, not compiled yet): session files also hold the live view measurements, the logged data with markers and cursors, and the positions of pulled-out windows.** **Live view:** the active temperature crosshairs (TM1-TM10), temperature lines (1-5) and ROIs (1-10) are saved with their numbers, positions and sizes; opening a session removes the measurements on the live view and creates the saved ones through the normal Add routines (menus, button colors, counters stay right), unwanted slots in between are deleted again so numbers are kept, and positions are kept inside the image. **Data Log:** the log file that the window shows is stored inside the session file (GZip + Base64; a file over 50 MB is only referred to by its path), written next to the session file as `<session name>_DataLog.csv` when the session is opened and shown in the Data Log window; the graph markers and the two measurement cursors (with the measure mode) are saved and set when the log file has been read into the graph. Saving works while logging runs. **Windows:** for the six pages (Live View, Thermal Camera, Plots, 3D Plot, Data Log, Emissivity) the session records whether the page was pulled out and the window position and size; opening pulls the page out again (when available) and puts the window back (off-screen positions are ignored; a window is never closed by a session). File format stays version 1: branch 33 files open in branch 34 and the other way round. New: `RMH_OpenGL_GetMovableObjectPosition` / `RMH_OpenGL_SetMovableObjectPosition` (`RMH_OpenGL_Winforms.h`), `RMH_ThermalViewer_GetLiveViewMeasurementsForSession` / `RMH_ThermalViewer_SetLiveViewMeasurementsFromSession` (`RMH_Application_ThermalViewer.cpp` / `.h`), session methods of `DataLogGUI.h`, compression helpers in `SessionFile.h`, save / open routines in `MainGUI.h`. The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_34.md` (the `_33` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_33`, not tested yet, not compiled yet): session files - save and open the settings of the whole program.** A new **Session** menu bar at the top of the main window has **Open Session...** (Ctrl+O), **Save Session** (Ctrl+S), **Save Session As...** (Ctrl+Shift+S) and **Open Sessions Folder**. A session file (`.ircamsession`, plain text `key=value`, default folder `Documents\IRCAM Thermal Viewer Sessions`) holds the application configuration (the values of the automatic last session file), the value of every named setting control of the thermal camera, live view tools, temperature plots, 3D plot and emissivity table forms, the Data Log graph settings (title, notes, ticks, locked ranges, cursor label, auto scroll), and the window state and shown page. Opening a session runs the normal event of each control, so the settings are applied in the program. Disabled controls (for example camera settings without a connected camera) are skipped and counted in the status line; the selected camera is never changed; opening is refused while data logging runs. Not included: live view measurements (crosshairs, ROIs, lines), logged data, graph markers, undocked window positions. File format has a version number, a file is written through a temporary file, a newer or foreign file is refused with a message. The automatic last session file works as before. New file `SessionFile.h`; `RMH_Application_SaveSession.cpp` / `.h` split into `RMH_Application_BuildSessionConfigLines` / `RMH_Application_ApplySessionConfigLines`; `MainGUI.h` (menu and routines); `DataLogGUI.h` (`GetSessionSettings` / `ApplySessionSettings`). The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_33.md` (the `_32` file is replaced by it).

- **Change (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_32`, not tested yet, not compiled yet): the Data Log window starts with a larger graph (the table shows the last 3 values) and the graph's right-click menu has a separator line.** The table below the graph started 220 pixels high (about 8 rows), which left the graph small. It now starts with its column header plus **3 rows**, and the graph gets the rest of the height. The divider between the graph and the table can still be dragged with the mouse (the top part of the table window) to show more or fewer rows. The height is calculated from the real header and row heights of the table (new setting `_DataLogView_DefaultVisibleRows` = 3 at the top of `DataLogGUI.h`); it only sets the starting size. In the right-click menu of the Data Log graph a **white separator line** now sits between **Temperature At The Cursor** and **Measure With Two Cursors**. Change in `DataLogGUI.h` only (`_DataLogView_DefaultVisibleRows`, `DataLogGUI_VisibleChanged`, `BuildChartContextMenu`). The notes file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_32.md` (the `_31` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_31`, not tested yet, not compiled yet): zoom buttons on the scroll bars of the zoomed Data Log graph.** The zoom rectangle always zooms both axes, and once the graph was
  zoomed it was not possible to zoom only the time axis or only the temperature axis further. Small **+** and **-** buttons now appear **only while the graph is zoomed**, for the axis that is zoomed, **at the end of its scroll bar,
  behind the arrow** (time axis: right of the right arrow; temperature axis: above the top end of its bar), beyond the end of the bar so the scroll bar thumb never goes under them (the + and - are drawn by the program), and zoom **that axis only**. One click on **+** shows **70 %** of the range that is shown (around its middle), **-** shows about 143 %
  and ends at the whole range (the scroll bar and the buttons of that axis then disappear). They work after a zoom rectangle, in any order. The smallest range is 10 ms (time) and 0.01 (temperature). **Fix: the graph no longer changes size when you zoom with the buttons.** The chart used its automatic layout while zoomed, which changes the plot area when a label
  gets another digit or a scroll bar comes or goes; now the fixed plot area of the earlier fix is also used while zoomed, with larger margins (left 110, right 40, top 28, bottom 72 pixels) for the scroll bars and the buttons. With the
  new setting `_DataLogPlotArea_ReserveZoomRoom` = 1 (default) these margins are used all the time, so the graph never changes size, but it is about 35 pixels narrower and 33 pixels lower than before; 0 = smaller margins until it is zoomed.
  The chart cannot shorten a scroll bar, so the buttons stay in the margins at the ends of the bars. Reset Zoom, the scroll bars, the markers and the cursors work as before; the buttons are not in an exported image. The settings `_DataLogZoomButton_Factor`,
  `_DataLogZoomButton_MinTimeMilliSec` and `_DataLogZoomButton_MinTemperatureRange` are at the top of `DataLogGUI.h`. Change in `DataLogGUI.h` only. The notes file is now
  `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_31.md`.
- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_31`, not tested in detail yet): markers in the Data Log graph ("changed power", "opened door").** Changes in a test setup could not be written
  down in the graph, only remembered. New **Add Marker** button in the Data Log window (adds a marker at the current time of the data logging, while logging runs: the time of the newest logged sample) and, in the
  right-click menu of the graph, **Add Marker Here...** (at the time where you right-click, also for a log that has stopped), **Delete Marker: ...** (only shown when you right-click on a marker) and
  **Delete All Markers**. A marker is a vertical orange line with its time (h:mm:ss) and, **below the time**, its text (up to 60 characters; the text can be empty). **Drag a marker with the mouse** (its line or its text),
  like the cursors of the two-cursor measurement: the mouse cursor changes to a horizontal arrow and the zoom rectangle is off while the mouse is on a marker. Texts that would cover each other are put in rows below
  each other. Markers are drawn on the chart itself, so they follow zoom and resizing and are **part of an exported image**. They belong to the data of the graph: **Clear Graph** and a new log session remove them,
  and they are **not saved in the log file** yet. Change in `DataLogGUI.h` only.

- **Fix (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_29`, not tested yet, not compiled yet): the cursor temperature label showed `Temperature: N/A` while the mouse was on a cursor line of the two-cursor
  measurement.** The cursor lines are annotations of the chart. The label (`UpdateCursorLabel`) decided with the hit test of the chart, which over an annotation reports an annotation without a chart area, so on a
  line the mouse counted as outside the graph (a first attempt that only added the annotation type to the hit test was not enough for this reason). `IsPointInPlotArea` now decides by position: the mouse is inside
  the plot area when it is between the pixel positions of the ends of the shown time and temperature ranges (the zoomed range while zoomed); the hit test is only a fallback when the axes are not ready.
  `UpdateCursorLabel` and the placing of the cursors use it, so the label shows the temperature and time under the mouse also on a cursor line, and the axes and scroll bars still count as outside. Change in
  `DataLogGUI.h` only.

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_29`, not tested yet, not compiled yet): typed cursor times for the two-cursor measurement of the Data Log graph.** The cursors A and B (previous entry) could
  only be placed with the mouse, which is as exact as a pixel. New right-click menu item **Set Cursor Times...** opens a window with two boxes, **Cursor A** and **Cursor B**, for the elapsed time since the start of
  the log (the same time as in the panel and on the time axis). The boxes start with the current cursor times. Accepted: `h:mm:ss`, `h:mm:ss.fff`, `m:ss`, `m:ss.f` or seconds (`83.5`), with a decimal point or comma
  and an optional `s` at the end; no sign. **Set** places the cursors and the panel (Δt, ΔT and slope per line) and the exported image follow; an **empty box removes that cursor**. A text that is not a time, or a
  time **outside the logged time range** of the lines that are shown (the range is written in the window), gets a message and the window opens again with the typed text; up to 1 ms beyond the first or last sample is
  accepted and moved to it. Cancel changes nothing. It works with Measure With Two Cursors on or off, and a typed cursor can be moved with the mouse afterwards. Change in `DataLogGUI.h` only
  (`SetCursorTimesMenuItem_Click`, `TryParseElapsedTime`, `RemoveMeasureCursor`, the new menu item). The documentation file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_29.md` (the `_28` file is replaced by
  it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_28`, not tested yet, not compiled yet): two-cursor measurement in the Data Log graph (cursors A and B: time difference, temperature difference and slope in
  °C/min).** To read a heating or cooling curve one had to subtract two mouse cursor readings by hand. New right-click menu items of the Data Log graph: **Measure With Two Cursors** (check item) and **Clear
  Cursors**. While the mode is on, a **left click** in the plot area places **cursor A** (yellow dashed vertical line), the second click **cursor B** (cyan); after that a click moves the nearer cursor, and keeping
  the button down while moving the mouse fine-tunes it. A cursor stays inside the logged time range of the lines that are shown. A **panel in the graph** (it can be moved with the mouse) shows the time of A and B
  (h:mm:ss.fff), **Δt (B - A)** (seconds, and h:mm:ss from one minute on) and, **for every line that is shown** (in the color of the line), the value at A and at B, **ΔT = value(B) - value(A)** and the **slope = ΔT
  / Δt in temperature unit per minute** (for example `+2.340 °C/min`). The value of a line at a cursor is the sample itself or the linear interpolation between the two neighbouring samples; `N/A` outside the logged
  time range of the line, in a gap (`NaN`) and for the slope when Δt is 0. Hiding a line (check box) removes it from the panel at once; new samples and a thinning of old points (previous entries) update the values.
  The cursor lines are annotations of the chart (axis bound to the time axis), so they follow zoom and axis changes and are **part of an exported image**. The **readout panel is also drawn on the exported graph,
  exactly as in the Data Log window** (same position in the graph, size, dark background, border, text rows, fonts and colors; vector text, so it is sharp at the export resolution; nothing is drawn while no cursor
  is placed). The **Other Information** table is not changed by the measurement. While the mode is on the zoom rectangle is switched off (a click that moves a little would zoom in); switching the mode off brings the
  zoom back and **keeps** the cursors and the panel until **Clear Cursors**. The cursors are removed when the view is restarted (new session) and by the clear-graph button. The mouse cursor temperature label can be
  used at the same time. Limits: in the exported image the panel text can differ from the window by about a pixel and the panel is always at its window position (move it before exporting if it covers data); the
  temperatures come from the data, not from the height of the click; cursors are placed with the mouse only (no typed time); no cursor outside the logged time range. Change in `DataLogGUI.h` only (new class
  `MeasureRow`; `BuildMeasureObjects`, `LogChart_MouseDown`, `LogChart_MouseUp`, `LogChart_MouseMove`, `GetLineValueAt`, `GetMeasureTimeAtMouse`, `GetMeasureTimeLimits`, `IsPointInPlotArea`, `SetMeasureCursor`,
  `ClearMeasureCursors`, `ApplyMeasureMode`, `CollectMeasureRows`, `BuildMeasureTexts`, `DrawMeasurePanelOnExport`, `UpdateMeasurement`, the panel drag handlers, `BuildChartContextMenu`, `ChartContextMenu_Opening`,
  `LineCheck_CheckedChanged`, `ShowPendingData`, `ClearChartData`, `ResetView`, `ExportGraphButton_Click`). The file stays ASCII (the Δ characters are written as `\u0394`). The documentation file is now
  `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_28.md` (the `_27` file is replaced by it).

- **Change (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_27`, not tested yet, not compiled yet): the oldest part of a long Data Log graph is thinned out (min / max decimation) instead of scrolling off the left side.**
  Before, a line of the graph kept the newest `_DataLogView_MaxPlotPoints` (100000) points and the oldest points were deleted, so in a long session (more than about 27.8 hours at 1 s, 66 minutes at 0.04 s) the start of the
  session disappeared from the graph. Now, when a line has more than 100000 points, the **older half** of its points is thinned out: of every **4 neighbouring points the lowest and the highest are kept** (they are real points with
  their own time, in time order), so a peak or a dip is never lost and the whole session stays on the graph. The newer half is not changed, so at least the newest 50000 samples always have full detail; points that were thinned out
  are thinned out again the next time, so the older the data the coarser it is. The very first point of a line is always kept (the left end of the graph stays at the start of the session) and a group with a `NaN` also keeps its
  first `NaN` (a gap stays a gap). The number of points never exceeds 100000. The graph line is filled again when points were thinned out (a short pause of the window, once per about 25000 new samples). Limits: zooming into an
  old part shows only the kept points (every sample is in the CSV file), and the table is unchanged (newest `_DataLogView_MaxRows` (20000) rows). The new setting `_DataLogView_ThinOldPoints` (default 1) switches this off:
  0 = the old behavior (oldest points removed, scroll off the left side). The texts about this (the warning window for sessions with many samples, the status line after a live change of the duration or the interval and the
  notice of the Data Log window) follow the setting. Simulated outside the program (2 million samples with spikes and gaps): the lowest and highest value of the log are kept, the time stays in order, the left end stays at the
  start, never more than 100000 points. Change in `DataLogGUI.h` (new class `LogSeriesBuffer` with `LimitPoints`; `EnsureSeriesBuffers`, `SyncChartSeries`, `ShowPendingData`, `ClearChartData`, `ResetView`), `RMH_Application_ThermalViewer.h`
  (`_DataLogView_ThinOldPoints`) and `RMH_Application_ThermalViewer.cpp` (warning texts). Note: `RMH_Application_ThermalViewer.cpp` uses an older Windows text encoding; upload it as a file on GitHub (do not copy-paste it).

- **Change (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_27`, not tested yet, not compiled yet): the log file is read in blocks, so a very long log file opens without a memory spike and without the 2 GB limit.**
  The Data Log window read everything that was new in the file in one piece: one byte array of the whole new part (`(int)` of a 64 bit length: for more than 2 GB this is a wrong or negative size; an error was swallowed, so the
  window stayed empty or showed wrong data), converted to one text (2 bytes per character) and split into one string per line - several times the size of the file in memory, and the window frozen meanwhile. Now the file is read in blocks of
  `_DataLogView_ReadBlockBytes` (512 KB). **At most `_DataLogView_ReadTimeBudgetMs` (200 ms) are used per refresh**; when the file is not finished the window refreshes again after 50 ms (instead of 1000 ms) until it has caught up,
  so the program stays usable while a long file loads, and the status line shows **Reading the log file: NN %**. The table and the graph are drawn **once**, when the view has caught up (not again and again while reading). The values
  go to point lists (`LogSeriesBuffer`, see the entry above) and only the newest `_DataLogView_MaxRows` lines are kept for the table (their rows are made at the end), so a log with millions of lines does not create millions of
  table rows or chart points. A character that is split over two blocks (UTF-8) is kept together with a `Decoder` (this also fixes the same split between two refreshes of a running session). A running session looks the same as
  before. The clear-graph button and a restart of the view reset the new state. Change in `DataLogGUI.h` (`RefreshLogView`, `ProcessNewText`, new `ShowPendingData`, `SyncChartSeries`, `EnsureSeriesBuffers`, `UpdateStatusText`,
  `ClearViewButton_Click`, new members `SeriesBuffers`, `PendingLines`, `ViewDecoder`, `ReadBuffer`, `CharBuffer`, `LoadingBehind`, `LoadTargetLength`, `ViewHasNewData`) and `RMH_Application_ThermalViewer.h`
  (`_DataLogView_ReadBlockBytes`, `_DataLogView_ReadTimeBudgetMs`). The documentation file is now `README_IRCAM-for-T2Splus_V2_2Dplots_expansion_27.md` (the `_26` file is replaced by it).

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_26`, not tested yet, not compiled yet): crash recovery of unsaved data logging sessions at start-up.** A data logging session is written to a temporary file in
  `%TEMP%\IRCAMThermalViewer_DataLogging` while it runs, and the save / delete question is asked when it ends. After a crash, a power loss or a killed process that question was never asked and the file stayed
  in the temporary folder unnoticed. Now the program looks in that folder when it starts (after the main window is shown, **before** the automatic start-up sequence, so the window does not appear over the
  "please wait" window) and, when it finds session files, shows the **Unsaved Data Logging Sessions Found** window: a list (file name, last written, samples, logged time, size; newest first) and four buttons.
  **Save** moves the selected file(s) to the default save path (never overwrites: `_recovered`, `_recovered2`, ... is added to the name; the temporary file is only deleted when the copy has the same size; on an error
  the file is kept). **Open** shows the file in the Data Log window, opened as a separate window so the automatic start-up does not replace it; the file stays in the temporary folder, so it is offered again at the next
  start-up until it is saved or deleted. **Delete** asks first (default No) and deletes the selected file(s) permanently. **Decide Later** keeps everything. The window closes by itself when no file is left.
  Details: files **without a sample** (only the header line, or empty) are deleted without a question and a status line says so; the **data delimiter** of every file is read from its header line (it is not stored
  elsewhere), so a file written with another delimiter than the current setting is still shown correctly - the delimiter setting of the program is **not** changed by Open; a file that cannot be read is still
  listed (never deleted without a question). **A second instance of the program does not offer the session of the first one:** while a session runs a small lock file `<session file>.lock` is held open
  (`FileOptions::DeleteOnClose`); Windows removes it when the process ends, also after a crash, and a lock file left by a power loss is recognised as not held. It is released in
  `RMH_ThermalViewer_FinishDataLoggingSession` after the save / delete question. If the default save path is the temporary folder itself nothing is offered. The scan never stops the start-up (an error gives a status
  line). Data Log window: the notice about the session duration is not shown when the window is opened for a recovered file. Change in new `CrashRecoveryDialog.h` (`RecoveredSessionInfo`, `CrashRecoveryDialog`),
  `RMH_Application_ThermalViewer.cpp` / `.h` (`RMH_ThermalViewer_CheckForUnsavedDataLoggingSessions`, `RMH_ThermalViewer_GetDataLoggingTempFolder`, `RMH_ThermalViewer_AcquireDataLoggingSessionLock`,
  `RMH_ThermalViewer_ReleaseDataLoggingSessionLock`, `RMH_ThermalViewer_SessionFileIsInUse`, `RMH_ThermalViewer_AskToSaveDataLoggingSession` (the former body of
  `RMH_ThermalViewer_FinishDataLoggingSession`), the start code in `RMH_ThermalViewer_StartDataLogging`), `MainGUI.h` (`MainGUI_Shown`), `DataLogGUI.h` (`OpenRecoveredSession`, `GetViewDelimiter`,
  `SuppressNoticeOnce`) and `GlobalObjectsAndVariables.h` (`GlobalVariables::DataLoggingSessionLockStream`). Note: `RMH_Application_ThermalViewer.cpp` uses an older Windows text encoding; upload it as a file on
  GitHub (do not copy-paste it). The new `CrashRecoveryDialog.h` is UTF-8 with an SPDX header.

- **New (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_25`, not tested yet): the data logging sample interval can be changed while a session runs.** The new interval is used at once (a new `ValueChanged` event of
  the interval box): the logging thread reads the interval again in every 50 ms step of its wait, so the sample that is being waited for comes when the new interval is over (a shorter interval that is
  already over gives the sample at once). The session timer and the `Time(ms)` column now add the **time that was really waited** per sample (was: the interval; the same when it does not change), and the end of the
  session uses the last wait. The interval is rounded to a whole millisecond when it is read (0.29 s could become 289 ms) and is never below 40 ms. A change of the duration or the interval that makes the session
  have more samples than the Data Log window shows gives a status line (no window). Change in `RMH_Application_ThermalViewer.cpp` / `.h` (`RMH_ThermalViewer_UpdateDataLoggingSampleInterval`,
  `RMH_ThermalViewer_ReadSessionIntervalMilliSec`, `RMH_ThermalViewer_WarnLiveSampleLimit`, `RMH_ThermalViewer_DataLoggingThreadProcess`, `RMH_ThermalViewer_StartDataLogging`), `ThermalCameraGUI.h`
  (`DataLoggingIntervalUpDown_ValueChanged`) and `DataLogGUI.h` (notice text).

- **Change (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_24`, not tested yet): live data logging settings extended; this replaces the behavior described in the entry below for the plot data sets and for a too short duration.**
  **Duration:** a new duration that is not longer than the time already logged is **no longer accepted**: the session is **not** ended, a warning window explains it, the Hours / Minutes / Seconds boxes are set back to
  the duration of the running session and the session keeps running (a longer duration is still used at once, counted from the start of the session). **Plot data sets:** a data set that is **enabled during a session and was not
  part of it is now added as a new column**, logged from the next sample on (a note line `#<column>=<name>` is written in the file; the rows before it are shorter) and **the new line and table column appear in the Data Log
  window** from that moment. Unchecking a data set that is part of the session still logs `NaN` in its column (gap in the graph), and a changed source is still used from the next sample (note line renames the column).
  **Line color and line width** changed in the plot data set settings during a session now also change the **line in the Data Log graph** (and its check box color); the lines of the Data Log graph use the color and line width of
  their plot data set (before: a fixed color list by column number, line width 1; the same with the default settings). The logging thread reads the number of columns once per sample. Change in
  `RMH_Application_ThermalViewer.cpp` (`RMH_ThermalViewer_UpdateDataLoggingSessionDuration`, `RMH_ThermalViewer_ApplyLiveDataLoggingDataSetChange`, `RMH_ThermalViewer_DataLoggingThreadProcess`,
  `RMH_ThermalViewer_Change2DPlotDataSetAndSettingsPanelColor`, `RMH_ThermalViewer_Change2DPlotDataSetLineWidth`, `RMH_ThermalViewer_StartDataLogging`), `GlobalObjectsAndVariables.h/.cpp`
  (`DataLoggingStyleChangedFlag`, `Plot2DDataSetLineWidthUpDowns`), `ThermalCameraGUI.h` (new array of the line width boxes) and `DataLogGUI.h` (`AddLogColumn`, `GetColumnColor`, `GetColumnLineWidth`,
  `ApplyLiveStyleChanges`, `ApplySourceChangeNote`; the creation of the columns of the header line moved into `AddLogColumn`).

- **New: the data logging duration and the Temperature Plot Data Set Settings can be changed while a session runs** (branch `IRCAM-for-T2Splus_V2_2Dplots_expansion_23`, not tested yet).
  Before, these settings were read once when **Start Logging** was pressed. **Duration:** a new Hours / Minutes / Seconds value is used at once and is the total length of the session,
  counted from the start (1 minute changed to 1 hour after 20 seconds keeps logging until 1 hour after the start); a value shorter than the time already logged ends the session with the
  next sample; a status line tells the change. The duration is now calculated in `unsigned long` (the hours box goes up to 719 and the milliseconds overflowed a signed 32 bit integer).
  The sample interval is still read at the start. **Plot data sets:** a changed **source** of a data set that is part of the session is logged from the next sample on (the last value of the
  old source is not reused), a `#<column>=<name>` note line is written in the file and the Data Log window renames the table header, graph legend and line check box; an **unchecked** data
  set keeps its column and logs `NaN` (a gap in the graph) until it is checked again; a data set that was not part of the session at the start is not added (status message, logged from the
  next session) because the columns of the session file are fixed. The notice of the Data Log window about the duration is updated. Change in `RMH_Application_ThermalViewer.cpp` / `.h`
  (`RMH_ThermalViewer_ReadSessionDurationMilliSec`, `RMH_ThermalViewer_UpdateDataLoggingSessionDuration`, `RMH_ThermalViewer_ApplyLiveDataLoggingDataSetChange`,
  `RMH_ThermalViewer_StartDataLogging`, `RMH_ThermalViewer_DataLoggingThreadProcess`), `ThermalCameraGUI.h` (`DataLoggingDurationUpDown_ValueChanged` and the data set callbacks),
  `GlobalObjectsAndVariables.h/.cpp` (`DataLoggingColumnDataSetIndex`, `DataLoggingColumnEnabled`, `DataLoggingColumnSourceChangedFlag`, `DataLoggingColumnSourceNames`) and `DataLogGUI.h`
  (`ApplySourceChangeNote`, `ProcessNewText`).

- **Bug fix: the Data Log graph jumped horizontally (the right edge moved) while logging, with X-Axis Number Of Ticks on a fixed number and also on Auto.** The graph used the
  automatic layout of the chart, which makes the plot area (the part inside the axes) smaller or larger whenever the width of an axis label changes, for example a time label on the
  right end of the time axis that comes and goes while the log grows. The round tick steps (next entry) were not enough. Now the plot area has a **fixed size**, set in pixels from each side
  of the graph (left 75, right 40, top 12, bottom 55, plus about 30 at the top while the graph title is shown) and converted to percentages for the chart, so a label can no longer move
  it. It is only written when it changes (window resize, graph title shown / hidden), not at every refresh. **While the graph is zoomed the automatic layout is used** (the zoom scroll
  bars need room; the plot area does not change by itself then). The margins are constants at the top of `UpdatePlotAreaLayout`: increase one if an axis title or label is cut off.
  Reported as working; not tested on every window size. Change in `DataLogGUI.h` (new `UpdatePlotAreaLayout`, `LogChart_SizeChanged`; called from `ApplyAxisSettings`,
  `UpdateGraphTitleVisibility` and `BuildChart`).

- **Bug fix: with X-Axis Number Of Ticks other than Auto, the Data Log graph changed its size and the last time value appeared and disappeared at random moments.** The tick interval was
  the range divided by the number of ticks (a different odd value at every refresh), written to the axis together with the range, so the chart laid the axis out again every second.
  Now the interval is a round time step (1, 2, 3, 5, 10, 15, 20, 30 s, the same in minutes, 1, 2, 3, 6, 12 h, whole days; milliseconds for a deep zoom), the smallest one that gives at
  most N intervals over the range (locked X range, zoomed view, or the log from 0:00:00 to the newest point). It is only written to the axis when it changes, and the time axis range is
  left automatic. **The number of ticks is now a maximum** (the result is between about N / 2 and N, at round times), and the ticks are at round times. **Auto**, the zoom, a locked X
  range and the Y ticks are unchanged. This bug was in earlier versions. Change in `DataLogGUI.h` (`ApplyAxisSettings`, new `GetRoundTickSeconds`, `GetDataEndTime`, `XIntervalSeconds`).

- Data Log window: **new check box Show Graph Title**, before **Auto-scroll table to newest**, **not ticked** by default. Ticked shows the title above the graph and in the
  exported image (`Title` until a title is typed); not ticked hides it (the text is kept). **The title is edited directly: double-click it on the graph**, type, **Enter** (or click
  elsewhere) keeps, **Esc** cancels; a new title ticks the check box, an empty text hides the title (unticks it, text back to `Title`). **Export Graph** opens the Graph Title window also
  when the title is hidden (new title shows it, empty text hides it, same text keeps it as it is). **The right-click menu item Set Graph Title... is removed.** The separate Data Log
  window is 1130 px wide (was 1000) and Auto-scroll moved right. Change in `DataLogGUI.h` (`ShowTitleCheckBox`, `UpdateGraphTitleVisibility`, `ApplyGraphTitleText`,
  `LogChart_MouseDoubleClick`, `BeginTitleEdit`, `EndTitleEdit`, `TitleEditBox`, `ShowGraphTitleWindow`, `BuildLayout`, `BuildChart`).

- Data Log window: the factor of the bigger text in the exported image is now fixed (1.2, constant `TextScale` in `ExportGraphButton_Click`); the macro `_DataLogExport_TextScale`
  is removed. Change in `DataLogGUI.h`.

- Data Log window: **higher resolution of the exported image**. The image has 3 times more pixels in width and height. The graph is taken as a vector drawing (EMF+) and
  drawn at the high resolution (falls back to the stretched picture when that fails); the strip and the table are drawn at the high resolution too. JPEG images are saved
  with quality 95. Macros at the top of `DataLogGUI.h`: `_DataLogExport_ResolutionScale` (3), `_DataLogExport_UseVectorChart` (1; 0 = picture of the screen size),
  `_DataLogExport_JpegQuality` (95). Change in `DataLogGUI.h` (`ExportGraphButton_Click`).

- Data Log window: **Add Notes button and notes in the exported image**. New **Add Notes** button between **Reset Zoom** and **Export Graph** opens the **Graph Notes**
  window (multi-line text, up to 2000 characters, **Set Notes** / **Cancel**, empty text removes the notes). **Export Graph** now asks for the notes after the graph
  title, with the same behavior as the title (shows the notes that are set now to keep, edit or empty them; **Cancel** cancels the export). The notes are written
  in the exported image in a **Notes** cell on the right of **Other Information**, wrapped to the width of the cell; without notes there is no Notes cell. Like the
  title, the notes stay until changed (not saved with the log file or between program runs). To make room, **Export Graph** is narrower (115 px), **Auto-scroll
  table to newest** moved right and the separate Data Log window is 1000 px wide (was 900). Change in `DataLogGUI.h` (`AddNotesButton_Click`,
  `ShowGraphNotesWindow`, `GraphNotes`, `BuildLayout`, `ExportGraphButton_Click`).

- Data Log window: **the information below the exported graph is now a table**. Cells from left to right: **Thermal Camera Configuration** (as before),
  **Export Information** (Date, Time, Logged Time, Session Duration Setting, Sample Interval, Samples In Data Log), **Other Information** (Log File, Camera Model,
  Camera Temperature Range, Auto Calibration, Drift-Based Calibration, Temperature Unit) and **Notes**. Each cell has a heading band and borders, label on the left
  and value next to it, and the cells in a row have the same height. Cells that do not fit the width of a narrow image go to a next row (notes: at least 220 px or a
  full row). The Log File line shows `none` when there is no session file. Change in `DataLogGUI.h` (`ExportGraphButton_Click`, `GetExportInfoLines` now fills
  two lists, new `SplitInfoLine`).

- Data Log window: **text in the exported image is 20 % bigger than the axis values**. All text apart from the values on the axes (line names, first / last axis
  values, table, title of the graph, titles of the axes) has the font of the axis values (for example `20.0`, `0:00:00`, read from the graph itself) at 1.2 times the
  size; the axis values keep their size. The title and axis titles on the screen are only made bigger while the image is made.
  Change in `DataLogGUI.h` (`ExportGraphButton_Click`).

- Data Log window graph: **thermal camera configuration list in an exported image**. **Export Graph** now adds a list **below the graph** with the heading
  **Thermal Camera Configuration:** and one line per setting of the Thermal Camera Configuration panel (Settings): **Temperature Correction**,
  **Ambient Temperature**, **Reflected Temperature**, **Surrounding Humidity** (%), **Object Surface Emissivity** and **Surface Distance** (m), for example
  `Ambient Temperature: 23.0 °C`. The temperatures are in the temperature unit of the program, like the panel. The values are the ones **in use by the
  camera at the moment of the export** (the ones set with the Set button of the panel, not text typed in the panel and not yet set), not the ones at the time
  the data was logged. The image gets taller by the height of the list; the graph and the strip above it are not changed. Change in `DataLogGUI.h`
  (`ExportGraphButton_Click`, new `GetCameraConfigLines`).

- **Bug fix: Ambient and Reflected temperature swapped when the temperature unit is changed.** In the Thermal Camera Configuration panel, changing the temperature
  unit (°C / °F / K) wrote the Reflected temperature into the Ambient box and the Ambient temperature into the Reflected box. It was only visible when the two
  values differ (the defaults are equal), and pressing **Set** afterwards would have written the swapped values to the camera. The two boxes now get their own
  values (the same assignment that the read-from-camera and default-recover routines already used). Change in `RMH_Application_ThermalViewer.cpp` (the
  temperature unit change routine, "Update the parameter values of the camera configuration NumericUpDowns"). Note: this file uses an older Windows text
  encoding; upload it as a file on GitHub (do not copy-paste it).

- Data Log window: **a new data logging session starts with the zoom reset**. When the window switches to the file of a new session (Start Logging, hotkey, plot
  menu, alarm or trigger event), both axes go back to the whole view and the border of the Reset Zoom button returns to normal. Before, a zoomed view of the
  previous session stayed, and a time range that the new session had not reached yet showed an empty graph. A locked X / Y range is not a zoom and stays.
  Change in `DataLogGUI.h` (`ResetView`).

- Data Log window graph: **"Export Information" list next to the camera configuration list in an exported image**. On the right of the **Thermal Camera
  Configuration:** list the image now has a second list, **Export Information:**, for later reference: **Date** and **Time** of the export, **Camera Model**
  (for example `InfiRay T2S+ V2`), **Camera Temperature Range** (Low / High), **Auto Calibration** (Off, or On with its period in seconds),
  **Drift-Based Calibration** (Off, or On with its threshold), **Log File** (name of the session file, when there is one), **Sample Interval**, **Session
  Duration Setting**, **Samples In Data Log**, **Logged Time** (elapsed time of the last sample in the graph) and **Temperature Unit**. When the image is too
  narrow for two columns, the second list is written below the first. All values are the ones at the moment of the export (settings are not stored in the log
  file). Change in `DataLogGUI.h` (`ExportGraphButton_Click`, new `GetExportInfoLines`, new include of `RMH_SupportedIRCameras_Resources.h` for the model names).

- Data Log window graph: new macro `_DataLogScrollBar_ApplyColors` at the top of `DataLogGUI.h`. 1 (default) = the lighter gray scroll bar colors below,
  0 = the scroll bars keep the default colors of the chart control. Only meant to compare the two when checking the scroll bar behavior while logging.

- Data Log window graph: **scroll bars, arrows and Reset Zoom buttons are lighter gray** on both axes (time axis and temperature axis), so they are easier to
  see when the graph is zoomed. Track: dark gray (70 / 70 / 70), buttons - arrows, Reset Zoom button and the sliding part - light gray (200 / 200 / 200), symbols
  on the buttons dark (40 / 40 / 40). The three colors are the macros `_DataLogScrollBar_TrackColor`, `_DataLogScrollBar_ButtonColor` and
  `_DataLogScrollBar_LineColor` at the top of `DataLogGUI.h`. Change in `DataLogGUI.h` (`BuildChart`, new `StyleAxisScrollBar`). Note: the Reset Zoom button
  meant here is the small button at the end of the scroll bar, not the **Reset Zoom** button above the graph.

- Data Log window: the **Clear View** button is now called **Clear Graph**. Its question window has the title "Clear Graph" and asks **"Are you sure
  you want to clear the graph and the table?"** (the button still empties both the table and the graph, as before; only data logged from now on is
  shown, the file is not changed). Change in `DataLogGUI.h` (`BuildLayout`, `ClearViewButton_Click`). Older entries in this file still use the old name.

- Data Log window: the **border of the Reset Zoom button turns orange** (dark orange, RGB 255 / 140 / 0) while the graph is zoomed in (time axis and / or
  temperature axis) and goes back to the normal gray border of the other buttons when the zoom is reset (Reset Zoom button, or when a range is
  locked / unlocked). Only the border color changes. Change in `DataLogGUI.h` (new `UpdateZoomIndicator`, called from `LogChart_AxisViewChanged`,
  `ResetZoomButton_Click` and the 1 s refresh timer as a safety net).

- Data Log window graph: **frame around the graph**. The plot area now always has a border on all four sides, like **Show Plot Border Box** in the
  2D plot of the Plots window (there is no right-click item to show / hide it: it is always shown). Before, only the left (Y) and bottom (X) axis
  lines were drawn. The top and right sides are the secondary axes with only their line switched on (same gray as the axis lines; no labels, tick
  marks or grid lines), so the layout of the graph does not change. The frame is part of an image saved with **Export Graph**. Change in `DataLogGUI.h`
  (`BuildChart`).

- Data Log window graph: **Export Graph always shows the last (maximum) value of the time axis and of the temperature axis**. Before, the labels on
  the axes only show the tick marks, so when the end of an axis did not fall on a tick (zoomed view, locked range, number of ticks, automatic range) the
  maximum duration and the maximum temperature could not be read in the saved image. Now the strip above the graph (where the names of the lines are)
  gets a line with the first and last value of both axes as shown at the moment of the export, for example
  `Time axis: 0:00:00 to 1:02:37 (h:mm:ss)      Temperature axis: 20.5 to 134.2 °C`. The line is split in two rows when the graph is too narrow for one
  row. The values follow what the graph shows: zoom, locked X / Y range and automatic range. Only a **zoomed** time range shorter than one minute is
  written with milliseconds (`h:mm:ss.fff`); in every other case (not zoomed, locked range, 60 s or more) the time is `h:mm:ss`; the temperature has one to three decimals. The axes themselves and the image size of the graph are not changed.
  Change in `DataLogGUI.h` (`ExportGraphButton_Click`, new `GetAxisRangeTexts` and `FormatAxisTime`). Note: the values are the ends of the axes (the
  visible range), not the highest sample of a line; with an automatic range the axis end can be a little above the highest sample.

- Spikes / dips in the **2D plot and in the data logging file during a camera shutter calibration** are removed. Cause: while the shutter
  calibration runs (shutter closed, non-uniformity map and temperature look-up table regenerated, shutter reopened) the video thread kept
  processing frames, so the plot and the data logging thread picked up the values of the closed shutter and of the first frames after it
  reopened (maximum, minimum, center, points, lines and ROI values collapsing towards the shutter temperature). Now the **last good value of every
  data set is held (frozen)** for the whole calibration plus a settle time of 300 ms. This applies to the 2D plot feed (all 10 data sets) and to the
  data logging thread (the CSV file), and to every calibration: periodic (auto) calibration, temperature-drift-based calibration, the Calibrate
  Camera button and the calibration after a temperature range switch. The frozen samples are written as a repeated last value; the CSV format is
  not changed (no extra column, so the Data Log window and the MATLAB examples keep working). The settle time is `_CalibrationFreezeSettleTimeMs`
  in `RMH_SupportedIRCameras_Resources.h`. Changes in `GlobalObjectsAndVariables.h/.cpp` (`CalibrationActiveFlag`, `CalibrationSettleUntilTick`,
  `RMH_IsCalibrationFreezeActive`), `RMH_ThermalCameraSupport_Library.cpp` (`RMH_IRThermalCamera_CalibrateThermalCamera` sets and clears the freeze),
  `RMH_Application_ThermalViewer.cpp` (new `RMH_FreezeValueDuringCalibration`, used in `RMH_ThermalViewer_ImageProcessingSequence` and
  `RMH_ThermalViewer_DataLoggingThreadProcess`). Not changed: the calibration code and the video thread still use the same frame buffers without a
  lock, so a single outlier frame right after a calibration is still possible in theory (see README section 7).

- Closing the application while **data logging is running** now asks first. A window "Data Logging Is Running" says that the session is stopped
  if the application is closed and asks **"Are you sure you want to close the application?"** (the default button is **No**).
  - **No**: the application stays open and the logging continues.
  - **Yes**: the session is stopped, the program waits (up to 3 seconds) for the logging thread to finish, and the usual question "Do you want
    to save this data logging session?" is asked. **Yes** there saves the file to the default save path, **No** deletes it. After this the
    application closes.
  - When Windows itself is shutting down no question is asked; the session is only stopped.
  Change in `MainGUI.h` (`MainGUI_FormClosing`).

- Temporary data log file when the application is closed during logging. Before, the file `DataLogSession_*.txt` stayed in
  `%TEMP%\IRCAMThermalViewer_DataLogging` when the application was closed while logging ran, because the save / delete question was never asked
  (the question is asked when the logging thread completes, and the application had already closed). With the change above the question is asked
  before closing, so the file is saved or deleted. A file can still stay behind in that folder only after a crash, a power loss or when the process is
  killed; it holds the samples written so far and can be opened or deleted by hand. Change in `MainGUI.h` (`MainGUI_FormClosing`).

- Data Log window: the **Start Logging** and **Stop Logging** buttons are exactly like the other buttons again (same background, same text color and
  font). Only the **border** keeps its color: **dark green** for Start Logging and **dark red** for Stop Logging. Change in `DataLogGUI.h`
  (`SetButtonTextColor` is replaced by `SetButtonBorderColor`).

- Data Log window graph: the **scroll bar of the zoomed time (X) axis** works now. After zooming in, the arrows of the bar jumped straight to the
  beginning or the end of the log, and dragging the bar did not move the view. Cause: the time axis is a date / time axis (values in days) and the
  scroll steps had their default size of one whole unit, which is far larger than a zoomed range (the bar snapped to the ends). The scroll steps
  are now set in milliseconds: the smallest step is 1 ms and an arrow moves the view by a tenth of the visible range (updated at every zoom or
  scroll). The scroll bar of the temperature (Y) axis had the same problem (default step of 1 unit) and got a fine step (smallest 0.001, an arrow
  moves a tenth of the visible range). While the graph is zoomed the X-axis tick setting no longer recalculates the axis scale, so it does not
  interfere with scrolling. Change in `DataLogGUI.h` (`BuildChart`, new `UpdateScrollSteps`, `LogChart_AxisViewChanged`, `ApplyAxisSettings`).

- Data Log window: the **Start Logging** and **Stop Logging** buttons have their original dark gray background and hover colours back (the light gray
  background of the previous change is removed). The dark green / dark red text and border colours stay (the text stays bold). Change in
  `DataLogGUI.h` (`SetButtonTextColor`).

- Data Log window: the text of the **Start Logging** button is now **dark green** and the text of the **Stop Logging** button is **dark red**
  (both bold), with a border in the text color. (A light gray background that was added with this change was removed again, see above.) Change in `DataLogGUI.h` (new routine `SetButtonTextColor`,
  used in `BuildLayout`).

- Left menu: the **Data Log** text no longer overlaps its image. Cause: the column widths of the Data Log item were fixed values written
  in code (100 % + 60 px), while the other items (Settings, Stream, 3D Surface, Plots, Emissivity) are scaled by the main GUI, so on this
  screen the Data Log button was too narrow, the text wrapped into two lines ("Data" / "Log") and the first line was drawn over the image.
  The column widths of the Data Log item are now copied from the Plots item as they are at run time, the button takes over the padding and
  text / image relation of the Plots button, and a non-breaking space is used in the text so it can never wrap. "Data Log" now shows under
  its image like the other items. Change in `MainGUI.h` (`AddDataLogMenuItem`).

- Data Log window: **Export Graph** now first opens the same "Graph Title" window as **Set Graph Title...** (it is one shared routine,
  `ShowGraphTitleWindow`). The window shows the title that is set now, so it can be kept as it is, edited or replaced (an empty text removes
  the title). **Set Title** applies the title and continues with the save window; **Cancel** cancels the export. The title that is entered stays
  set for the graph, like with the menu item. Change in `DataLogGUI.h` (`ExportGraphButton_Click`, `GraphTitleMenuItem_Click`).

- Data Log window graph: graph title. A new right-click menu item **Set Graph Title...** (below "Temperature At The Cursor") opens a window
  to type a title (up to 200 characters). The title is shown in bold at the top center of the graph, above the plot area, and is part of an image saved
  with **Export Graph**, so the image shows what the graph is about. An empty text removes the title. The title is kept when the view is cleared or
  a new session starts, but it is not saved: it is empty again when the program is restarted. Change in `DataLogGUI.h` (`BuildChart`,
  `GraphTitleMenuItem_Click`).

- Data Log window graph: X-axis (time) range items in the right-click menu, the same as for the Y axis. Four new items, in their own block
  above the Y-axis block:
  - **X-Axis Range: Auto** (status line; **X-Axis Range: Locked h:mm:ss To h:mm:ss** when locked),
  - **Set X-Axis Range And Lock...** - a window for a start and an end time (elapsed time of the log session, h:mm:ss; m:ss or seconds also
    work, decimals allowed, for example 0:05:30 or 1:00:00.5). An invalid text shows a warning and the window opens again; an end that is not
    later than the start is corrected (start + 1 s),
  - **Lock X-Axis At Current Range** - locks the time range that is shown now (the zoomed range, or the whole range), rounded outwards to 0.1 s.
    Enabled while the axis is not locked,
  - **Unlock X-Axis (Auto Range)** - the time axis follows the data again. Enabled while locked.
  While the X axis is locked, the graph shows only that time range (new data outside it is still collected, but not shown). Drag-zooming
  and the X-axis number of ticks work inside the locked range. The lock is not saved (it resets when the program is restarted).
  Change in `DataLogGUI.h` (`XSetRangeMenuItem_Click`, `XLockCurrentMenuItem_Click`, `XUnlockMenuItem_Click`, `GetXViewRange`,
  `FormatRangeTime`, `ParseRangeTime`, `ApplyAxisSettings`).

- Data Log window: **Export Graph** button, next to Start Logging / Stop Logging / Show Log File / Clear View / Reset Zoom. It saves the graph
  as an image: a save window (PNG, JPEG or BMP; the format follows the file extension, PNG by default) opens with the session file name + `_graph`
  as the file name. The image shows the graph as it is shown now (zoom, ticks, locked Y range) at the size of the graph on the screen, without
  the hidden lines, and has a strip above the graph with the names of the lines that are shown, in the color of the lines (the graph has
  no legend of its own since the line check boxes were added). The mouse cursor temperature label is not part of the image. A message is shown
  when there is no graph yet or when saving fails. The buttons of the top row were made a little narrower to make room (the window
  layout is otherwise unchanged). Change in `DataLogGUI.h` (`ExportGraphButton_Click`, `BuildLayout`).

- Data Log window graph: check box per graph line. Each line of the graph now has a check box above the graph (below the Start Logging /
  Stop Logging / Show Log File / Clear View / Reset Zoom buttons), with the name of the line in the color of the line. Un-tick a box to
  hide that line from the graph, tick it to show it again. All lines are shown (ticked) when a log is opened or a new session starts.
  This replaces the legend of the graph (the boxes name the lines, the legend is removed). A hidden line is only hidden: its data keeps
  being collected and is still in the table and in the log file. Hidden lines are ignored by the automatic Y-axis range and by the
  Y-axis tick / range settings, so the Y axis fits the lines that are shown. Changes in `DataLogGUI.h` (`LineChecksPanel`,
  `LineCheck_CheckedChanged`, `ProcessNewText`, `ResetView`, `GetDataRange`).

- Data Log window graph: right-click menu item **Lock Y-Axis At Current Range** (like in the Plots window), between "Set Y-Axis Range
  And Lock..." and "Unlock Y-Axis (Auto Range)". It locks the temperature axis at the range that is shown now (the zoomed range, or the
  whole range), rounded outwards to one decimal. It is enabled while the axis is not locked. The "Set Y-Axis Range And Lock..." window
  uses the same shown range as its start values. Change in `DataLogGUI.h` (`YLockCurrentMenuItem_Click`, `GetYViewRange`).

- Data Log window graph: right-click menu. The left click that switched the mouse cursor temperature on or off is removed (a left click
  does nothing now; dragging with the left button still zooms). A right click in the graph opens a menu with the same items as the
  right-click menu of the Plots window, plus the cursor temperature:
  - **Temperature At The Cursor** (check item): shows / hides the label with the temperature and the elapsed time at the mouse cursor.
    The label also hides while the mouse is outside the graph.
  - **X-Axis Number Of Ticks** (Auto, 5, 10, 20, 25, 50) and **Y-Axis Number Of Ticks** (Auto, 5, 10, 15, 20, 25, 30). The tick spacing is
    the visible range divided by the number; it follows zooming, Reset Zoom and new data. With Y ticks set and the range not locked,
    the Y axis fits the data (small margin, rounded to 0.1). Auto (default) leaves the scaling of the chart as before.
  - **Y-Axis Range: Auto / Locked (min To max)** (status line), **Set Y-Axis Range And Lock...** (window for a minimum and maximum)
    and **Unlock Y-Axis (Auto Range)**.
  The lock and the tick settings are not saved (they reset when the program is restarted). Change in `DataLogGUI.h`
  (`BuildChartContextMenu`, `ApplyAxisSettings`).

- Data Log window graph zoom: dragging a rectangle with the left mouse button now zooms both the time (X) and the temperature (Y) axis
  to the area of the rectangle. Before, only the temperature axis zoomed: the time axis is a date / time axis, and the selection
  snapped to a large time unit. The selection cursors of both axes are now set to a fine step (X: 1 ms, Y: 0.001) and the smallest
  zoomed view is also small (X: 1 ms, Y: 0.001), so the rectangle is used as drawn. Reset Zoom is unchanged. A click without
  dragging no longer does anything (the cursor temperature label is in the right-click menu now). Change in `DataLogGUI.h` (`BuildChart`).

- Data logging: warning for sessions with many samples. When Start Logging is pressed (Data Log window button, the plot's right-click
  menu or hotkey M) and the session is set to more than 100000 samples (duration divided by sample interval), a window explains the
  situation: the Data Log window shows at most the newest 100000 samples in the graph and the newest 20000 rows in the table, the oldest
  samples scroll off the left side of the graph and out of the table, and every sample is saved in the log file. **Start** starts
  logging, **Cancel** does not start, so the interval or duration can be changed first. A start by a temperature alarm or a trigger event
  shows no window (it would block an automatic action), only a status message. The notice that is shown when the Data Log window is opened
  has the same note for such a session. The limits (`_DataLogView_MaxRows`, `_DataLogView_MaxPlotPoints`) moved to
  `RMH_Application_ThermalViewer.h`; `RMH_ThermalViewer_StartDataLogging` has a new parameter `AskUserAboutSampleLimit` (default true).
  Changes in `RMH_Application_ThermalViewer.cpp/.h` and `DataLogGUI.h`. No limit or default value was changed.

- Data logging file names: a session file is now named `DataLogSession_ddMMMyyyy_HH-mm-ss.txt`, for example
  `DataLogSession_12Nov2026_09-57-39.txt` (12 = day, Nov = month abbreviation in English, 2026 = year, 09 = hour, 57 = minutes,
  39 = seconds). The old name was a run of digits (`HHmmssfffddMMyyyy`). The English month abbreviation is used on every PC
  (invariant culture). Change in `RMH_Application_ThermalViewer.cpp` (`RMH_ThermalViewer_StartDataLogging`).
- Data Log window graph: a left click in the graph switches a mouse cursor label on or off, like in the Plots window. While on, the
  label follows the mouse and shows the temperature at the cursor position (in the program's temperature unit) and the elapsed time,
  for example "Temperature: 25.43 C   (0:01:23)", or "Temperature: N/A" when the cursor is outside the plot area. Dragging a rectangle
  (zoom) is not treated as a click. Change in `DataLogGUI.h`. **Replaced in the entry "Data Log window graph: right-click menu" above: the left click no longer does this.**

- Data logging: confirmation windows and temporary session file.
  - Data Log window: **Stop Logging** and **Clear View** now ask "Are you sure ...?" (Yes / No). "No" closes the window and does
    nothing (logging keeps running, the view is not cleared). Both windows default to "No".
  - A data logging session is now written to a temporary file (`%TEMP%\IRCAMThermalViewer_DataLogging`) instead of directly to the
    default save path. When the session ends, a window asks "Do you want to save this data logging session?". **Yes**: the file is
    copied to the default save path and the temporary file is deleted (if saving fails, the error is shown and the temporary file is
    kept). **No**: the temporary file is deleted. This stops unwanted files piling up on the Desktop.
  - The save question appears however the session ends: Stop Logging button, hotkey N, the plot's right-click menu, a temperature
    alarm or trigger event, or the end of the session duration. It is shown by the data logging thread's `RunWorkerCompleted` event
    (`RMH_ThermalViewer_FinishDataLoggingSession`), after the last sample was written.
  - The data logging thread now waits for the sample interval in 50 ms slices, so a stop request is handled at once (and the save
    question appears quickly) instead of after up to one full interval. No extra sample is written after a stop.
  - Start Logging while the previous session is still waiting for its save / discard answer shows a warning instead of starting.
  - The Data Log window follows the session file to its new place after it was saved.
  - New global `GlobalVariables::DataLoggingSessionFolderString` (folder that holds the session file now).
    Changes in `DataLogGUI.h`, `TempMeasGUI.h`, `RMH_Application_ThermalViewer.cpp/.h`, `GlobalObjectsAndVariables.h`.

- Custom build identification: the main window title bar ends with "CUSTOM BUILD FOR THE INFIRAY T2S+ V2 (T2S+_A2)" and a start-up
  status message says this version is built specifically for that camera (`_CustomBuild_TitleSuffix`, `_CustomBuild_StartupMessage`).

- Data Log window: a new item "Data Log" in the left menu (between "Plots" and "Emissivity"), with its own pop-out button, shows the
  values collected by the Data Logging feature in a table, in near real time (the CSV file written by Data Logging is read once per
  second). It follows the data logging session settings (data sets, interval, duration). The window has Start Logging / Stop Logging
  buttons (the same as the data logging menu), a status line (running or stopped, file, samples, elapsed time of the session,
  interval), Show Log File, Clear View and an auto-scroll option. At most 20000 rows are kept in the table; the complete data is
  always in the CSV file. The window also draws the values as a graph (temperature against time) above the table; drag a
  rectangle in the graph to zoom and use Reset Zoom to go back. The time axis shows the elapsed time of the log session from
  0:00:00 (h:mm:ss, also beyond 24 hours), and the axis titles show the units (the temperature unit follows the program setting).
  At most 100000 points per line are kept in the graph and 20000 rows in the table (old ones are removed in blocks).
  When the window is opened, a notice shows the current data logging session duration and sample interval and where to change them.
  New file `DataLogGUI.h`; changes in `MainGUI.h`, `GlobalObjectsAndVariables.h/.cpp`.
- 2D plot Y-axis range: the plot's right-click menu has new items to set a fixed Y-axis minimum and maximum and lock it ("Set Y-Axis
  Range And Lock...", "Lock Y-Axis At Current Range", "Unlock Y-Axis (Auto Range)"). Data outside a locked range is limited to the
  edges of the plot area. Changes are in `RMH_OpenGL_2DPlot.h` and `TempMeasGUI.h`.
- 2D temperature plot (`RMH_OpenGL_2DPlot.h`): the OpenGL window was created at four times the size of the panel, which some older
  graphics drivers (found on an Intel HD Graphics 2000, driver 9.17.10.4459) could not handle - black plot background, no text, garbled
  lines. The window is now created at the panel size and follows it when it is resized. A right-click on the plot's overlay opens
  the plot's context menu.
- 2D temperature plot start: the data set check boxes of the plot settings start checked without raising their event, so no data set was
  enabled in the plot and it did not start until a setting was changed. The start-up state (data source and enable check box of each
  data set) is now applied to the plot when the program starts (`RMH_ThermalViewer_Apply2DPlotDataSetSettings`).
- Automatic start-up sequence (set `_AutoStart_Enabled` to 0 in `RMH_Application_ThermalViewer.h` to turn it off): after the main
  window opens, IRCAM selects the InfiRay T2S+ V2, connects, switches to the stream window, presses its Calibrate Camera button
  (hotkey Q), sets the auto calibration period to 180 s and enables periodic shutter calibration. While this runs a "custom version - please wait" window is shown; a "READY TO USE" window
  is shown when it is finished, and a "Camera Not Connected" warning window is shown if the camera is not found
  (`_AutoStart_ShowPopupWindows`, also in `RMH_Application_ThermalViewer.h`).

- Pool 3 (InfiRay T2S+ V2) temperatures: two errors made temperatures read far too high.
  1. The detector (FPA) raw value was overwritten by the max/min/center data written to the start of the metadata row, so the
     detector temperature was garbage. The value is now saved before it is overwritten.
  2. The non-uniformity correction put a pixel that sees the shutter at the mean of the baseline frame. The manufacturer's software
     (and the camera's calibration data) expect a fixed level of 6000, so the map is now re-referenced to 6000 for Pool 3
     (`_Pool3_NonUniformityCorrectionLevel`). Press Calibrate after starting the camera.
  Also aligned with the manufacturer's software: shutter temperature fine correction, 256-sensor gray offset of 170, FPA divisor
  37.682, calibration floats read low word first, distance term limited to 20. The shutter register is used again; a fixed
  value can be selected with `_Pool3_UseFixedShutterTemperature` as a fallback.
  A signal gain setting (`_Pool3_PixelGain`, default 1.00 = none) approximates the manufacturer's per-pixel gain map. To tune it: new gain = old gain x
  (T_reference - T_shutter) / (T_ircam - T_shutter) for a hot target, using the shutter temperature shown in the statistics window.

## v3.0.0-community.5 - 2026-09-30

- Two new cameras, contributed by Krzysztof Boksa ([#2](https://github.com/Cyclotronic/OpenRMH-IRCAM/pull/2)). Both
  were tested by the contributor on real hardware; neither has been tested by this project.
  - **Thermal Master P3** (pool 5): the camera has no USB Video Class interface, so it is opened directly through WinUSB
    (`src/p3_winusb_camera.h`/`.cpp`) using the vendor's own protocol, reverse engineered from a USB capture of the vendor
    app. The Calibrate button triggers the camera's shutter, and the Temperature Range button switches the camera between
    its two ranges.
  - **Thermal Master THOR001** (pool 6): a UVC camera that declares an H.264 format but delivers raw 256 x 192 sensor
    values. Temperature is decoded as deci-Kelvin, unlike the other pools. Its range is not yet known.
- The camera list is now shown alphabetically. Each camera keeps a fixed index, which is what a saved session stores, so
  existing sessions still select the same camera; new cameras are appended to the list of indexes and sort themselves in.
- A saved session that names an unknown camera now falls back to Snapshot Analysis mode instead of indexing outside the
  list.
- The camera-adding guide in `docs/DEVELOPER-GUIDE.md` now covers cameras that are not DirectShow devices.

## v3.0.0-community.4 - 2026-09-27

- User manual: the author's manual, converted from the Word original in his source release to Markdown
  (`docs/manual/`) and updated for 3.0.0 as a community edition. The sections on buying and activating a licence and
  the proprietary Terms of Use (which applied to the earlier commercial release and contradicted the MIT licence) are
  removed; the camera list, MATLAB examples and several settings are updated. GitHub Actions builds the PDF
  (`scripts/build-manual.py`, pinned pandoc + Typst). It ships in the installer and the zip as
  `IRCAMSoftwareManual.pdf`, and each release attaches it.
- The User Guide button opens the manual in the system's default PDF viewer. The embedded viewer it replaces worked
  only with Adobe Reader installed. If the PDF is missing or no viewer is installed, the status panel says so.
- Input validation: a frame from a file or a camera is now checked against the size of the frame buffers before it is copied
  or indexed (`src/RMH_FrameBufferLimits.h`). Previously an oversized or corrupt snapshot PNG, recording AVI, or camera
  video format could write past the end of the global frame buffers.
  - Snapshot PNGs must be 24-bit RGB and fit the buffers; recordings must have frames that fit and a readable first frame.
  - Metadata stored in snapshot and recording files (camera pool, metadata rows, pixel offsets) is checked before use;
    an invalid file is reported as corrupt instead of being loaded.
  - A camera whose video format is larger than the buffers is refused at connect with an error message.
  - The DirectShow layer takes an optional destination size and refuses to copy a larger frame.
- Fixed the centre-pixel index overflowing for 640-pixel-wide sensors (pool 3).
- Saved-session values are range-checked: an out-of-range list index is ignored and the recording frame rate is clamped.
- Verified on hardware with a Thermal Master P2 Pro: camera connect, snapshot, recording, saving and loading a session,
  the user manual button, and rejecting a file that isn't a valid snapshot or recording.

## v3.0.0-community.3 - 2026-09-27

- Windows installer (`OpenRMH-IRCAM-<version>-setup.exe`, Inno Setup) built alongside the portable zip. It installs the
  Microsoft Visual C++ Redistributable (x64) if needed, as the original author's installer did.
- No change to the program's behaviour.

## v3.0.0-community.2 - 2026-09-27

- Source comments translated from Danish to English (about 7,000 comment lines in 52 files). Code is unchanged: for every file
  the source with comments removed is identical to the original import. See `NOTICE.md`.
- New documentation: `docs/DEVELOPER-GUIDE.md` (how a frame flows from camera to screen, how to add a camera model) and
  `CONTRIBUTING.md`. `docs/ARCHITECTURE.md` updated.
- No change to the program's behaviour.

## v3.0.0-community.1 - 2026-09-26

- First public build: IRCAM Thermal Viewer 3.0.0 (September 2026 source release by Rune Mark Hansen), MIT licensed.
- Source-only repository with a scripted dependency fetch (`scripts/fetch-deps.ps1`), a build script, and a GitHub Actions build.
- Removed the unused TurboActivate link dependency; dependency and icon paths made portable.
- Verified with a Thermal Master P2 Pro (list entry "InfiRay Or Thermal Master P2Pro").
