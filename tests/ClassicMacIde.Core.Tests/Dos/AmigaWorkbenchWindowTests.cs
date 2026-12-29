using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Tests.Dos;

/// <summary>The programs that exist only as Workbench windows: the tracker and music player, and RetroLink.</summary>
public sealed class AmigaWorkbenchWindowTests
{
    private static readonly SourceRetroPlatform Platform = SourceRetroPlatform.CreateAmiga();

    private static TargetProfile Profile(string id) => Platform.TargetProfiles.Single(item => item.Id == id);

    private static IReadOnlyList<string> Offered(string hardwareId)
    {
        var version = Platform.Versions.Single(item => item.Hardware.Any(hardware => hardware.Id == hardwareId));
        var hardware = version.Hardware.Single(item => item.Id == hardwareId);
        return Platform.GetSoftwareTypes(hardware).SelectMany(type => Platform.GetTemplates(version, hardware, type))
            .Select(template => template.Id).ToArray();
    }

    private static string Repository()
    {
        var directory = new DirectoryInfo(AppContext.BaseDirectory);
        while (directory is not null && !File.Exists(Path.Combine(directory.FullName, "ClassicMacIde.slnx"))) directory = directory.Parent;
        return directory!.FullName;
    }

    [Theory]
    [InlineData(AmigaWorkbench.A500)]
    [InlineData(AmigaWorkbench.A1200)]
    [InlineData(AmigaWorkbench.A1200Hires)]
    public void WizardOffersTheWindowsOnEveryWorkbenchProfile(string profileId)
    {
        var offered = Offered(profileId);
        Assert.Contains(AmigaWorkbench.TrackerTemplateId, offered);
        Assert.Contains(AmigaWorkbench.RetroLinkTemplateId, offered);
        Assert.DoesNotContain(ModTrackerProject.TemplateId, offered);
    }

    [Theory]
    [InlineData("amiga-500")]
    [InlineData("amiga-1200")]
    public void FullScreenProfilesDoNotOfferThem(string profileId)
    {
        var offered = Offered(profileId);
        Assert.DoesNotContain(AmigaWorkbench.TrackerTemplateId, offered);
        Assert.DoesNotContain(AmigaWorkbench.RetroLinkTemplateId, offered);
    }

    [Fact]
    public void TheTrackerProjectIsASoundProjectWithAPlaylist()
    {
        var directory = Directory.CreateTempSubdirectory("cms-wbtracker-").FullName;
        try
        {
            var file = GameWorkspace.CreateProject(Platform, AmigaWorkbench.TrackerTemplateId, Profile(AmigaWorkbench.A500),
                Path.Combine(directory, "tune.cmideproj"));
            var project = StudioProjectSerializer.Load(Path.Combine(directory, "tune.cmideproj"), Platform.CreateWidgetRegistry());
            Platform.WriteGeneratedSources(project, directory);

            var source = Path.Combine(directory, "src");
            Assert.True(File.Exists(Path.Combine(source, "song_data.h")));
            Assert.True(File.Exists(Path.Combine(source, "retro_wb.c")));
            Assert.Equal(ModTrackerProject.SongModules.Count, Directory.GetFiles(Path.Combine(directory, "build", "songs"), "*.mod").Length);
            Assert.Equal(ProjectKind.Sound, EditorLayouts.KindOf(directory, "src", "amiga"));
            Assert.True(EditorLayouts.Defaults("amiga", ProjectKind.Sound, null, AmigaWorkbench.A500).Has(EditorIds.Sound));
        }
        finally
        {
            Directory.Delete(directory, recursive: true);
        }
    }

    [Fact]
    public void TheRetroLinkProjectCarriesTheAgentCore()
    {
        var files = Platform.CreateProject(AmigaWorkbench.RetroLinkTemplateId, "Link", Profile(AmigaWorkbench.A1200)).SourceFiles;
        Assert.Equal(["main.c", "retro_wb.c", "retro_wb.h", "retrolink.c", "retrolink.h"], files.Keys.Order(StringComparer.Ordinal));
        Assert.Contains("void rl_agent_feed(", files["retrolink.c"]);
        Assert.Contains("rwb_open", files["main.c"]);
        Assert.DoesNotContain("#define RL_MAX_PAYLOAD 128", files["retrolink.h"]);
        var small = Platform.CreateProject(AmigaWorkbench.RetroLinkTemplateId, "Link", Profile(AmigaWorkbench.A500)).SourceFiles;
        Assert.Contains("#define RL_MAX_PAYLOAD 128", small["retrolink.h"]);
        Assert.Contains("#define RL_START_SPEED 4", small["main.c"]);
    }

    [Theory]
    [InlineData(AmigaWorkbench.A500, AmigaWorkbench.TrackerTemplateId)]
    [InlineData(AmigaWorkbench.A1200, AmigaWorkbench.TrackerTemplateId)]
    [InlineData(AmigaWorkbench.A1200Hires, AmigaWorkbench.TrackerTemplateId)]
    [InlineData(AmigaWorkbench.A500, AmigaWorkbench.RetroLinkTemplateId)]
    [InlineData(AmigaWorkbench.A1200, AmigaWorkbench.RetroLinkTemplateId)]
    public void TheCompilerBuildsTheWindows(string profileId, string templateId)
    {
        if (AmigaGccToolchain.Locate() is null) return;
        var keep = Environment.GetEnvironmentVariable("CMS_AMIGA_WINDOWS_OUT");       // to run the result by hand
        var directory = keep is null
            ? Directory.CreateTempSubdirectory("cms-wbwindow-").FullName
            : Directory.CreateDirectory(Path.Combine(keep, profileId + "-" + templateId)).FullName;
        try
        {
            var file = Path.Combine(directory, "program.cmideproj");
            GameWorkspace.CreateProject(Platform, templateId, Profile(profileId), file);
            Platform.WriteGeneratedSources(StudioProjectSerializer.Load(file, Platform.CreateWidgetRegistry()), directory);
            var plan = SourceBuildPlan.Create("amiga", profileId, "program", directory, Repository());
            Assert.Empty(plan.Missing);
            Directory.CreateDirectory(Path.Combine(directory, "build"));
            foreach (var step in plan.Steps)
            {
                var start = new System.Diagnostics.ProcessStartInfo(step.FileName)
                {
                    WorkingDirectory = step.WorkingDirectory,
                    CreateNoWindow = true,
                    RedirectStandardError = true,
                };
                foreach (var argument in step.Arguments) start.ArgumentList.Add(argument);
                using var process = System.Diagnostics.Process.Start(start)!;
                var errors = process.StandardError.ReadToEnd();
                process.WaitForExit();
                Assert.True(process.ExitCode == 0, errors);
                if (keep is not null) File.WriteAllText(Path.Combine(directory, "build", "compiler.txt"), errors);
            }

            Assert.True(new FileInfo(plan.ProgramPath).Length > 1000);
            if (keep is not null)
            {
                // The WinUAE configuration and the floppy of Build & Run, to start by hand.
                EmulatorRunners.For(Profile(profileId))!.CreateLaunch("winuae.exe", new EmulatorRunRequest(directory, plan.ProgramPath, Profile(profileId)));
                ProjectDiskImage.Create("amiga", plan.ProgramPath).Save(Path.Combine(directory, "build", "program.adf"));
            }
        }
        finally
        {
            // WSL can hold the compiler's folder for a while after it has exited; a leftover temporary folder is harmless.
            try { if (keep is null) Directory.Delete(directory, recursive: true); }
            catch (IOException) { }
        }
    }
}
