// generate <repository> host <template> <out> [dos-hardware-id]
//     the sources of a game for the PC test backend (retro_gfx_host.c)
// generate <repository> project <platform> <profile> <template> <out>
//     a new IDE project, and plan.json with the commands that build it
using System.Reflection;
using System.Text.Json;
using ClassicMacIde.Core;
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

var platform = DesignerPlatforms.For(args[2]);
var profile = platform.TargetProfiles.Single(p => p.Id == args[3]);
var directory = Path.GetFullPath(args[5]);
var file = Path.Combine(directory, "Game.cmideproj");
GameWorkspace.CreateProject(platform, args[4], profile, file);
if (platform.Id is not ("dos-x86" or "mac"))
{
    var plan = SourceBuildPlan.Create(platform.Id, profile.Id, "Game", directory, repository);
    Directory.CreateDirectory(Path.Combine(directory, "build"));
    foreach (var copy in plan.Copies) File.Copy(copy.Source, copy.Destination, true);
    foreach (var item in plan.Files) File.WriteAllText(item.Path, item.Content);
    File.WriteAllText(Path.Combine(directory, "plan.json"), JsonSerializer.Serialize(
        new { plan.Steps, plan.ProgramPath, plan.Missing }, new JsonSerializerOptions { WriteIndented = true }));
}

return 0;
