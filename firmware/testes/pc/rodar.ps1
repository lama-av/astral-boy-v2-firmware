# Compila e roda os testes no PC (Windows, com o Visual Studio C++ instalado):
#   teste_desenho   o desenhador (etapa 2)
#   teste_bichinho  o rosto e o animador (etapa 3)
#   teste_comportamento  as reações a toque, BOOT e eventos (etapa 4)
#   teste_ouvidos   os ouvidos, os sons (grava saida\som_*.wav) e a dança (etapa 5)
#   teste_sorteio   o sorteio: 1.000 DNAs iguais ao editor (teste dourado, etapa 6)
#   teste_movimento os gestos do acelerometro e a calibracao dos eixos (etapa 7)
#   teste_contratos codigo do nativo (C1) e registro de 32 bytes (C7), com contracts\vetores
#   teste_colecao a colecao (Constelacao) com queda de energia em cada gravacao
#   teste_telas   a navegacao e o desenho das telas Constelacao e Eu (grava saida\telas.png)
#   teste_encontros o cartao estelar, os reencontros e o laco
#   teste_brincadeira dois toys combinando a brincadeira (grava saida\brincadeira.png)
#   teste_jornada as metas e o mapa da jornada, os cristais e o contador de passos
#   teste_hora    a idade em tempo real, o relogio que perde a hora e a bateria
# Uso: na pasta firmware\testes\pc, rode   powershell -ExecutionPolicy Bypass -File rodar.ps1
# Termina com "RESULTADO GERAL: PASSOU" ou "RESULTADO GERAL: FALHOU". As imagens ficam em saida\.
$ErrorActionPreference = 'Stop'
$aqui = $PSScriptRoot
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Não achei o Visual Studio com C++ (componente "Desenvolvimento para desktop com C++").' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
New-Item -ItemType Directory -Force (Join-Path $aqui 'saida') | Out-Null
$fw = Resolve-Path (Join-Path $aqui '..\..')
$neb = "`"$fw\nebulosa\desenho.cpp`" `"$fw\nebulosa\fisica.cpp`" `"$fw\nebulosa\rosto.cpp`" `"$fw\nebulosa\animador.cpp`" `"$fw\nebulosa\sorteio.cpp`" `"$fw\comportamento\comportamento.cpp`" `"$fw\ouvidos\ouvidos.cpp`" `"$fw\sons\sons.cpp`" `"$fw\movimento\movimento.cpp`" `"$fw\contratos\contratos.cpp`" `"$fw\colecao\colecao.cpp`" `"$fw\encontros\encontros.cpp`" `"$fw\encontros\brincadeira.cpp`" `"$fw\jornada\jornada.cpp`" `"$fw\jornada\passos.cpp`" `"$fw\jornada\cristais.cpp`" `"$fw\telas\cristal.cpp`" `"$fw\telas\bolha.cpp`" `"$fw\telas\papel.cpp`" `"$fw\telas\mapa.cpp`" `"$fw\telas\navegador.cpp`" `"$fw\telas\telas.cpp`" `"$fw\telas\festa.cpp`""
$falhou = $false
foreach ($t in 'teste_desenho', 'teste_bichinho', 'teste_comportamento', 'teste_ouvidos', 'teste_sorteio', 'teste_movimento', 'teste_contratos', 'teste_colecao', 'teste_telas', 'teste_hora', 'teste_encontros', 'teste_brincadeira', 'teste_jornada') {
    $obj = Join-Path $aqui "saida\obj_$t"
    New-Item -ItemType Directory -Force $obj | Out-Null
    $cmd = "`"$vcvars`" >nul && cl /nologo /std:c++17 /O2 /EHsc /utf-8 /W4 /D_CRT_SECURE_NO_WARNINGS " +
           "/I`"$fw\nebulosa`" /I`"$fw\comportamento`" /I`"$fw\ouvidos`" /I`"$fw\sons`" /I`"$fw\movimento`" /I`"$fw\contratos`" /I`"$fw\colecao`" /I`"$fw\encontros`" /I`"$fw\jornada`" /I`"$fw\telas`" /I`"$fw\main`" /I`"$aqui`" " +
           "`"$aqui\$t.cpp`" $neb " +
           "/Fo`"$obj\\`" /Fe`"$aqui\saida\$t.exe`""
    cmd /c $cmd
    if ($LASTEXITCODE -ne 0) { throw "A compilação de $t falhou." }
    Write-Host "===== $t ====="
    & "$aqui\saida\$t.exe" $aqui
    if ($LASTEXITCODE -ne 0) { $falhou = $true }
}
if ($falhou) { Write-Host 'RESULTADO GERAL: FALHOU'; exit 1 }
Write-Host 'RESULTADO GERAL: PASSOU'
exit 0
