"""Build the separate Windows UI from the port sources shipped with this mod."""
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile


def build_ui(archive, stage):
    with TemporaryDirectory(dir=stage.parent) as tmp:
        work = Path(tmp)
        prefix = 'driveclub-recomp-0.5.1/launcher/'
        with ZipFile(archive) as source:
            if source.comment != b'05956cca6ca1df887628b6bec75b942277236f25':
                raise ValueError('Expected the upstream v0.5.1 source ZIP')
            for name in source.namelist():
                if name.startswith(prefix + 'wpf/') or name == prefix + 'setup/Install-Launcher.ps1':
                    source.extract(name, work)
        ui = work / prefix / 'wpf'
        shutil.copyfile(Path(__file__).with_name('SplitHeader.cs'), ui / 'SplitHeader.cs')
        window = ui / 'MainWindow.xaml.cs'
        source = window.read_text(encoding='utf-8')
        line = next(s for s in source.splitlines() if s.strip().startswith('HeaderText.Text = '))
        if not line.endswith(' + incoming.InstalledVersion;') or source.count(line) != 1:
            raise ValueError('Unexpected launcher version label')
        window.write_text(source.replace(line, line + '\n        HeaderText.Text += SplitHeaderSuffix;'),
                          encoding='utf-8')
        output = work / 'built'
        subprocess.run(['dotnet', 'build', 'DriveClub.Launcher.csproj', '-c', 'Release',
                        '-p:AssemblyName=DriveClub.SplitLauncher', '-p:RootNamespace=DriveClub.Launcher',
                        '-p:NuGetAudit=false', '--source', str(ui), '-o', str(output)],
                       cwd=ui, check=True)
        for ext in ('.exe', '.dll', '.deps.json', '.runtimeconfig.json'):
            name = 'DriveClub.SplitLauncher' + ext
            shutil.copyfile(output / name, stage / name)
