# Acerta a hora do toy pela hora deste computador. Use o acertar-hora.bat (dois cliques).
# Precisa do toy ligado no USB e do monitor serial do VS Code fechado.
$ErrorActionPreference = 'Stop'

$portas = @(Get-CimInstance Win32_PnPEntity |
    Where-Object { $_.DeviceID -match 'VID_303A&PID_1001' -and $_.Name -match '\((COM\d+)\)' } |
    ForEach-Object { if ($_.Name -match '\((COM\d+)\)') { $Matches[1] } })
if ($portas.Count -eq 0) {
    Write-Host 'Nao achei o toy. Confira o cabo USB e se ele esta ligado.'
    exit 1
}

$p = New-Object System.IO.Ports.SerialPort $portas[0], 115200
$p.DtrEnable = $false   # assim o toy nao reinicia
$p.RtsEnable = $false
$p.WriteTimeout = 2000
try { $p.Open() } catch {
    Write-Host "A porta $($portas[0]) esta ocupada. Feche o monitor serial do VS Code e tente de novo."
    exit 1
}
try {
    $agora = [DateTimeOffset]::Now
    Start-Sleep -Milliseconds (1000 - $agora.Millisecond)   # manda na virada do segundo
    $agora = [DateTimeOffset]::Now
    $p.Write("hora $($agora.ToUnixTimeSeconds()) $([int]$agora.Offset.TotalMinutes)`n")
    $texto = ''
    $fim = (Get-Date).AddSeconds(3)
    while ((Get-Date) -lt $fim -and $texto -notmatch 'hora: (\d\d/\d\d/\d{4} \d\d:\d\d:\d\d)') {
        Start-Sleep -Milliseconds 100
        $texto += $p.ReadExisting()
    }
} catch {
    Write-Host 'O toy nao respondeu. Tire e coloque o cabo USB e tente de novo.'
    exit 1
} finally { $p.Close() }

if ($texto -match 'hora: (\d\d/\d\d/\d{4} \d\d:\d\d:\d\d)') {
    Write-Host "Pronto! O toy marca $($Matches[1])."
} else {
    Write-Host 'O toy nao confirmou a hora. Tente de novo.'
    exit 1
}
