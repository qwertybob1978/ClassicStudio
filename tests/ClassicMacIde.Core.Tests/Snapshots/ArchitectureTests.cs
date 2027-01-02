using System.Text.RegularExpressions;
using Microsoft.CodeAnalysis;
using Microsoft.CodeAnalysis.CSharp;
using Microsoft.CodeAnalysis.CSharp.Syntax;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Snapshots;

/// <summary>
/// Limits that only go down while the code is being restructured. When a refactoring lowers a count, lower the limit
/// here in the same commit; never raise one.
/// </summary>
public class ArchitectureTests
{
    private const int MainWindowFiles = 57;
    private const int PlatformIdComparisons = 3;

    [Fact]
    public void TheMainWindowGetsNoNewPartialFiles()
    {
        var count = Directory.EnumerateFiles(Source("ClassicMacIde.App"), "MainWindow*.cs", SearchOption.AllDirectories)
            .Count(path => !IsBuildOutput(path));

        Assert.True(count <= MainWindowFiles,
            $"{count} MainWindow files, the limit is {MainWindowFiles}: put the new feature in its own class.");
    }

    [Fact]
    public void EditorPanesDoNotReferenceTheMainWindow()
    {
        var types = Directory.EnumerateFiles(Source("ClassicMacIde.App"), "*.cs", SearchOption.AllDirectories)
            .Where(path => !IsBuildOutput(path))
            .SelectMany(path => CSharpSyntaxTree.ParseText(File.ReadAllText(path), path: path).GetRoot()
                .DescendantNodes().OfType<TypeDeclarationSyntax>())
            .ToList();
        // IEditorPane and everything that implements it, directly or through a base class or another interface, and
        // every class that is given the host.
        var panes = new HashSet<string>(StringComparer.Ordinal) { "IEditorPane" };
        bool added;
        do
        {
            added = false;
            foreach (var type in types.Where(type => type.BaseList?.Types.Any(parent => panes.Contains(parent.Type.ToString())) == true))
            {
                added |= panes.Add(type.Identifier.ValueText);
            }
        }
        while (added);

        Assert.True(panes.Count > 1, "No editor pane was found.");
        panes.UnionWith(types.Where(type => type.Identifier.ValueText != "MainWindow" &&
                type.DescendantNodes().OfType<ParameterSyntax>().Any(parameter => parameter.Type?.ToString() == "IEditorHost"))
            .Select(type => type.Identifier.ValueText));
        var unexpected = types
            .Where(type => panes.Contains(type.Identifier.ValueText) &&
                (type.Identifier.ValueText == "MainWindow" ||
                    type.DescendantTokens().Any(token => token.IsKind(SyntaxKind.IdentifierToken) && token.ValueText == "MainWindow")))
            .Select(type => type.Identifier.ValueText);
        Assert.Empty(unexpected);
    }

    [Fact]
    public void TheCoreRootHasNoSourceFiles()
    {
        var files = Directory.EnumerateFiles(Source("ClassicMacIde.Core"), "*.cs", SearchOption.TopDirectoryOnly)
            .Select(Path.GetFileName);

        Assert.Empty(files);
    }

    [Fact]
    public void PlatformIdsAreNotComparedInMorePlaces()
    {
        var ids = string.Join('|', RetroPlatformCatalog.CreateDefault().All.Select(platform => Regex.Escape(platform.Id)));
        var comparison = new Regex($"(?:==|!=|\\bis|\\bor|\\bcase)\\s+\"(?:{ids})\"");
        var count = Directory.EnumerateFiles(Source(), "*.cs", SearchOption.AllDirectories)
            .Where(path => !IsBuildOutput(path))
            .Sum(path => comparison.Count(File.ReadAllText(path)));

        Assert.True(count <= PlatformIdComparisons,
            $"{count} comparisons with a platform id, the limit is {PlatformIdComparisons}: ask the platform instead.");
    }

    [Fact]
    public void TheGameBoyIdStaysInItsModule()
    {
        const string module = "ClassicMacIde.Core/Platforms/Source/GameBoy.cs";
        // SameBoy declares which platform it serves so the existing runner registry can match profiles.
        const string runner = "ClassicMacIde.Core/Platforms/Emulators/SameBoyRunner.cs";
        var allowedRunnerReferences = 0;
        var unexpected = new List<string>();

        foreach (var path in Directory.EnumerateFiles(Source(), "*.cs", SearchOption.AllDirectories).Where(path => !IsBuildOutput(path)))
        {
            var relative = Path.GetRelativePath(Source(), path).Replace('\\', '/');
            if (relative == module) continue;

            var tree = CSharpSyntaxTree.ParseText(File.ReadAllText(path), path: path);
            foreach (var expression in tree.GetRoot().DescendantNodes().OfType<ExpressionSyntax>().Where(UsesGameBoyId))
            {
                if (relative == runner && expression is MemberAccessExpressionSyntax &&
                    expression.Parent is ArrowExpressionClauseSyntax { Parent: PropertyDeclarationSyntax { Identifier.ValueText: "PlatformId" } })
                {
                    allowedRunnerReferences++;
                    continue;
                }

                var line = expression.GetLocation().GetLineSpan().StartLinePosition.Line + 1;
                unexpected.Add($"{relative}:{line}");
            }
        }

        Assert.Empty(unexpected);
        Assert.Equal(1, allowedRunnerReferences);

        static bool UsesGameBoyId(ExpressionSyntax expression) =>
            expression is LiteralExpressionSyntax literal && literal.IsKind(SyntaxKind.StringLiteralExpression) &&
                string.Equals(literal.Token.ValueText, GameBoy.Id, StringComparison.OrdinalIgnoreCase) ||
            expression is MemberAccessExpressionSyntax { Name.Identifier.ValueText: nameof(GameBoy.Id) } access &&
                access.Expression.GetLastToken().ValueText == nameof(GameBoy);
    }

    [Fact]
    public void TheLynxIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/Lynx.cs",
            "src/ClassicMacIde.Core/Platforms/Source/LynxArt.cs",
        ], static expression =>
            IsPlatformId(expression, nameof(Lynx), Lynx.Id, nameof(Lynx.Console)) ||
            expression is MemberAccessExpressionSyntax access &&
                access.Expression.GetLastToken().ValueText == nameof(LynxArt) &&
                access.Name.Identifier.ValueText == nameof(LynxArt.ModeId));
    }

    [Fact]
    public void TheNesIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/Nes.cs",
            "src/ClassicMacIde.Core/Platforms/Source/NesArt.cs",
        ],
            static expression => IsPlatformId(expression, nameof(Nes), Nes.Id),
            static (path, expression) =>
                path == "src/ClassicMacIde.Core/Platforms/Emulators/MesenRunner.cs" &&
                expression.Parent is EqualsValueClauseSyntax
                {
                    Parent: ParameterSyntax { Parent.Parent: ConstructorDeclarationSyntax },
                });
    }

    [Fact]
    public void TheSegaIdsStayInTheirModules()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/Sega.cs",
            "src/ClassicMacIde.Core/Platforms/Source/SegaArt.cs",
        ], static expression =>
            IsPlatformId(expression, nameof(Sega), Sega.SmsId, nameof(Sega.SmsId)) ||
            IsPlatformId(expression, nameof(Sega), Sega.GameGearId, nameof(Sega.GameGearId)) ||
            IsPlatformId(expression, nameof(Sega), Sega.GameGearProfile, nameof(Sega.GameGearProfile)) ||
            IsPlatformId(expression, nameof(Sega), Sega.SmsNtsc, nameof(Sega.SmsNtsc)) ||
            IsPlatformId(expression, nameof(Sega), Sega.SmsPal, nameof(Sega.SmsPal)));
    }

    [Fact]
    public void TheMegaDriveIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/MegaDrive.cs",
            "src/ClassicMacIde.Core/Platforms/Source/MegaDriveProject.cs",
            "src/ClassicMacIde.Core/Platforms/Source/MegaDriveSgdk.cs",
        ], static expression =>
            IsPlatformId(expression, nameof(MegaDrive), MegaDrive.Id, nameof(MegaDrive.Id)) ||
            IsPlatformId(expression, nameof(MegaDrive), MegaDrive.Ntsc, nameof(MegaDrive.Ntsc)) ||
            IsPlatformId(expression, nameof(MegaDrive), MegaDrive.Pal, nameof(MegaDrive.Pal)),
            // BlastEm declares which platform it serves so the runner registry can match profiles.
            static (path, expression) =>
                path == "src/ClassicMacIde.Core/Platforms/Emulators/BlastEmRunner.cs" &&
                expression is MemberAccessExpressionSyntax &&
                expression.Parent is ArrowExpressionClauseSyntax { Parent: PropertyDeclarationSyntax { Identifier.ValueText: "PlatformId" } });
    }

    [Fact]
    public void TheAtari8IdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/Atari8.cs",
            "src/ClassicMacIde.Core/Platforms/Source/Atari8Art.cs",
        ], static expression =>
            IsPlatformId(expression, nameof(Atari8), Atari8.Id) ||
            IsPlatformId(expression, nameof(ClassicComputers), ClassicComputers.Atari8Id, nameof(ClassicComputers.Atari8Id)),
            // Altirra declares which platform it serves so the runner registry can match profiles.
            static (path, expression) =>
                path == "src/ClassicMacIde.Core/Platforms/Emulators/ClassicComputerRunners.cs" &&
                expression is MemberAccessExpressionSyntax &&
                expression.Parent is ArrowExpressionClauseSyntax { Parent: PropertyDeclarationSyntax { Identifier.ValueText: "PlatformId" } });
    }

    [Fact]
    public void TheVic20IdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(["src/ClassicMacIde.Core/Platforms/Source/Vic20.cs"], static expression =>
            IsPlatformId(expression, nameof(Vic20), Vic20.Id) ||
            IsPlatformId(expression, nameof(ClassicComputers), ClassicComputers.Vic20Id, nameof(ClassicComputers.Vic20Id)));
    }

    [Fact]
    public void TheAppleIIIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/AppleII.cs",
            "src/ClassicMacIde.Core/Platforms/Source/AppleGraphics.cs",
        ], static expression => IsPlatformId(expression, nameof(AppleII), AppleII.Id),
            // AppleWin declares which platform it serves so the runner registry can match profiles.
            static (path, expression) =>
                path == "src/ClassicMacIde.Core/Platforms/Emulators/EmulatorRunners.cs" &&
                expression is MemberAccessExpressionSyntax &&
                expression.Parent is ArrowExpressionClauseSyntax { Parent: PropertyDeclarationSyntax { Identifier.ValueText: "PlatformId" } });
    }

    [Fact]
    public void ThePetIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(["src/ClassicMacIde.Core/Platforms/Source/PetMachine.cs"], static expression =>
            IsPlatformId(expression, nameof(PetMachine), PetMachine.Id) ||
            IsPlatformId(expression, nameof(RetroMachines), RetroMachines.PetId, nameof(RetroMachines.PetId)),
            // MSX is listed before the PET among the RetroBASIC targets.
            static (path, expression) => path == "src/ClassicMacIde.Core/Platforms/Source/Msx.cs" &&
                expression is MemberAccessExpressionSyntax && !IsPlatformIdDispatch(expression));
    }

    [Fact]
    public void ThePlus4IdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(["src/ClassicMacIde.Core/Platforms/Source/Plus4Machine.cs"], static expression =>
            IsPlatformId(expression, nameof(Plus4Machine), Plus4Machine.Id) ||
            IsPlatformId(expression, nameof(RetroMachines), RetroMachines.Plus4Id, nameof(RetroMachines.Plus4Id)));
    }

    [Fact]
    public void TheOricIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(["src/ClassicMacIde.Core/Platforms/Source/OricMachine.cs"], static expression =>
            IsPlatformId(expression, nameof(OricMachine), OricMachine.Id) ||
            IsPlatformId(expression, nameof(RetroMachines), RetroMachines.OricId, nameof(RetroMachines.OricId)));
    }

    [Fact]
    public void TheBbcIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(["src/ClassicMacIde.Core/Platforms/Source/BbcMachine.cs"], static expression =>
            IsPlatformId(expression, nameof(BbcMachine), BbcMachine.Id) ||
            IsPlatformId(expression, nameof(RetroMachines), RetroMachines.BbcId, nameof(RetroMachines.BbcId)));
    }

    [Fact]
    public void TheC64IdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/C64Machine.cs",
            // The Ultimate is a C64: its RetroBASIC target answers to both names.
            "src/ClassicMacIde.Core/Platforms/Source/C64UltimateMachine.cs",
            // Declares the id: the base of the C64 family.
            "src/ClassicMacIde.Core/Profiles/PlatformFamily.cs",
        ], static expression =>
            IsPlatformId(expression, nameof(C64Machine), C64Machine.Id) ||
            IsPlatformId(expression, nameof(PlatformFamily), PlatformFamily.C64Id, nameof(PlatformFamily.C64Id)),
            IsCommodoreCompatibilityReference);
    }

    [Fact]
    public void TheC64UltimateIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/C64UltimateMachine.cs",
            "src/ClassicMacIde.Core/Profiles/PlatformFamily.cs",
        ], static expression =>
            IsPlatformId(expression, nameof(C64UltimateMachine), C64UltimateMachine.Id) ||
            IsPlatformId(expression, nameof(PlatformFamily), PlatformFamily.UltimateId, nameof(PlatformFamily.UltimateId)),
            IsCommodoreCompatibilityReference);
    }

    [Fact]
    public void TheDosPanelsIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Dos/DosDesktopRetroPlatform.cs",
            "src/ClassicMacIde.Core/Platforms/Source/DosDesktopModule.cs",
        ], static expression =>
            IsPlatformId(expression, nameof(DosDesktopRetroPlatform), DosDesktopRetroPlatform.PlatformId, nameof(DosDesktopRetroPlatform.PlatformId)));
    }

    [Fact]
    public void TheDosIdIsNotDispatchedOnOutsideItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Dos/DosRetroPlatform.cs",
            "src/ClassicMacIde.Core/Platforms/Source/DosModule.cs",
            // A game of this platform only.
            "src/ClassicMacIde.Core/Platforms/Source/RidgefallProject.cs",
        ], static expression =>
            IsPlatformId(expression, nameof(DosRetroPlatform), DosRetroPlatform.PlatformId, nameof(DosRetroPlatform.PlatformId)),
            IsValueOnly);
    }

    [Fact]
    public void TheMacIdIsNotDispatchedOnOutsideItsModule()
    {
        const string source = "src/ClassicMacIde.Core/Platforms/Source/";
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/MacRetroPlatform.cs",
            source + "MacModule.cs",
            source + "MacDesktopApps.cs",
            source + "MacGuestTestRunner.cs",
            source + "MacLvglForm.cs",
            source + "MacProjectSourceWriter.cs",
            source + "MacProjectTemplates.cs",
            // The names of the Mars Conquest editions, one of which is spelled like the id.
            source + "MarsArt.cs",
            source + "MarsContent.cs",
            source + "MarsProjectAssets.cs",
            // The square pixels of Mac screens; Profiles cannot ask a platform module.
            "src/ClassicMacIde.Core/Profiles/DisplayGeometry.cs",
        ], static expression =>
            IsPlatformId(expression, nameof(MacRetroPlatform), StudioProject.DefaultPlatformId, nameof(MacRetroPlatform.Id)) ||
            expression is MemberAccessExpressionSyntax
            {
                Name.Identifier.ValueText: nameof(StudioProject.DefaultPlatformId),
            },
            static (path, expression) => IsValueOnly(path, expression) || IsBackendOrPaletteModeName(expression));
    }

    // "mac" is also a RetroBASIC backend and a palette mode.
    private static bool IsBackendOrPaletteModeName(ExpressionSyntax expression) =>
        expression.FirstAncestorOrSelf<SwitchExpressionSyntax>()?.GoverningExpression.ToString() == "modeId" ||
        expression.FirstAncestorOrSelf<IsPatternExpressionSyntax>()?.Expression.ToString() == "Backend" ||
        expression.FirstAncestorOrSelf<SwitchExpressionArmSyntax>() is
            { Parent: SwitchExpressionSyntax { GoverningExpression: var governing } } && governing.ToString() == "mode.ModeId";

    // The id as data: a default, a sample or a declaration. A comparison, a pattern, a switch arm and, in Core, an entry
    // of a list or a table decide something by the id and belong to the module.
    private static bool IsValueOnly(string path, ExpressionSyntax expression)
    {
        if (expression.Parent is BinaryExpressionSyntax binary &&
                (binary.IsKind(SyntaxKind.EqualsExpression) || binary.IsKind(SyntaxKind.NotEqualsExpression)) ||
            expression.Parent is ConstantPatternSyntax or CaseSwitchLabelSyntax)
        {
            return false;
        }

        // The code completions name the platforms that have them.
        if (!path.StartsWith("src/ClassicMacIde.Core/", StringComparison.Ordinal) ||
            path.StartsWith("src/ClassicMacIde.Core/CodeAssist/", StringComparison.Ordinal))
        {
            return true;
        }

        return expression.Parent is not (ExpressionElementSyntax or InitializerExpressionSyntax) &&
            expression.Parent is not ArgumentSyntax { Parent: BracketedArgumentListSyntax };
    }

    // The VICE runners declare which platform they serve, documents have a default platform and the IDE's self tests
    // open projects of a named platform. None of these may compare with the id.
    private static bool IsCommodoreCompatibilityReference(string path, ExpressionSyntax expression)
    {
        if (expression.Parent is BinaryExpressionSyntax or ConstantPatternSyntax or CaseSwitchLabelSyntax)
        {
            return false;
        }

        if (path == "src/ClassicMacIde.Core/Platforms/Emulators/EmulatorRunners.cs")
        {
            return expression.Parent is ArgumentSyntax { Parent.Parent: ObjectCreationExpressionSyntax creation } &&
                    creation.Type.ToString() == "ViceRunner" ||
                expression.Parent is EqualsValueClauseSyntax { Parent: ParameterSyntax { Parent.Parent: ConstructorDeclarationSyntax } };
        }

        string[] defaultsAndSelfTests =
        [
            "src/ClassicMacIde.Core/Assets/CharsetDocument.cs",
            "src/ClassicMacIde.Core/Platforms/SoundTutorialWorkspace.cs",
            "src/ClassicMacIde.Core/Sound/SoundTutorialProject.cs",
            "src/ClassicMacIde.App/CharsetPane.cs",
            "src/ClassicMacIde.App/EditorSafetyNet.cs",
            "src/ClassicMacIde.App/EditorSafetyNet.Art.cs",
            "src/ClassicMacIde.App/MainWindow.GameAssets.cs",
            "src/ClassicMacIde.App/MainWindow.GameTests.cs",
            "src/ClassicMacIde.App/MainWindow.ThemeTest.cs",
            "src/ClassicMacIde.App/MainWindow.Tiles.cs",
            "src/ClassicMacIde.App/SmokeTest.cs",
            "src/ClassicMacIde.App/SoundPane.cs",
        ];
        return defaultsAndSelfTests.Contains(path, StringComparer.Ordinal);
    }

    [Fact]
    public void TheAmigaPanelsIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/AmigaPanelsPlatform.cs",
            "src/ClassicMacIde.Core/Platforms/Source/AmigaPanelsModule.cs",
        ], static expression => IsPlatformId(expression, nameof(AmigaPanelsPlatform), AmigaPanelsPlatform.PlatformId, nameof(AmigaPanelsPlatform.PlatformId)));
    }

    private static bool IsPlatformIdDispatch(ExpressionSyntax expression) =>
        expression.Parent is ConstantPatternSyntax or CaseSwitchLabelSyntax ||
        expression.Parent is BinaryExpressionSyntax binary &&
            (binary.IsKind(SyntaxKind.EqualsExpression) || binary.IsKind(SyntaxKind.NotEqualsExpression));

    [Fact]
    public void TheAmigaIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/Amiga.cs",
        ], static expression => IsPlatformIdDispatch(expression) && IsPlatformId(expression, nameof(Amiga), Amiga.Id) &&
            (expression.Parent is not ConstantPatternSyntax || expression.FirstAncestorOrSelf<SwitchExpressionSyntax>() is not { } choice ||
                choice.GoverningExpression.ToString() is not ("edition.Id" or "(edition.LinkedFrom > 0 ? \"two machines\" : edition.Id)")));
    }

    [Fact]
    public void TheAtariStIdStaysInItsModule()
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/AtariSt.cs",
            "src/ClassicMacIde.Core/Platforms/Toolchains/AtariStBuildAdapter.cs",
        ], static expression => IsPlatformIdDispatch(expression) && IsPlatformId(expression, nameof(AtariSt), AtariSt.Id));
    }

    [Fact]
    public void TheArchimedesIdStaysInItsModule() => AssertAcornIdStaysInModule(AcornComputers.ArchimedesId, nameof(AcornComputers.ArchimedesId));

    [Fact]
    public void TheRiscPcIdStaysInItsModule() => AssertAcornIdStaysInModule(AcornComputers.RiscPcId, nameof(AcornComputers.RiscPcId));

    /// <summary>The two Acorn platforms share a module, their compiler adapters and the platform family table.</summary>
    private static void AssertAcornIdStaysInModule(string id, string name)
    {
        AssertPlatformIdStaysInModule(
        [
            "src/ClassicMacIde.Core/Platforms/Source/AcornComputers.cs",
            "src/ClassicMacIde.Core/Platforms/Toolchains/AcornBuildAdapter.cs",
            "src/ClassicMacIde.Core/Platforms/Toolchains/AcornToolchain.cs",
            "src/ClassicMacIde.Core/Profiles/PlatformFamily.cs",
        ], expression => IsPlatformIdDispatch(expression) && IsPlatformId(expression, nameof(AcornComputers), id, name));
    }

    [Fact]
    public void TheCpcIdStaysInItsModule()
    {
        AssertZ88dkIdStaysInItsModule(nameof(Cpc), Cpc.PlatformId, nameof(RetroMachines.CpcId));
    }

    [Fact]
    public void TheSorcererIdStaysInItsModule()
    {
        AssertZ88dkIdStaysInItsModule(nameof(Sorcerer), Sorcerer.PlatformId, nameof(RetroMachines.SorcererId),
            "src/ClassicMacIde.Core/Platforms/Z88dk/SorcererMedia.cs");
    }

    [Fact]
    public void TheTrs80IdStaysInItsModule()
    {
        AssertZ88dkIdStaysInItsModule("Trs80", Trs80.PlatformId, nameof(RetroMachines.Trs80Id));
    }

    [Fact]
    public void TheOsborneIdStaysInItsModule()
    {
        AssertZ88dkIdStaysInItsModule(nameof(Osborne), Osborne.PlatformId, nameof(RetroMachines.OsborneId));
    }

    [Fact]
    public void TheCpmZ80IdStaysInItsModule()
    {
        AssertZ88dkComparisonsStayInModule(nameof(CpmZ80), CpmZ80.PlatformId);
    }

    [Fact]
    public void TheSpectrumIdStaysInItsModule()
    {
        AssertZ88dkComparisonsStayInModule(nameof(Spectrum), Spectrum.Id,
            nameof(ClassicComputers), nameof(ClassicComputers.SpectrumId));
    }

    [Fact]
    public void TheMsxIdStaysInItsModule()
    {
        AssertZ88dkComparisonsStayInModule(nameof(Msx), Msx.Id);
    }

    private static void AssertZ88dkComparisonsStayInModule(string module, string id, string? aliasOwner = null, string? alias = null)
    {
        AssertPlatformIdStaysInModule([$"src/ClassicMacIde.Core/Platforms/Source/{module}.cs"],
            expression => (IsPlatformId(expression, module, id, "PlatformId") ||
                aliasOwner is not null && IsPlatformId(expression, aliasOwner, id, alias)) &&
                expression.Parent is ConstantPatternSyntax or CaseSwitchLabelSyntax or
                    BinaryExpressionSyntax { RawKind: (int)SyntaxKind.EqualsExpression or (int)SyntaxKind.NotEqualsExpression });
    }

    private static void AssertZ88dkIdStaysInItsModule(string module, string id, string? alias = null, params string[] otherFiles)
    {
        AssertPlatformIdStaysInModule([$"src/ClassicMacIde.Core/Platforms/Source/{module}.cs", .. otherFiles],
            expression => IsPlatformId(expression, module, id, "PlatformId") ||
                alias is not null && IsPlatformId(expression, nameof(RetroMachines), id, alias),
            static (path, expression) => path == "src/ClassicMacIde.Core/Platforms/Source/RetroMachines.cs" &&
                expression.Parent is EqualsValueClauseSyntax { Parent: VariableDeclaratorSyntax } ||
                // A named constant that only says where an entry is listed: another module keeps its place before this one.
                expression is MemberAccessExpressionSyntax && !IsPlatformIdDispatch(expression));
    }

    private static bool IsPlatformId(ExpressionSyntax expression, string moduleName, string id, string? alias = null) =>
        expression is LiteralExpressionSyntax literal && literal.IsKind(SyntaxKind.StringLiteralExpression) &&
            string.Equals(literal.Token.ValueText, id, StringComparison.OrdinalIgnoreCase) ||
        expression is MemberAccessExpressionSyntax access && access.Expression.GetLastToken().ValueText == moduleName &&
            (access.Name.Identifier.ValueText == "Id" || access.Name.Identifier.ValueText == alias);

    private static void AssertPlatformIdStaysInModule(IReadOnlyList<string> moduleFiles, Func<ExpressionSyntax, bool> usesId,
        Func<string, ExpressionSyntax, bool>? isCompatibilityReference = null)
    {
        var root = RetroCompileTests.RepoRoot();
        string[] productionRoots = [Source(), Path.Combine(root, "tools"), Path.Combine(root, "platforms", "cpp", "tools", "generate")];
        var unexpected = new List<string>();

        foreach (var path in productionRoots.SelectMany(folder => Directory.EnumerateFiles(folder, "*.cs", SearchOption.AllDirectories))
                     .Where(path => !IsBuildOutput(path)))
        {
            var relative = Path.GetRelativePath(root, path).Replace('\\', '/');
            if (moduleFiles.Contains(relative, StringComparer.Ordinal)) continue;

            var tree = CSharpSyntaxTree.ParseText(File.ReadAllText(path), path: path);
            foreach (var expression in tree.GetRoot().DescendantNodes().OfType<ExpressionSyntax>().Where(usesId))
            {
                if (isCompatibilityReference?.Invoke(relative, expression) == true) continue;
                var line = expression.GetLocation().GetLineSpan().StartLinePosition.Line + 1;
                unexpected.Add($"{relative}:{line}");
            }
        }

        Assert.Empty(unexpected);
    }

    // Remove a pair as soon as either direction goes away.
    private static readonly (string From, string To)[] AllowedNamespaceCycles =
    [
        ("Core.Assets", "Core.Platforms.Source"),
        ("Core.Basic", "Core.Platforms.Source"),
        ("Core.Platforms", "Core.Platforms.Dos"),
        ("Core.Platforms", "Core.Platforms.Source"),
        ("Core.Platforms", "Core.Platforms.Source.Petwin"),
        ("Core.Platforms.Dos", "Core.Platforms.Source"),
        ("Core.Platforms.Source", "Core.Platforms.Source.Petwin"),
        ("Core.Platforms.Source", "Core.Platforms.Toolchains"),
        ("Core.Sound", "Core.Sound.Songs"),
    ];

    [Fact]
    public void CoreHasNoNewTwoWayNamespaceDependencies()
    {
        const string coreNamespace = "ClassicMacIde.Core";
        var trees = Directory.EnumerateFiles(Source("ClassicMacIde.Core"), "*.cs", SearchOption.AllDirectories)
            .Where(path => !IsBuildOutput(path))
            .Select(path => CSharpSyntaxTree.ParseText(File.ReadAllText(path), path: path));
        // Core enables the Microsoft.NET.Sdk implicit usings.
        var implicitUsings = CSharpSyntaxTree.ParseText("""
            global using System;
            global using System.Collections.Generic;
            global using System.IO;
            global using System.Linq;
            global using System.Net.Http;
            global using System.Threading;
            global using System.Threading.Tasks;
            """);
        var runtime = Path.GetDirectoryName(typeof(object).Assembly.Location);
        var references = ((string)AppContext.GetData("TRUSTED_PLATFORM_ASSEMBLIES")!).Split(Path.PathSeparator)
            .Where(path => Path.GetDirectoryName(path) == runtime)
            .Select(path => MetadataReference.CreateFromFile(path));
        var compilation = CSharpCompilation.Create("CoreArchitecture", trees.Append(implicitUsings), references,
            new CSharpCompilationOptions(OutputKind.DynamicallyLinkedLibrary));

        // The build already ran the regex source generator. Here only handwritten references form edges.
        Assert.Empty(compilation.GetDiagnostics().Where(diagnostic =>
            diagnostic.Severity == DiagnosticSeverity.Error && diagnostic.Id != "CS8795"));

        var edges = new Dictionary<(string From, string To), string>();
        foreach (var tree in compilation.SyntaxTrees)
        {
            var model = compilation.GetSemanticModel(tree);
            foreach (var node in tree.GetRoot().DescendantNodes())
            {
                if (node is not (SimpleNameSyntax or AttributeSyntax or ImplicitObjectCreationExpressionSyntax
                    or ConstructorInitializerSyntax)
                    || node.FirstAncestorOrSelf<BaseNamespaceDeclarationSyntax>() is not { } declaration
                    || node.FirstAncestorOrSelf<UsingDirectiveSyntax>() is not null)
                {
                    continue;
                }

                var symbol = model.GetSymbolInfo(node).Symbol;
                if (symbol is not (INamedTypeSymbol or IMethodSymbol or IFieldSymbol or IPropertySymbol or IEventSymbol)
                    || !SymbolEqualityComparer.Default.Equals(symbol.ContainingAssembly, compilation.Assembly)
                    || symbol.ContainingNamespace is not { } target
                    || model.GetDeclaredSymbol(declaration) is not { } origin
                    || SymbolEqualityComparer.Default.Equals(origin, target))
                {
                    continue;
                }

                var from = ShortName(origin.ToDisplayString());
                var to = ShortName(target.ToDisplayString());
                var line = node.GetLocation().GetLineSpan().StartLinePosition.Line + 1;
                edges.TryAdd((from, to), $"{Path.GetFileName(tree.FilePath)}:{line}");
            }
        }

        var cycles = edges.Keys.Where(edge =>
            string.CompareOrdinal(edge.From, edge.To) < 0 && edges.ContainsKey((edge.To, edge.From))).ToHashSet();
        var unexpected = cycles.Except(AllowedNamespaceCycles)
            .Select(edge => $"{edge.From} ↔ {edge.To} ({edges[edge]}, {edges[(edge.To, edge.From)]})")
            .Order(StringComparer.Ordinal);
        Assert.True(cycles.IsSubsetOf(AllowedNamespaceCycles),
            "New two-way Core namespace dependencies:\n" + string.Join('\n', unexpected));
        Assert.Empty(AllowedNamespaceCycles.Except(cycles));

        static string ShortName(string name) =>
            name == coreNamespace ? "Core" : name.StartsWith(coreNamespace + ".", StringComparison.Ordinal)
                ? name["ClassicMacIde.".Length..]
                : name;
    }

    private static string Source(string project = "") => Path.Combine(RetroCompileTests.RepoRoot(), "src", project);

    private static bool IsBuildOutput(string path) =>
        path.Split(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar).Any(part => part is "bin" or "obj");
}
