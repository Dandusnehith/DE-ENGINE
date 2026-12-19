param([string]$Setup="$PSScriptRoot\..\DOT_ENGINE_RELEASE\Installer\DOT ENGINE Setup.exe")
$ErrorActionPreference="Stop"
$base="$env:TEMP\opencode\DE install $([guid]::NewGuid().ToString('N').Substring(0,8))"
$install="$base\Program Files\DOT ENGINE"
$menu="$env:APPDATA\Microsoft\Windows\Start Menu\Programs\DOT ENGINE"
$classes='HKCU:\Software\Classes'
$id='{2E50F72A-905C-459E-8170-7F2D596AC460}_is1'
if((Test-Path "$classes\.dotproj") -or (Test-Path "$classes\DOTENGINE.Project.1") -or (Test-Path $menu) -or (Test-Path "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$id")){throw "Run on a test profile with no previous DOT installation."}
New-Item -ItemType Directory $base | Out-Null
Write-Output "QA directory: $base"
function Check([bool]$ok,[string]$message){
    if(!$ok){throw $message}
    Write-Output "PASS $message"
}
function Install([string]$phase){
    $proc=Start-Process (Resolve-Path $Setup).Path -ArgumentList "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /TASKS=associate /DIR=`"$install`" /LOG=`"$base\$phase.log`"" -Wait -PassThru
    Check ($proc.ExitCode -eq 0 -and (Test-Path "$install\DOT ENGINE HUB.exe")) "Setup $phase"
}
Install 'install'
$ws=New-Object -ComObject WScript.Shell
foreach($name in @("DOT ENGINE HUB","DOT ENGINE EDITOR")){
    $shortcut=$ws.CreateShortcut("$menu\$name.lnk")
    Check ($shortcut.TargetPath -eq "$install\$name.exe") "Start Menu $name"
}
Check ((Get-Item "$classes\.dotproj").GetValue('') -eq 'DOTENGINE.Project.1') 'dotproj association'
Check ((Get-Item "$classes\DOTENGINE.Project.1\shell\open\command").GetValue('') -eq "`"$install\DOT ENGINE EDITOR.exe`" `"%1`"") 'Quoted shell command'
Move-Item "$install\Player\Player.exe" "$base\original-player.exe"
Install 'repair'
Check ((Get-FileHash "$install\Player\Player.exe").Hash -eq (Get-FileHash "$base\original-player.exe").Hash) 'Rerun restores missing player'
$env:QT_ACCESSIBILITY="1"
$env:DE_TEST_PROFILE="$base\Settings"
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
$scope=[System.Windows.Automation.TreeScope]::Descendants
$all=[System.Windows.Automation.Condition]::TrueCondition
function Window($proc){
    $null=$proc.WaitForInputIdle(8000)
    $end=[DateTime]::Now.AddSeconds(10)
    do{
        $proc.Refresh()
        if($proc.MainWindowHandle -ne 0){return [System.Windows.Automation.AutomationElement]::FromHandle($proc.MainWindowHandle)}
        Start-Sleep -Milliseconds 120
    }while([DateTime]::Now -lt $end)
    throw "No window for $proc"
}
function Click($el){
    $el.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern).Invoke()
}
function Change($el,[string]$text){
    $el.GetCurrentPattern([System.Windows.Automation.ValuePattern]::Pattern).SetValue($text)
}
function Button($root,[string]$title){
    $condition=New-Object System.Windows.Automation.PropertyCondition([System.Windows.Automation.AutomationElement]::NameProperty,$title)
    $el=$root.FindFirst($scope,$condition)
    if(!$el){throw "Missing $title. Available: $($root.FindAll($scope,$all) | ForEach-Object {$_.Current.Name})"}
    return $el
}
$hub=Start-Process "$install\DOT ENGINE HUB.exe" -PassThru
try{
    $root=Window $hub
    Check ($root.Current.Name -eq 'DOT ENGINE HUB') 'Hub launches'
    Click (Button $root 'New project')
    Start-Sleep -Milliseconds 700
    $dialog=$root.FindAll($scope,$all) | Where-Object {$_.Current.ControlType.ProgrammaticName -eq 'ControlType.Window' -and $_.Current.Name -eq 'New project'} | Select-Object -First 1
    if(!$dialog){$dialog=$root}
    $edits=@($dialog.FindAll($scope,$all) | Where-Object {$_.Current.ControlType.ProgrammaticName -eq 'ControlType.Edit' -and !$_.Current.IsOffscreen})
    Check ($edits.Count -ge 2) 'Project creation dialog'
    Change $edits[-2] 'QA Platformer'
    Change $edits[-1] "$base\Our Projects"
    Click (Button $dialog 'Create and open')
    $end=[DateTime]::Now.AddSeconds(12)
    do{
        $app=Get-Process 'DOT ENGINE EDITOR' -ErrorAction SilentlyContinue | Where-Object {$_.Path -eq "$install\DOT ENGINE EDITOR.exe"} | Select-Object -First 1
        if($app){break}
        Start-Sleep -Milliseconds 150
    }while([DateTime]::Now -lt $end)
    Check ($null -ne $app) 'Hub launches installed Editor'
    $view=Window $app
    Check ($view.Current.Name -like 'QA Platformer*DOT ENGINE EDITOR') 'Project opened in correct window'
    $manifest="$base\Our Projects\QA Platformer\QA Platformer.dotproj"
    Check (Test-Path $manifest) 'Source created outside program directory'
    $null=$app.CloseMainWindow()
    Check ($app.WaitForExit(5000)) 'Close editor'
    $app=Start-Process "$install\DOT ENGINE EDITOR.exe" -ArgumentList "`"$manifest`"" -PassThru
    $view=Window $app
    Check ($view.Current.Name -like 'QA Platformer*DOT ENGINE EDITOR') 'Reopen saved project directly'
}finally{
    foreach($proc in @($app,$hub)){
        if($proc -and !$proc.HasExited){
            $null=$proc.CloseMainWindow()
            if(!$proc.WaitForExit(4000)){Stop-Process -Id $proc.Id}
        }
    }
    $uninstall=Start-Process "$install\unins000.exe" -ArgumentList "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /LOG=`"$base\uninstall.log`"" -Wait -PassThru
    Check (!(Test-Path "$install\DOT ENGINE EDITOR.exe") -and !(Test-Path "$menu\DOT ENGINE HUB.lnk")) 'Uninstall binaries and shortcuts'
    if($manifest){Check (Test-Path $manifest) 'Project preserved'}
}
