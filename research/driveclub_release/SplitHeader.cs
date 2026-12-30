// SPDX-License-Identifier: GPL-2.0-only
using System.IO;
using System.Text.RegularExpressions;

namespace DriveClub.Launcher;

public partial class MainWindow
{
    // Keep the installed port version and the updater's version checks separate.
    private static readonly string SplitHeaderSuffix = ReadSplitHeader();

    private static string ReadSplitHeader()
    {
        if (Environment.GetEnvironmentVariable("DC_SPLIT_CAMERA") != "1")
            return "";
        var marker = Path.Combine(AppContext.BaseDirectory, "mods", "split-screen", "version.txt");
        const string label = "  +  SPLIT SCREEN MOD";
        try
        {
            if (new FileInfo(marker).Length <= 64)
            {
                var version = File.ReadAllText(marker).Trim();
                if (Regex.IsMatch(version, @"\A[0-9]+\.[0-9]+\.[0-9]+(?:-[A-Za-z0-9.-]+)?\z"))
                    return label + " " + version.Replace("-hotfix", " HOTFIX");
            }
        }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
        return label;
    }
}
