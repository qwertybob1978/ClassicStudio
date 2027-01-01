using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Dos;

/// <summary>What the IDE shows and does for a DOS platform.</summary>
public interface IDosShell
{
    /// <summary>Gets whether the processor is a Run menu choice for the profile.</summary>
    bool OffersProcessor(TargetProfile? profile);

    /// <summary>Gets whether the math coprocessor is a choice too.</summary>
    bool OffersCoprocessor => false;

    /// <summary>Gets whether C projects are built from their generated tree by <c>DosBuildCommands</c>.</summary>
    bool HasIdeBuild => false;

    /// <summary>Gets whether an application's form can be previewed in a native window.</summary>
    bool HasNativePreview => false;

    /// <summary>Gets whether the extended PC package is a project option.</summary>
    bool OffersExtendedPc => false;

    /// <summary>Gets whether a game project has a palette for each display.</summary>
    bool HasGamePalette => false;

    /// <summary>Gets whether the toolbar chooses between the platform's emulators.</summary>
    bool OffersEmulatorChoice => false;
}
