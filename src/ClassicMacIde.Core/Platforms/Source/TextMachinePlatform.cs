using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>A text-stage machine uses the shared character-mode templates and asset exporters.</summary>
internal class TextMachinePlatform(RetroMachine machine, Func<string, string> starter,
    (DescribedRetroPlatform Meta, TargetProfile[] Profiles) description)
    : SourceRetroPlatform(description.Meta, description.Profiles, (_, name) => starter(name))
{
    internal TextMachinePlatform(RetroMachine machine, Func<string, string> starter)
        : this(machine, starter, RetroMachines.Describe(machine)) { }

    internal RetroMachine Machine { get; } = machine;
}

/// <summary>Common Z88DK command line for text-stage machines.</summary>
internal abstract class Z88dkTextMachine(RetroMachine machine, Func<string, string> starter)
    : TextMachinePlatform(machine, starter)
{
    internal sealed override Func<SourceBuildPlan.BuildRequest, SourceBuildPlan.BuildActions, string> PlanProgram =>
        PlanBuild;

    private string PlanBuild(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions)
    {
        var profile = Machine.Profile(request.ProfileId);
        var program = Path.Combine(request.BuildDirectory, request.Name.ToLowerInvariant() + profile.Extension);
        if (Z88dkToolchain.Locate(request.RepositoryRoot, request.Environment) is { } z88dk)
        {
            var build = z88dk.CreateBuild(profile.Target, request.Sources, program, request.ProjectDirectory);
            actions.Steps.Add(build with { Arguments = [.. build.Arguments.Take(1), .. profile.CompilerArguments, .. build.Arguments.Skip(1)] });
            AddBuildSteps(z88dk, build, request, actions);
        }
        else
        {
            actions.Missing.Add("Z88DK (extract it to .local-tools/z88dk or set Z88DK_HOME)");
        }

        actions.RunPath = Package(profile, program, actions.Post);
        return program;
    }

    protected virtual void AddBuildSteps(Z88dkToolchain z88dk, ToolCommand build, SourceBuildPlan.BuildRequest request,
        SourceBuildPlan.BuildActions actions) { }

    protected abstract string Package(MachineProfile profile, string program, List<Action> post);
}
