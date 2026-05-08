$env:TEMP = $env:USERPROFILE + "\AppData\Local\Temp"
$env:TMP = $env:USERPROFILE + "\AppData\Local\Temp"
$env:PATH = "D:\mingw64\bin;" + $env:PATH
Set-Location "D:\001_AI Code workshop\001_Three mode handheld measuring instrument\01_Programme\Pi Pico_omron_c++\build"
ninja
