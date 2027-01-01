// generate <repository> host <template> <out> [dos-hardware-id]
//     the sources of a game for the PC test backend (retro_gfx_host.c)
// generate <repository> project <platform> <profile> <template> <out>
//     a new IDE project, and plan.json with the commands that build it
// generate <repository> editions <base template>
//     the windowed, Workbench, high-resolution and two-machine editions of the game's C++ template
using System.Reflection;
using System.Text.Json;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Toolchains;

var repository = Path.GetFullPath(args[0]);
if (args[1] == "host")
{
    var type = typeof(GameWorkspace).Assembly.GetType("ClassicMacIde.Core.Platforms.Source.PortableGameTemplate", true)!;
    var read = type.GetMethod("ReadSourceFiles", BindingFlags.Static | BindingFlags.NonPublic)!;
    var template = args[2];
    var backend = template.EndsWith("+gfx") ? "retro_gfx_host.c" : "retro_game_dos.c";
    var sources = (Dictionary<string, string>)read.Invoke(null, [backend, template, args.Length > 4 ? args[4] : null])!;
    Directory.CreateDirectory(args[3]);
    foreach (var (name, content) in sources) File.WriteAllText(Path.Combine(args[3], name), content);
    return 0;
}

if (args[1] == "sources")
{
    // generate <repository> sources <project.cmideproj> <out>: what the designer writes for a saved Macintosh project.
    var mac = DesignerPlatforms.For("mac");
    var saved = StudioProjectSerializer.Load(Path.GetFullPath(args[2]), mac.CreateWidgetRegistry(), mac.CreateComponentRegistry());
    mac.WriteGeneratedSources(saved, Path.GetFullPath(args[3]));
    return 0;
}

if (args[1] == "editions")
{
    // The windowed, Workbench and high-resolution profiles' C++ templates of one game, a line each.
    foreach (var platformId in new[] { "dos-x86", "amiga", "atari-st", "mac", "archimedes", "riscpc" })
    {
        var each = DesignerPlatforms.For(platformId);
        var seen = new HashSet<string>(StringComparer.Ordinal);
        foreach (var version in each.Versions)
            foreach (var hardware in version.Hardware)
                if (each.TargetProfiles.FirstOrDefault(item => item.Id == hardware.Id) is { } target)
                    foreach (var offered in each.GetTemplates(version, hardware, RetroSoftwareType.Game))
                    {
                        var id = offered.Id;
                        var windowed = id.EndsWith("+win", StringComparison.Ordinal);
                        var linked = id.StartsWith("cpp-link-", StringComparison.Ordinal);
                        var special = windowed || linked && !hardware.Id.Contains("workbench", StringComparison.Ordinal) || hardware.Id.Contains("workbench", StringComparison.Ordinal) ||
                            hardware.Id is "dos-80386-vga-hires" or "dos-80386-compaq" or "arc-a440-vga" or "riscpc-hires";
                        // A windowed edition builds the same on every model: one of each desktop and monitor will do.
                        var kind = windowed ? "win" + hardware.Id.EndsWith("mono", StringComparison.Ordinal) : linked ? "link" + platformId : hardware.Id;
                        var plain = id.EndsWith("+win", StringComparison.Ordinal) ? id[..^4] : id;
                        if (special && (plain == "cpp-" + args[2] || plain == "cpp-link-" + args[2]) && seen.Add(kind + " " + id))
                        {
                            var display = each is ClassicMacIde.Core.Platforms.Dos.IDosShell { HasIdeBuild: true }
                                ? ClassicMacIde.Core.Platforms.Dos.PcemInstall.DisplayBackendFor(target)
                                : "-";
                            Console.WriteLine($"{platformId} {hardware.Id} {id} {display}");
                        }
                    }
    }

    return 0;
}

var platform = DesignerPlatforms.For(args[2]);
var profile = platform.TargetProfiles.Single(p => p.Id == args[3]);
var directory = Path.GetFullPath(args[5]);
var file = Path.Combine(directory, "Game.cmideproj");
GameWorkspace.CreateProject(platform, args[4], profile, file);
if (platform.UsesSourceBuildPlan)
{
    var plan = SourceBuildPlan.Create(platform.Id, profile.Id, "Game", directory, repository);
    Directory.CreateDirectory(Path.Combine(directory, "build"));
    foreach (var copy in plan.Copies) File.Copy(copy.Source, copy.Destination, true);
    foreach (var item in plan.Files) File.WriteAllText(item.Path, item.Content);
    File.WriteAllText(Path.Combine(directory, "plan.json"), JsonSerializer.Serialize(
        new { plan.Steps, plan.ProgramPath, plan.Missing }, new JsonSerializerOptions { WriteIndented = true }));
}

return 0;
