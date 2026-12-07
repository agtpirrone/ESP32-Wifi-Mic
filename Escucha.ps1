$CarpetaSalida = "C:\Recordings"
$Puerto = 5000
Set-Location $CarpetaSalida

while ($true) {
    # 1. Abre un socket UDP liviano solo para esperar el primer paquete del ESP32
    $udp = New-Object System.Net.Sockets.UdpClient($Puerto)
    $endpoint = New-Object System.Net.IPEndPoint([System.Net.IPAddress]::Any, 0)
    
    # Se queda pausado aquí sin gastar CPU ni crear archivos hasta que llegue audio
    $null = $udp.Receive([ref]$endpoint)
    
    # Apenas detecta señal, libera el puerto para que lo tome ffmpeg
    $udp.Close()

    # 2. Inicia ffmpeg para grabar en segmentos de 60s hasta que se corte el audio por 3s
    ffmpeg -hide_banner -loglevel error `
        -f s32le -ar 44100 -ac 1 `
        -i "udp://0.0.0.0:${Puerto}?timeout=3000000&fifo_size=1000000&overrun_nonfatal=1" `
        -af "dynaudnorm=f=150:g=15" `
        -c:a libmp3lame -b:a 320k `
        -f segment -segment_time 600 -reset_timestamps 1 -strftime 1 `
        "mic_%Y-%m-%d_%H-%M-%S.mp3"

    # 3. Limpieza: si el último segmento al apagar el ESP32 quedó vacío (< 5 KB), lo borra
    Get-ChildItem -Path $CarpetaSalida -Filter "mic_*.mp3" | Where-Object { $_.Length -lt 5120 } | Remove-Item -Force

    Start-Sleep -Milliseconds 300
}
