using System.Diagnostics;
using System.Net;
using System.Net.Sockets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Tests.Basic;

namespace ClassicMacIde.Core.Tests.Link;

/// <summary>
/// A null-modem cable between two emulators: two TCP ports on 127.0.0.1 whose bytes are passed on to each other. Each
/// end either waits for its emulator to connect, or (WinUAE, which listens itself) connects to the emulator's port.
/// </summary>
internal sealed class NullModemRelay : IDisposable
{
    private readonly TcpListener?[] _listeners = new TcpListener?[2];
    private readonly int[] _ports = new int[2];
    private readonly Task<TcpClient>[] _clients;
    private readonly CancellationTokenSource _stop = new();

    /// <param name="emulatorsListen">True when both emulators open the port themselves and the relay connects.</param>
    public NullModemRelay(bool emulatorsListen = false, bool? secondListens = null)
    {
        _clients = new Task<TcpClient>[2];
        for (var end = 0; end < 2; end++)
        {
            var listener = new TcpListener(IPAddress.Loopback, 0);
            listener.Start();
            _ports[end] = ((IPEndPoint)listener.LocalEndpoint).Port;
            if (end == 0 ? emulatorsListen : secondListens ?? emulatorsListen)
            {
                listener.Stop();
                _clients[end] = ConnectAsync(_ports[end]);
            }
            else
            {
                _listeners[end] = listener;
                _clients[end] = listener.AcceptTcpClientAsync(_stop.Token).AsTask();
            }
        }

        _ = PumpAsync(0, 1);
        _ = PumpAsync(1, 0);
    }

    private async Task<TcpClient> ConnectAsync(int port)
    {
        while (true)
        {
            var client = new TcpClient();
            try
            {
                await client.ConnectAsync(IPAddress.Loopback, port, _stop.Token);
                return client;
            }
            catch (SocketException)
            {
                client.Dispose();
                await Task.Delay(500, _stop.Token);
            }
        }
    }

    public int[] Bytes { get; } = new int[2];

    public int Port(int end) => _ports[end];

    private async Task PumpAsync(int from, int to)
    {
        try
        {
            var source = (await _clients[from]).GetStream();
            var target = (await _clients[to]).GetStream();
            var buffer = new byte[256];
            int count;
            while ((count = await source.ReadAsync(buffer, _stop.Token)) > 0)
            {
                Interlocked.Add(ref Bytes[from], count);
                await target.WriteAsync(buffer.AsMemory(0, count), _stop.Token);
            }
        }
        catch (Exception error) when (error is IOException or OperationCanceledException or SocketException or ObjectDisposedException)
        {
        }
    }

    public void Dispose()
    {
        _stop.Cancel();
        foreach (var listener in _listeners) listener?.Stop();
        foreach (var client in _clients.Where(client => client.IsCompletedSuccessfully)) client.Result.Dispose();
    }
}

internal static class LinkTestTools
{
    public static string Repository => BasicTestTools.RepositoryRoot;

    public static string Watcom => Environment.GetEnvironmentVariable("WATCOM") ?? @"C:\WATCOM";

    public static string? DosBox
    {
        get
        {
            var path = Environment.GetEnvironmentVariable("DOSBOX") ?? @"C:\Program Files (x86)\DOSBox-0.74-3\DOSBox.exe";
            return File.Exists(path) ? path : null;
        }
    }

    public static string? Vice(string platformId = "c64")
    {
        for (var directory = new DirectoryInfo(Repository); directory is not null; directory = directory.Parent)
        {
            if (new ViceRunner(platformId).Locate(directory.FullName) is { } found) return found;
        }

        return null;
    }

    public static (int Code, string Output) Run(string program, string workingDirectory, IReadOnlyDictionary<string, string>? environment,
        IEnumerable<string> arguments, int timeoutSeconds = 300, string? stdinFile = null)
    {
        var start = new ProcessStartInfo(program)
        {
            WorkingDirectory = workingDirectory,
            UseShellExecute = false,
            CreateNoWindow = true,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            RedirectStandardInput = true,
        };
        foreach (var argument in arguments) start.ArgumentList.Add(argument);
        foreach (var (name, value) in environment ?? new Dictionary<string, string>()) start.Environment[name] = value;
        using var process = Process.Start(start)!;
        var output = process.StandardOutput.ReadToEndAsync();
        var error = process.StandardError.ReadToEndAsync();
        if (stdinFile is not null)
        {
            using var input = File.OpenRead(stdinFile);
            input.CopyTo(process.StandardInput.BaseStream);
        }

        process.StandardInput.Close();
        if (!process.WaitForExit(timeoutSeconds * 1000))
        {
            process.Kill(entireProcessTree: true);
            return (-1, "timed out");
        }

        return (process.ExitCode, output.Result + error.Result);
    }

    /// <summary>Creates a project workspace of a template and returns its folder.</summary>
    public static string CreateProject(string platformId, string templateId, string profileId)
    {
        var folder = Directory.CreateTempSubdirectory("link-" + platformId + "-").FullName;
        var platform = DesignerPlatforms.For(platformId);
        var profile = platform.TargetProfiles.First(item => item.Id == profileId);
        GameWorkspace.CreateProject(platform, templateId, profile, Path.Combine(folder, "game.cmideproj"));
        return folder;
    }

    /// <summary>Turns a project into the test program of one side (1 host, 2 join) that needs no key presses.</summary>
    public static void MakeTestSide(string projectDirectory, int role)
    {
        var main = Path.Combine(projectDirectory, "src", "main.c");
        File.WriteAllText(main, $"#define CSLINK_TEST_ROLE {role}\n" + File.ReadAllText(main));
    }

    /// <summary>Builds a DOS project with the runtime's build.bat; returns the program.</summary>
    public static string BuildDos(string projectDirectory, string profileId)
    {
        var script = Path.Combine(Repository, "platforms", "dos", "runtime", "build.bat");
        var display = profileId.Contains("compaq", StringComparison.Ordinal) ? "compaq"
            : profileId.Contains("vga", StringComparison.Ordinal) ? "vga"
            : profileId.Contains("cga-640", StringComparison.Ordinal) ? "cga640"
            : profileId.Contains("cga-320", StringComparison.Ordinal) ? "cga320" : "hercules";
        var (code, output) = Run("cmd.exe", projectDirectory,
            new Dictionary<string, string> { ["WATCOM"] = Watcom, ["FREERTOSX86_DISPLAY"] = display },
            ["/c", script, projectDirectory]);
        var program = Path.Combine(projectDirectory, "build", "FRTOSGUI.EXE");
        Assert.True(code == 0 && File.Exists(program), output);
        return program;
    }

    /// <summary>Builds a project of a source platform (cc65, Amiga, Atari ST) and returns the plan.</summary>
    public static SourceBuildPlan BuildSource(string platformId, string profileId, string projectDirectory)
    {
        var plan = SourceBuildPlan.Create(platformId, profileId, "game", projectDirectory, Repository);
        Assert.True(plan.CanBuild, string.Join("; ", plan.Missing));
        Directory.CreateDirectory(Path.Combine(projectDirectory, "build"));
        foreach (var copy in plan.Copies) File.Copy(copy.Source, copy.Destination, overwrite: true);
        foreach (var file in plan.Files) File.WriteAllText(file.Path, file.Content);
        foreach (var step in plan.Steps)
        {
            var (code, output) = Run(step.FileName, step.WorkingDirectory, step.Environment, step.Arguments, 600, step.StdinFile);
            Assert.True(code == 0, output);
        }

        foreach (var post in plan.PostSteps ?? []) post();
        Assert.True(File.Exists(plan.ProgramPath), plan.ProgramPath);
        return plan;
    }

    public static Process Start(string program, string directory, IReadOnlyDictionary<string, string>? environment, params string[] arguments)
    {
        var start = new ProcessStartInfo(program)
        {
            WorkingDirectory = directory,
            UseShellExecute = false,
            WindowStyle = ProcessWindowStyle.Minimized,
        };
        foreach (var argument in arguments) start.ArgumentList.Add(argument);
        foreach (var (name, value) in environment ?? new Dictionary<string, string>()) start.Environment[name] = value;
        return Process.Start(start)!;
    }

    public static void Stop(Process process)
    {
        if (!process.HasExited) process.Kill();
        process.WaitForExit(10000);
    }

    /// <summary>A DOSBox running the program with its COM1 on the given TCP port of 127.0.0.1; it closes after the program.</summary>
    public static Process StartDosBox(string program, int port, string machine = "hercules")
    {
        var drive = Path.GetDirectoryName(program)!;
        var configuration = Path.Combine(drive, "link.conf");
        File.WriteAllLines(configuration,
        [
            "[dosbox]", "machine=" + machine,
            "[cpu]", "cycles=fixed 30000",
            "[serial]", $"serial1=nullmodem server:127.0.0.1 port:{port} transparent:1",
            "serial2=disabled", "serial3=disabled", "serial4=disabled",
            "[autoexec]", $"mount c \"{drive}\"", "c:", Path.GetFileName(program), "exit",
        ]);
        return Start(DosBox!, drive,
            new Dictionary<string, string> { ["SDL_VIDEODRIVER"] = "dummy", ["SDL_AUDIODRIVER"] = "dummy" },
            "-noconsole", "-conf", configuration);
    }
}
