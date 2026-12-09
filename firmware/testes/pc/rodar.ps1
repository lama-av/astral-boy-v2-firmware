# Compila e roda o teste do desenhador no PC (Windows, com o Visual Studio C++ instalado).
# Uso: na pasta firmware\testes\pc, rode   powershell -ExecutionPolicy Bypass -File rodar.ps1
# Termina com "RESULTADO: PASSOU" ou "RESULTADO: FALHOU". As imagens ficam em saida\.
$ErrorActionPreference = 'Stop'
$aqui = $PSScriptRoot
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Não achei o Visual Studio com C++ (componente "Desenvolvimento para desktop com C++").' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
New-Item -ItemType Directory -Force (Join-Path $aqui 'saida') | Out-Null
$fw = Resolve-Path (Join-Path $aqui '..\..')
$cmd = "`"$vcvars`" >nul && cl /nologo /std:c++17 /O2 /EHsc /utf-8 /W4 /D_CRT_SECURE_NO_WARNINGS " +
       "/I`"$fw\nebulosa`" /I`"$fw\main`" /I`"$aqui`" " +
       "`"$aqui\teste_desenho.cpp`" `"$fw\nebulosa\desenho.cpp`" " +
       "/Fo`"$aqui\saida\\`" /Fe`"$aqui\saida\teste_desenho.exe`""
cmd /c $cmd
if ($LASTEXITCODE -ne 0) { throw 'A compilação falhou.' }
& "$aqui\saida\teste_desenho.exe" $aqui
exit $LASTEXITCODE
