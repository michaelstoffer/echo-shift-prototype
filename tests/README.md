# Tests

Unreal automation tests live inside the game module at `Source/EchoShift/Tests`. This folder holds test notes, manual test plans, and any external scripts.

## In the editor

Open **Tools > Session Frontend > Automation**, filter for `EchoShift`, and run the selected tests.

## From the command line

Build `Development Editor` first, then run this in PowerShell from the repo root. Change the engine path if yours differs.

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\EchoShift.uproject" -ExecCmds="Automation RunTests EchoShift" -TestExit="Automation Test Queue Empty" -unattended -nopause -nosplash -nullrhi -log
```

A pass shows `Test Completed. Result={Success}` in the log for each test.
