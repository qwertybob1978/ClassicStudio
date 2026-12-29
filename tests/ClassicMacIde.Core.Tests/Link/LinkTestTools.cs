using System.Diagnostics;
using System.Net;
using System.Net.Sockets;
using ClassicMacIde.Core;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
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

    /// <summary>True once either side has left the match.</summary>
    public bool SaidGoodbye { get; private set; }

    private async Task PumpAsync(int from, int to)
    {
        try
        {
            var source = (await _clients[from]).GetStream();
            var target = (await _clients[to]).GetStream();
            var buffer = new byte[256];
            int count;
            byte last = 0;
            while ((count = await source.ReadAsync(buffer, _stop.Token)) > 0)
            {
                Interlocked.Add(ref Bytes[from], count);
                // cslink's goodbye frame starts A5 42: a program says it after it has written its log.
                for (var index = 0; index < count; index++)
                {
                    if (last == 0xA5 && buffer[index] == 0x42) SaidGoodbye = true;
                    last = buffer[index];
                }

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
        var main = Path.Combine(projectDirectory, "src", "main.cpp");
        if (!File.Exists(main)) main = Path.Combine(projectDirectory, "src", "main.c");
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

    /// <summary>
    /// A Linux Hatari in WSL: HATARI_LINUX is its path (Windows or /mnt/... form), ATARI_TOS the EmuTOS image.
    /// Null when either is missing.
    /// </summary>
    public static WslHatari? HatariInWsl()
    {
        var hatari = Environment.GetEnvironmentVariable("HATARI_LINUX");
        var tos = Environment.GetEnvironmentVariable("ATARI_TOS");
        if (string.IsNullOrWhiteSpace(hatari) || string.IsNullOrWhiteSpace(tos) || !File.Exists(tos) ||
            !hatari.StartsWith('/') && !File.Exists(hatari)) return null;
        return new WslHatari(WslPath(hatari), WslPath(tos));
    }

    public static string WslPath(string path) => path.StartsWith('/') ? path
        : "/mnt/" + char.ToLowerInvariant(path[0]) + Path.GetFullPath(path)[2..].Replace('\\', '/');

    /// <summary>
    /// Builds the test program of one side with Retro68 in WSL, as the IDE does. Returns the MacBinary application, or
    /// null when Retro68 is not installed.
    /// </summary>
    public static string? BuildMac(string game, int role)
    {
        if (Run("wsl.exe", Repository, null, ["--exec", "bash", "-c", "test -x $HOME/retro68-build/toolchain/bin/m68k-apple-macos-gcc"]).Code != 0) return null;
        var folder = CreateProject("mac", ClassicMacIde.Core.Platforms.Source.LinkEditions.Prefix + game, "mac-plus-68k");
        MakeTestSide(folder, role);
        var source = Path.Combine(folder, "src");
        MacProjectSourceWriter.WriteStandaloneGameBuild(source, "DesignerForm");
        var build = Path.Combine(folder, "build");
        var (code, output) = Run("wsl.exe", Repository, null,
            ["--exec", "bash", WslPath(Path.Combine(Repository, "scripts", "wsl", "build-hello-mac.sh")), WslPath(source), WslPath(build), "DesignerForm"], 900);
        var program = Path.Combine(build, "DesignerForm.bin");
        Assert.True(code == 0 && File.Exists(program), output);
        return program;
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

/// <summary>Starts Hatari through tools/NullModem/hatari_serial.py and joins its serial port to a relay port.</summary>
internal sealed record WslHatari(string Program, string Tos)
{
    public IDisposable Start(string st, int port) => new Running(this, st, port);

    private sealed class Running : IDisposable
    {
        private readonly Process _process;
        private readonly TcpClient _client = new();

        public Running(WslHatari hatari, string st, int port)
        {
            var start = new ProcessStartInfo("wsl.exe")
            {
                UseShellExecute = false,
                CreateNoWindow = true,
                RedirectStandardInput = true,
                RedirectStandardOutput = true,
            };
            foreach (var argument in new[]
            {
                "--exec", "python3",
                LinkTestTools.WslPath(Path.Combine(LinkTestTools.Repository, "tools", "NullModem", "hatari_serial.py")),
                hatari.Program, "--tos", hatari.Tos, "--machine", "st", "--monitor", "rgb", "--memsize", "1",
                "--sound", "off", "--confirm-quit", "off", "--fast-boot", "on",
                "--harddrive", LinkTestTools.WslPath(Path.GetDirectoryName(st)!),
                "--auto", "C:\\" + Path.GetFileName(st).ToUpperInvariant(),
            }) start.ArgumentList.Add(argument);
            _process = Process.Start(start)!;
            _client.Connect(IPAddress.Loopback, port);
            var network = _client.GetStream();
            _ = Pump(_process.StandardOutput.BaseStream, network);
            _ = Pump(network, _process.StandardInput.BaseStream);
        }

        private static async Task Pump(Stream source, Stream target)
        {
            var buffer = new byte[256];
            try
            {
                int count;
                while ((count = await source.ReadAsync(buffer)) > 0)
                {
                    await target.WriteAsync(buffer.AsMemory(0, count));
                    await target.FlushAsync();
                }
            }
            catch (Exception error) when (error is IOException or ObjectDisposedException or InvalidOperationException)
            {
            }
        }

        public void Dispose()
        {
            // End of input stops Hatari inside WSL; killing wsl.exe alone could leave it running.
            try
            {
                _process.StandardInput.Close();
            }
            catch (IOException)
            {
            }

            if (!_process.WaitForExit(10000)) _process.Kill();
            _client.Dispose();
        }
    }
}

/// <summary>
/// QEMU's Quadra 800 with its modem port on a relay port. QEMU_M68K (qemu-system-m68k.exe) and MAC_IMAGES_DIR (with
/// OS_755_2GB.dsk, a System 7.5.5 hard disk image with a partition map, and the Quadra 800 ROM you own) must be set.
/// Mini vMac and Basilisk II cannot join a serial port to TCP, and MAME 0.289's Macintosh Plus sends garbled bytes.
/// Each side works on its own copy of the 2 GB disk in the temporary folder, removed afterwards.
/// </summary>
internal sealed record QemuMacintosh(string Program, string Rom, string SystemDisk)
{
    private const string Item = ":OS 7.5.5 (minimal):Startup Items";

    public static QemuMacintosh? Find()
    {
        var program = Environment.GetEnvironmentVariable("QEMU_M68K");
        var images = Environment.GetEnvironmentVariable("MAC_IMAGES_DIR");
        if (program is null || images is null) return null;
        var disk = Path.Combine(images, "OS_755_2GB.dsk");
        var rom = Path.Combine(images, "1MB ROMs", "1993-02 - F1ACAD13 - Quadra, Centris 610,650,800.ROM");
        return File.Exists(program) && File.Exists(rom) && File.Exists(disk) ? new QemuMacintosh(program, rom, disk) : null;
    }

    public Running Start(string application, int port) => new(this, application, port);

    private static void Hfs(string disk, string commands)
    {
        var (code, output) = LinkTestTools.Run("wsl.exe", LinkTestTools.Repository, null,
        [
            "--exec", "bash", "-c",
            "H=$HOME/retro68-build/toolchain/bin; export HOME=$(mktemp -d); $H/hmount '" + LinkTestTools.WslPath(disk) +
            "' 1 >/dev/null && " + commands + "; status=$?; $H/humount; rm -rf $HOME; exit $status",
        ]);
        Assert.True(code == 0, output);
    }

    internal sealed class Running : IDisposable
    {
        private readonly string _folder = Directory.CreateTempSubdirectory("link-qemu-").FullName;
        private readonly string _disk;
        private Process? _process;

        public Running(QemuMacintosh mac, string application, int port)
        {
            _disk = Path.Combine(_folder, "system.dsk");
            File.Copy(mac.SystemDisk, _disk);
            Hfs(_disk, "$H/hcopy -m '" + LinkTestTools.WslPath(application) + "' '" + Item + ":DesignerForm'");
            var rom = Path.Combine(_folder, "quadra800.rom");
            File.Copy(mac.Rom, rom);
            _process = LinkTestTools.Start(mac.Program, _folder, null,
                "-M", "q800", "-m", "64", "-bios", rom, "-g", "640x480x8",
                "-drive", "file=" + _disk + ",format=raw,if=none,id=hd", "-device", "scsi-hd,scsi-id=0,drive=hd",
                "-serial", "tcp:127.0.0.1:" + port, "-serial", "null", "-display", "none", "-nic", "none");
        }

        /// <summary>Stops the emulator and returns LINK.LOG from its disk, or null.</summary>
        public string? StopAndReadLog()
        {
            Stop();
            var log = Path.Combine(_folder, "LINK.LOG");
            var (_, _) = LinkTestTools.Run("wsl.exe", LinkTestTools.Repository, null,
            [
                "--exec", "bash", "-c",
                "H=$HOME/retro68-build/toolchain/bin; export HOME=$(mktemp -d); $H/hmount '" + LinkTestTools.WslPath(_disk) +
                "' 1 >/dev/null; $H/hcopy -r '" + Item + ":LINK.LOG' '" + LinkTestTools.WslPath(log) + "'; $H/humount; rm -rf $HOME",
            ]);
            return File.Exists(log) ? File.ReadAllText(log).Trim() : null;
        }

        private void Stop()
        {
            if (_process is null) return;
            LinkTestTools.Stop(_process);
            _process = null;
        }

        public void Dispose()
        {
            Stop();
            try
            {
                Directory.Delete(_folder, recursive: true);
            }
            catch (IOException)
            {
            }
        }
    }
}

/// <summary>
/// AppleWin with a Super Serial Card in slot 2 on TCP (it listens on the given port; AppleWin 1.32 or newer for
/// -ssc-tcp-port). APPLEWIN and APPLECOMMANDER name the programs. Its settings come from a file of its own, so the
/// user's AppleWin setup is not changed. A new settings file would start with AppleWin's first-run licence box, so the
/// version the user has already accepted (from AppleWin's own settings) is carried into it; without one there is no run.
/// </summary>
internal sealed record AppleWinMachine(string Program, string Commander, string AcceptedVersion)
{
    public static AppleWinMachine? Find()
    {
        var program = Environment.GetEnvironmentVariable("APPLEWIN");
        var commander = Environment.GetEnvironmentVariable("APPLECOMMANDER");
        var accepted = OperatingSystem.IsWindows()
            ? Microsoft.Win32.Registry.GetValue(@"HKEY_CURRENT_USER\Software\AppleWin\CurrentVersion\Configuration", "Version", null) as string
            : null;
        return File.Exists(program) && File.Exists(commander) && accepted is not null
            ? new AppleWinMachine(program, commander, accepted) : null;
    }

    public Process Start(string disk, int port)
    {
        var folder = Path.GetDirectoryName(disk)!;
        var configuration = Path.Combine(folder, "applewin.ini");
        // AppleWin keeps a card's settings in its slot's section.
        File.WriteAllLines(configuration,
        [
            "[Configuration]", "Confirm Reboot=0", "Version=" + AcceptedVersion,
            @"[Configuration\Slot 2]", "Card type=2", "Serial Port Name=TCP",
        ]);
        return LinkTestTools.Start(Program, folder, null,
            "-conf", configuration, "-model", "apple2ee", "-s2", "ssc", "-ssc-tcp-port", port.ToString(),
            "-d1", disk, "-no-printscreen-dlg", "-no-printscreen-key", "-no-hook-system-key");
    }

    /// <summary>LINK.LOG as far as the guest has written it to its disk, or null.</summary>
    public string? ReadLog(string disk)
    {
        var copy = disk + ".read.po";
        try
        {
            File.Copy(disk, copy, overwrite: true);
        }
        catch (IOException)
        {
            return null;
        }

        var (code, output) = LinkTestTools.Run(Commander, Path.GetDirectoryName(disk)!, null, ["-g", copy, "LINK.LOG"]);
        return code == 0 && output.Trim().Length > 0 ? output.Trim().Replace('\r', ' ') : null;
    }
}
