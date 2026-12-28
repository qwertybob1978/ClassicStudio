using System.Diagnostics;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Toolchains;
using Xunit;

namespace ClassicMacIde.Core.Tests.Dos;

/// <summary>
/// The Amiga builds are bash command lines. File and folder names with quotes, spaces or shell characters must reach
/// the tools as names: an apostrophe once ended the quoted word, and what followed ran as a command.
/// </summary>
public sealed class WslQuotingTests : IDisposable
{
    private readonly string _root = Path.Combine(Path.GetTempPath(), "wq-" + Guid.NewGuid().ToString("N"), "games & more");

    public WslQuotingTests() => Directory.CreateDirectory(_root);

    public void Dispose()
    {
        try
        {
            Directory.Delete(Path.GetDirectoryName(_root)!, recursive: true);
        }
        catch (IOException)
        {
            // WSL can hold its working folder for a moment after the command; the folder is in the temporary folder.
        }
    }

    private const string Hostile = "a';touch INJECTED;'.c";

    /// <summary>Runs a build command with a compiler folder that does not exist: every path is expanded, nothing is built.</summary>
    private void RunsNothingFromANameInside(ToolCommand command)
    {
        var info = new ProcessStartInfo(command.FileName)
        {
            UseShellExecute = false,
            CreateNoWindow = true,
            WorkingDirectory = _root,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
        };
        foreach (var argument in command.Arguments)
        {
            info.ArgumentList.Add(argument);
        }

        try
        {
            using var process = Process.Start(info)!;
            process.BeginOutputReadLine();
            process.BeginErrorReadLine();
            Assert.True(process.WaitForExit(120_000), "WSL did not answer");
        }
        catch (System.ComponentModel.Win32Exception)
        {
            return; // no WSL on this machine
        }

        Assert.Empty(Directory.EnumerateFiles(Path.GetDirectoryName(_root)!, "INJECTED*", SearchOption.AllDirectories));
    }

    [Theory]
    [InlineData(Hostile)]
    [InlineData("b';touch INJECTED;'.cpp")]
    public void AmigaBuildTakesNamesAsData(string name)
    {
        var source = Path.Combine(_root, name);
        File.WriteAllText(source, "int main(void){return 0;}\n");

        RunsNothingFromANameInside(new AmigaGccToolchain("/no/compiler/here")
            .CreateBuild([source], Path.Combine(_root, "build", "out';touch INJECTED;'"), _root));
    }

    [Fact]
    public void AmigaLvglAndPanelsBuildsTakeFolderNamesAsData()
    {
        var hostile = Path.Combine(_root, "c';touch INJECTED;echo '");
        Directory.CreateDirectory(Path.Combine(hostile, "src"));
        var compiler = new AmigaGccToolchain("/no/compiler/here");

        RunsNothingFromANameInside(compiler.CreateLvglBuild(hostile, hostile, Path.Combine(hostile, "out")));
        RunsNothingFromANameInside(AmigaPanelsPlatform.CreateBuild(compiler, hostile, Path.Combine(hostile, "build"), hostile));
    }

    [Fact]
    public void AFolderWithAnApostropheGivesAValidCommandLine()
    {
        var folder = Path.Combine(_root, "Tom's Games");
        Directory.CreateDirectory(folder);
        var command = new AmigaGccToolchain("/no/compiler/here")
            .CreateBuild([Path.Combine(folder, "main.c")], Path.Combine(folder, "out"), folder);

        // bash -n reads the command line without running it.
        var info = new ProcessStartInfo(command.FileName) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardError = true };
        foreach (var argument in new[] { "-e", "bash", "-n", "-c", command.Arguments[^1] })
        {
            info.ArgumentList.Add(argument);
        }

        try
        {
            using var process = Process.Start(info)!;
            var error = process.StandardError.ReadToEnd();
            Assert.True(process.WaitForExit(120_000), "WSL did not answer");
            Assert.True(process.ExitCode == 0, error);
        }
        catch (System.ComponentModel.Win32Exception)
        {
            // no WSL on this machine
        }
    }
}
