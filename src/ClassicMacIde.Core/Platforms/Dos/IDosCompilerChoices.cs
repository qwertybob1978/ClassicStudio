using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Dos;

/// <summary>A DOS platform whose processor (and coprocessor) can be chosen in the Run menu.</summary>
public interface IDosCompilerChoices
{
    /// <summary>Gets whether the processor is a choice for the profile.</summary>
    bool OffersProcessor(TargetProfile? profile);

    /// <summary>Gets whether the math coprocessor is a choice too.</summary>
    bool OffersCoprocessor { get; }
}
