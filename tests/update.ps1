# The same as update.sh, for Windows: updates Bedre from an older Setup.exe to a new one with old copies lying around.
#   tests/update.ps1 <BedreHost.exe> <old Setup.exe> <new Setup.exe>
param($hostExe, $old, $new)
$bad = 0; function ok($good, $what) { if ($good) { "ok    $what" } else { "FAIL  $what"; $script:bad = 1 } }
$sys = "$env:CommonProgramFiles\VST3"; $mine = "$env:LOCALAPPDATA\Programs\Common\VST3"; $song = "$env:TEMP\song.xml"; $presets = "$([Environment]::GetFolderPath('MyDocuments'))\VST3 Presets"; $settings = "$env:APPDATA\Bedre"; $music = "$([Environment]::GetFolderPath('MyMusic'))\Bedre\Sounds"
function all { Get-ChildItem $sys, $mine -Recurse -File -Filter *.vst3 -ErrorAction SilentlyContinue | Where-Object { [Text.Encoding]::Latin1.GetString([IO.File]::ReadAllBytes($_.FullName)).Contains('BdreBed1') } | ForEach-Object FullName }
function setup($f) { (Start-Process $f -ArgumentList '/S' -Wait -PassThru).ExitCode -eq 0 }
ok (setup $old) 'the old version installs'
& $hostExe save "$sys\Bedre.vst3" $song; ok ($LASTEXITCODE -eq 0) 'a song saved with the old version'
New-Item -ItemType Directory -Force "$sys\Dāvis", "$sys\Bedre", $mine, "$presets\Bedre\Bedre\Mine", "$presets\internetadraugi\Bedre", $settings, $music | Out-Null
Copy-Item -Recurse "$sys\Bedre.vst3" "$sys\Dāvis\drums one.vst3"; Copy-Item -Recurse "$sys\Bedre.vst3" "$sys\Bedre\"; Copy-Item -Recurse "$sys\Bedre.vst3" "$mine\"; Copy-Item "$sys\Bedre.vst3\Contents\x86_64-win\Bedre.vst3" "$mine\just the file.vst3"
$b = [IO.File]::ReadAllBytes("$sys\Bedre.vst3\Contents\x86_64-win\Bedre.vst3"); $s = [Text.Encoding]::Latin1.GetString($b).Replace('BdreBed1', 'BdreBedX'); [IO.File]::WriteAllBytes("$mine\Another.vst3", [Text.Encoding]::Latin1.GetBytes($s))
'one' | Set-Content "$presets\Bedre\Bedre\Mine\loud.vstpreset"; 'two' | Set-Content "$presets\Bedre\Bedre\same.vstpreset"; 'newer' | Set-Content "$presets\internetadraugi\Bedre\same.vstpreset"; 'mine' | Set-Content "$settings\keep.txt"; 'mine' | Set-Content "$music\keep.txt"
'<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="marker" val="kept"/></PROPERTIES>' | Set-Content "$settings\Bedre.settings"
'before:'; all
# while a DAW has an old copy open, nothing may be half removed
$lock = [IO.File]::Open("$mine\just the file.vst3", 'Open', 'Read', 'Read'); ok (-not (setup $new)) 'the installer stops while an old copy is in use'; $lock.Close(); ok (Test-Path "$mine\just the file.vst3") 'and leaves that copy whole'
ok (setup $new) 'the new version installs over it'
'after:'; $left = @(all); $left; ok ($left.Count -eq 1 -and $left[0] -eq "$sys\Bedre.vst3\Contents\x86_64-win\Bedre.vst3") 'only the new one is left'
ok (-not (Test-Path "$sys\Dāvis\drums one.vst3") -and -not (Test-Path "$sys\Bedre\Bedre.vst3") -and -not (Test-Path "$mine\Bedre.vst3")) 'no empty folders in their place'
ok (Test-Path "$mine\Another.vst3") 'another plugin is untouched'
$apps = @(Get-ItemProperty HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*, HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\*, HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\* -ErrorAction SilentlyContinue | Where-Object DisplayName -like 'Bedre*'); $apps | Format-List DisplayName, DisplayVersion, Publisher, PSPath
ok ($apps.Count -eq 1 -and $apps[0].Publisher -eq 'internetadraugi' -and $apps[0].PSChildName -eq 'Bedre') 'one entry in the installed apps list'
& $hostExe open "$sys\Bedre.vst3" $song; ok ($LASTEXITCODE -eq 0) 'the old song opens'
& $hostExe names "$sys\Bedre.vst3" internetadraugi; ok ($LASTEXITCODE -eq 0) 'the maker name is right everywhere in the VST3'
ok ((Get-Item "$sys\Bedre.vst3\Contents\x86_64-win\Bedre.vst3").VersionInfo.CompanyName -eq 'internetadraugi') 'and in the file details'
ok (((Get-Content "$presets\internetadraugi\Bedre\Mine\loud.vstpreset", "$presets\internetadraugi\Bedre\same.vstpreset", "$presets\Bedre\Bedre\Mine\loud.vstpreset", "$settings\keep.txt", "$music\keep.txt") -join ' ') -eq 'one newer one mine mine') 'presets, settings and sounds are still there'
ok ((Get-Content -Raw "$settings\Bedre.settings").Contains('kept')) 'the settings file is still in use'
Remove-Item -Recurse "$mine\Another.vst3", "$sys\Dāvis"; exit $bad
