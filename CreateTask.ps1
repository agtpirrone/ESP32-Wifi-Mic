$Accion = New-ScheduledTaskAction -Execute "powershell.exe" -Argument "-NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File C:\Recordings\Escucha.ps1"
$Trigger = New-ScheduledTaskTrigger -AtLogOn
$Config = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit (New-TimeSpan -Days 0)

Register-ScheduledTask -TaskName "ServidorAudioESP32" -Action $Accion -Trigger $Trigger -Settings $Config -RunLevel Highest
Start-ScheduledTask -TaskName "ServidorAudioESP32"
