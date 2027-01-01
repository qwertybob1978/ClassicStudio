namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// What the shared code asks of a designer platform that is not a <see cref="SourceRetroPlatform"/>. The platform class
/// stays the wizard and supplies the module hooks of <see cref="IRetroPlatform"/>; this record holds its part in the
/// other editor and shell decisions.
/// </summary>
internal sealed record DesignerModule(string Id)
{
    /// <summary>Gets whether Run offers the choice of DOS emulator.</summary>
    public bool ChoosesDosEmulator { get; init; }
}

/// <summary>The designer platforms' hooks.</summary>
internal static class DesignerModules
{
    internal static IReadOnlyList<DesignerModule> All { get; } = [DosDesktopModule.Create()];

    internal static DesignerModule? Find(string? platformId) => All.FirstOrDefault(module => module.Id == platformId);
}
