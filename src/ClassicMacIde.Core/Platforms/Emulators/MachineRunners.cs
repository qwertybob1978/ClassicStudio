using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Emulators;

/// <summary>
/// The emulator of one <see cref="RetroMachine"/>: found through an environment variable or a folder under
/// <c>.local-tools</c>, and started with the hardware arguments of the profile.
/// </summary>
public sealed class MachineRunner : IEmulatorRunner
{
    private sealed record Emulator(
        string DisplayName, string Variable, string Folder, string[] Executables,
        Func<IReadOnlyList<string>, string, string[]> Arguments, bool VariableIsFolder = false, bool RunsInOwnFolder = false);

    private static string[] Vice(IReadOnlyList<string> profile, string program) => ["-default", .. profile, "-autostart", program];

    private static readonly Dictionary<string, Emulator> Emulators = new()
    {
        // VICE is one folder (VICE_HOME) with one executable per machine.
        ["vice-pet"] = new("VICE", "VICE_HOME", "vice", ["xpet.exe"], Vice, VariableIsFolder: true),
        ["vice-plus4"] = new("VICE", "VICE_HOME", "vice", ["xplus4.exe"], Vice, VariableIsFolder: true),
        // B-em selects the model with -m<n> and boots the disk with -autoboot (as if SHIFT+BREAK were pressed).
        ["b-em"] = new("B-em", "B_EM", "b-em", ["b-em.exe"],
            (profile, program) => [.. profile, "-autoboot", program]),
        ["oricutron"] = new("Oricutron", "ORICUTRON", "oricutron", ["oricutron.exe"],
            (profile, program) => [.. profile, "-t", program]),
    };

    private readonly MachineEmulator _emulator;
    private readonly RetroMachine _machine;

    public MachineRunner(RetroMachine machine)
    {
        ArgumentNullException.ThrowIfNull(machine);
        _machine = machine;
        _emulator = machine.Runner ?? LegacyEmulator(Emulators[machine.EmulatorId]);
        Id = machine.EmulatorId;
        PlatformId = machine.PlatformId;
    }

    private static MachineEmulator LegacyEmulator(Emulator emulator) =>
        new(emulator.DisplayName, emulator.Variable, emulator.Folder, emulator.Executables,
            (executable, directory, program, profile) =>
            {
                var folder = emulator.RunsInOwnFolder ? Path.GetDirectoryName(executable) : null;
                return (emulator.Arguments(profile, program), string.IsNullOrEmpty(folder) ? directory : folder);
            }, emulator.VariableIsFolder);

    public string Id { get; }

    public string DisplayName => _emulator.DisplayName;

    public string PlatformId { get; }

    public string? Locate(string repositoryRoot, Func<string, string?>? environment = null)
    {
        environment ??= ToolDirectories.Environment;
        var variable = environment(_emulator.Variable);
        var folder = Path.Combine(repositoryRoot, ".local-tools", _emulator.Folder);
        var folders = new List<string> { folder };
        if (Directory.Exists(folder))
        {
            folders.AddRange(Directory.EnumerateDirectories(folder)); // release archives unpack into a versioned folder
        }

        var candidates = new List<string?>();
        if (!string.IsNullOrWhiteSpace(variable))
        {
            if (_emulator.VariableIsFolder) folders.Insert(0, variable);
            else candidates.Add(variable);
        }

        candidates.AddRange(folders.SelectMany(directory => _emulator.Executables.Select(name => Path.Combine(directory, name))));
        return candidates.FirstOrDefault(File.Exists);
    }

    public bool Supports(TargetProfile profile) => profile.PlatformId == PlatformId;

    public EmulatorLaunch CreateLaunch(string executable, EmulatorRunRequest request)
    {
        var (arguments, directory) = _emulator.Launch(executable, request.ProjectDirectory, request.ProgramPath,
            _machine.Profile(request.Profile.Id).EmulatorArguments);
        return new(executable, arguments, directory);
    }
}
