# build.ps1 : builds the three binaries of WoS City into .\out
#   .\build.ps1 -Compiler C:\llvm-mingw-20261215-ucrt-x86_64
# Before the first build: python tools\get_parts.py WoS-City-1.1.zip
param([Parameter(Mandatory = $true)][string]$Compiler)
$ErrorActionPreference = 'Stop'
$cc = Join-Path $Compiler 'bin\i686-w64-mingw32-clang++.exe'
if (!(Test-Path $cc)) { throw "No compiler: $cc" }
if (!(Test-Path "$PSScriptRoot\src\hudart\skin.raw")) { throw 'Run tools\get_parts.py first' }
$out = "$PSScriptRoot\out"; New-Item -ItemType Directory -Force $out | Out-Null
$im = 'imgui-1.91.9b'   # relative on purpose: the paths of the sources end up inside the DLL

# wos9.dll, the mod itself. It is linked under its working name, so that the result can be compared byte by byte with the release
Push-Location "$PSScriptRoot\src"
try {
  $obj = @()
  foreach ($s in 'imgui', 'imgui_draw', 'imgui_tables', 'imgui_widgets', 'backends/imgui_impl_dx9') {
    $o = "$out\" + (Split-Path $s -Leaf) + '.o'; $obj += $o
    & $cc -w -O2 "-I$im" -c "$im/$s.cpp" -o $o; if ($LASTEXITCODE) { throw $s }
  }
  & $cc -w -O2 -static -shared "-I$im" -DPLAY_REAL play.cpp exports.def $obj -ld3d9 -lwinmm -lgdi32 -ldwmapi -lsetupapi -lhid '-Wl,--kill-at' -o "$out\play-sm3city.dll"
  if ($LASTEXITCODE) { throw 'wos9.dll' }
  Move-Item -Force "$out\play-sm3city.dll" "$out\wos9.dll"
} finally { Pop-Location }

# webmenu.dll, shows the menu pages through the WebView2 engine of Windows. webtitle.dll is a copy of it
& $cc -w -O2 -static -shared "$PSScriptRoot\webmenu\webmenu.cpp" -o "$out\webmenu.dll" -lole32 -luuid -lshlwapi -luser32 -lgdi32 '-Wl,--kill-at'
if ($LASTEXITCODE) { throw 'webmenu.dll' }

# the launcher, with the C# compiler that is part of Windows (.NET Framework 4)
$net = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"; $w = "$net\WPF"
Push-Location "$PSScriptRoot\launcher"
try {
  & "$net\csc.exe" /nologo /codepage:65001 /optimize+ /target:winexe "/out:$out\Web of Shadows.exe" /win32icon:app.ico /res:ui.xaml,ui.xaml /res:black.png,black.png /res:red.png,red.png /res:app.ico,app.ico /res:en.txt,en.txt /res:exe.patch,exe.patch "/r:$w\PresentationFramework.dll" "/r:$w\PresentationCore.dll" "/r:$w\WindowsBase.dll" "/r:$w\UIAutomationTypes.dll" /r:System.Xaml.dll /r:System.Xml.dll /r:System.Web.Extensions.dll /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll Launcher.cs Fx.cs Setup.cs UpdateEngine.cs
  if ($LASTEXITCODE) { throw 'launcher' }
} finally { Pop-Location }
Remove-Item "$out\*.o"
Get-ChildItem $out | Select-Object Name, Length
