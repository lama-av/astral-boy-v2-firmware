# Manda comandos para o toy. Use o comandos.bat (dois cliques).
# Precisa do toy ligado no USB e do monitor serial do VS Code fechado.
# Com um comando na linha (comandos.bat bateria), manda so ele e sai.
$ErrorActionPreference = 'Stop'

function Find-Toy {
    $achados = @(Get-CimInstance Win32_PnPEntity |
        Where-Object { $_.DeviceID -match 'VID_303A&PID_1001' -and $_.Name -match '\((COM\d+)\)' } |
        ForEach-Object { if ($_.Name -match '\((COM\d+)\)') { $Matches[1] } })
    if ($achados.Count) { $achados[0] }
}

function Send-Toy($comando) {
    $porta = Find-Toy
    if (-not $porta) {
        Write-Host 'Nao achei o toy. Ele pode estar dormindo (toque na tela) ou sem cabo.' -ForegroundColor Yellow
        return
    }
    # Abre so para este comando: assim o toy pode dormir e acordar sem travar esta janela.
    $p = New-Object System.IO.Ports.SerialPort $porta, 115200
    $p.DtrEnable = $false   # assim o toy nao reinicia
    $p.RtsEnable = $false
    $p.WriteTimeout = 2000
    try { $p.Open() } catch {
        Write-Host "A porta $porta esta ocupada. Feche o monitor serial do VS Code e tente de novo." -ForegroundColor Yellow
        return
    }
    $texto = ''
    try {
        $p.DiscardInBuffer()
        $p.Write("$comando`n")
        $fim = (Get-Date).AddSeconds(1.5)
        while ((Get-Date) -lt $fim) {
            Start-Sleep -Milliseconds 100
            $texto += $p.ReadExisting()
        }
    } catch {
        if (-not $texto) { $texto = 'O toy desligou a conexao (normal se ele foi dormir).' }
    } finally { try { $p.Close() } catch {} }
    $chegou = $false
    foreach ($linha in $texto -split "`r?`n") {
        if ($linha -match '> ') { $chegou = $true }
        if ($linha -match 'quadros por segundo|^\s*$|> ') { continue }
        Write-Host ('  ' + ($linha -replace '\x1b\[[0-9;]*m', '' -replace '^[IWE] \(\d+\) \w+: ', ''))
    }
    if ($chegou) { Write-Host '  (o toy recebeu)' -ForegroundColor Green }
}

if ($args.Count) { Send-Toy ($args -join ' '); exit }
Write-Host 'Escreva um comando e aperte Enter. Exemplos: cochilo 10 | bateria | hora | idade'
Write-Host 'A lista completa, explicada, esta no comandos.txt, nesta mesma pasta.'
Write-Host 'Para sair, feche a janela ou escreva sair.'
while ($true) {
    $c = (Read-Host "`ntoy").Trim()
    if ($c -eq 'sair') { break }
    if ($c) { Send-Toy $c }
}
