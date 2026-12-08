# PostToolUse hook: regenerates the Visual Studio project files after Claude adds a source file,
# edits a Build.cs or .uplugin, or moves, renames or deletes source files from the shell.
# Edits to files the project files already list are skipped, so most edits cost nothing.
# Output goes to Saved\Logs\GenerateProjectFiles.log; on failure Claude sees the last lines.
# Requires the UE_ROOT environment variable: the UE 5.8 folder that contains Engine.

$EngineDir = $env:UE_ROOT
$ProjectDir = $env:CLAUDE_PROJECT_DIR
$Project = Join-Path $ProjectDir 'EcoSimHost.uproject'
$ProjectFile = Join-Path $ProjectDir 'Intermediate\ProjectFiles\EcoSimHost.vcxproj'
$LogFile = Join-Path $ProjectDir 'Saved\Logs\GenerateProjectFiles.log'
$SourcePattern = '\.(h|cpp|inl|Build\.cs|uplugin)\b'

$HookInput = [Console]::In.ReadToEnd() | ConvertFrom-Json
$ToolName = [string]$HookInput.tool_name
$Reason = $null

if ($ToolName -in @('Write', 'Edit', 'MultiEdit')) {
	$FilePath = [System.IO.Path]::GetFullPath([string]$HookInput.tool_input.file_path)
	$FileName = Split-Path $FilePath -Leaf
	$ProjectRoot = [System.IO.Path]::GetFullPath($ProjectDir).TrimEnd('\') + '\'
	$InProject = $FilePath.StartsWith($ProjectRoot, [System.StringComparison]::OrdinalIgnoreCase)

	if ($InProject -and $FileName -match '\.(Build\.cs|uplugin)$') {
		$Reason = "$FileName was edited"
	}
	elseif ($InProject -and $FileName -match '\.(h|cpp|inl)$') {
		# The project file lists each source as Include="..\..\<path relative to the project>".
		$Entry = 'Include="..\..\' + $FilePath.Substring($ProjectRoot.Length) + '"'
		$Listed = (Test-Path $ProjectFile) -and (Select-String -Path $ProjectFile -SimpleMatch -Quiet -Pattern $Entry)
		if (-not $Listed) {
			$Reason = "$FileName is new to the project files"
		}
	}
}
elseif ($ToolName -in @('Bash', 'PowerShell')) {
	$Command = [string]$HookInput.tool_input.command
	if ($Command -match '\b(git\s+(mv|rm)|mv|rm|Move-Item|Remove-Item|Rename-Item)\b' -and $Command -match $SourcePattern) {
		$Reason = 'a shell command moved, renamed or deleted source files'
	}
}

if (-not $Reason) {
	exit 0
}

if (-not $EngineDir -or -not (Test-Path (Join-Path $EngineDir 'Engine\Build\BatchFiles\Build.bat'))) {
	[Console]::Error.WriteLine("Project files not regenerated after ${Reason}: UE_ROOT is not set or does not point to a UE 5.8 folder that contains Engine (UE_ROOT='$EngineDir').")
	exit 2
}

New-Item -ItemType Directory -Force -Path (Split-Path $LogFile) | Out-Null
& "$EngineDir\Engine\Build\BatchFiles\Build.bat" -projectfiles "-project=$Project" -game -engine *> $LogFile
$ExitCode = $LASTEXITCODE

if ($ExitCode -ne 0) {
	[Console]::Error.WriteLine("Project file regeneration failed (exit code $ExitCode) after $Reason. Full log: $LogFile")
	Get-Content $LogFile -Tail 20 | ForEach-Object { [Console]::Error.WriteLine($_) }
	exit 2
}

$Context = "The hook regenerated the project files because $Reason. Visual Studio may ask Enrique to reload the solution."
@{ hookSpecificOutput = @{ hookEventName = 'PostToolUse'; additionalContext = $Context } } | ConvertTo-Json -Compress
exit 0
