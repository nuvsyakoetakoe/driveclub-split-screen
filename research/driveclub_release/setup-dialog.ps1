$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
[Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)

$window = New-Object Windows.Forms.Form
$window.Text = 'DRIVECLUB Split Screen 0.2.2 Hotfix'
$window.StartPosition = 'CenterScreen'
$window.AutoScaleMode = 'Font'
$window.Font = New-Object Drawing.Font('Segoe UI', 10)
$window.ClientSize = New-Object Drawing.Size(540, 258)
$window.FormBorderStyle = 'FixedDialog'
$window.MaximizeBox = $false

$info = New-Object Windows.Forms.Label
$language = New-Object Windows.Forms.ComboBox
$language.DropDownStyle = 'DropDownList'
$language.Location = New-Object Drawing.Point(18, 16)
$language.AccessibleName = 'Language / Язык'
[void]$language.Items.AddRange(@('English', 'Русский'))
$window.Controls.Add($language)
$info.Location = New-Object Drawing.Point(18, 64)
$info.Size = New-Object Drawing.Size(502, 116)
$window.Controls.Add($info)

$install = New-Object Windows.Forms.Button
$install.Location = New-Object Drawing.Point(18, 198)
$install.Size = New-Object Drawing.Size(260, 40)
$remove = New-Object Windows.Forms.Button
$remove.Location = New-Object Drawing.Point(292, 198)
$remove.Size = New-Object Drawing.Size(180, 40)
$window.Controls.AddRange(@($install, $remove))
$window.AcceptButton = $install
$language.Add_SelectedIndexChanged({
    if ($language.SelectedIndex -eq 1) {
        $info.Text = 'Закройте игру и лаунчер. Выберите действие и укажите DriveClub.exe. Для Split Screen нужен порт 0.5.1. Обновление с 0.4.2 и 0.5.0 включено в установщик и требует подтверждения.'
        $install.Text = 'Установить'
        $remove.Text = 'Удалить'
    } else {
        $info.Text = 'Close the game and launcher. Choose an action and select DriveClub.exe. Split Screen requires port 0.5.1. The offline update for 0.4.2 and 0.5.0 is included. Setup asks before updating.'
        $install.Text = 'Install'
        $remove.Text = 'Uninstall'
    }
})
$language.SelectedIndex = 0

function Select-Game([string]$action) {
    $picker = New-Object Windows.Forms.OpenFileDialog
    try {
        $ru = $language.SelectedIndex -eq 1
        $picker.Title = if ($ru) { 'Выберите DriveClub.exe' } else { 'Select DriveClub.exe' }
        $picker.Filter = 'DriveClub.exe|DriveClub.exe'
        if ($picker.ShowDialog($window) -eq 'OK') {
            $choice = @{ operation = $action; file = $picker.FileName; language = $(if ($ru) {'ru'} else {'en'}) }
            $versionFile = Join-Path ([IO.Path]::GetDirectoryName($picker.FileName)) 'version.txt'
            if ($action -eq 'install' -and [IO.File]::Exists($versionFile)) {
                $version = [IO.File]::ReadAllText($versionFile).Trim()
                if ($version -in @('0.4.2','0.5.0')) {
                    $choice.approved = $version
                    $install.Tag = $choice
                    $language.Enabled = $false
                    $info.Text = if ($ru) {
                        "DRIVECLUB $version → 0.5.1`r`n`r`nУстановщик сохранит копию заменяемых файлов, обновит порт и установит Split Screen. Настройки и прогресс сохранятся. После удаления мода останется порт 0.5.1."
                    } else {
                        "DRIVECLUB $version → 0.5.1`r`n`r`nSetup will back up replaced files, update the port and install Split Screen. Your settings and progress will be kept. Uninstalling the mod will leave port 0.5.1 installed."
                    }
                    $install.Text = if ($ru) { 'Обновить и установить' } else { 'Update and install' }
                    $remove.Text = if ($ru) { 'Отмена' } else { 'Cancel' }
                    $window.AcceptButton = $remove
                    $window.CancelButton = $remove
                    [void]$remove.Focus()
                    return
                }
            }
            $window.Tag = $choice
            $window.Close()
        }
    } finally {
        $picker.Dispose()
    }
}
$install.Add_Click({
    if ($install.Tag) { $window.Tag = $install.Tag; $window.Close() }
    else { Select-Game 'install' }
})
$remove.Add_Click({
    if ($install.Tag) { $window.Close() }
    else { Select-Game 'remove' }
})
[void]$window.ShowDialog()
if ($window.Tag) {
    [Console]::WriteLine(($window.Tag | ConvertTo-Json -Compress))
    [Console]::Out.Flush()
    $window.ControlBox = $false
    $window.Controls.Clear()
    $info.Location = New-Object Drawing.Point(18, 40)
    $info.Text = if ($window.Tag.language -eq 'ru') { 'Подождите, идёт проверка и применение изменений…' } else { 'Please wait while Setup checks and applies changes…' }
    $progress = New-Object Windows.Forms.ProgressBar
    $progress.Style = 'Marquee'
    $progress.Location = New-Object Drawing.Point(18, 105)
    $progress.Size = New-Object Drawing.Size(500, 20)
    $window.Controls.AddRange(@($progress, $info))
    $window.ClientSize = New-Object Drawing.Size(540, 160)
    $window.Show()
    $done = [Console]::OpenStandardInput().ReadAsync([byte[]]::new(1),0,1)
    while (!$done.IsCompleted) {
        [Windows.Forms.Application]::DoEvents()
        Start-Sleep -Milliseconds 80
    }
}
$window.Dispose()
