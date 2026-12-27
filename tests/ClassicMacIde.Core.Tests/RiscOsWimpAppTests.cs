using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Tests;

/// <summary>The Wimp music program (Tracker and Tune Deck) and RetroLink agent of the Acorn platforms.</summary>
public sealed class RiscOsWimpAppTests : IDisposable
{
    private readonly DirectoryInfo _root = Directory.CreateTempSubdirectory("cms-wimpapps-");

    public void Dispose() => _root.Delete(recursive: true);

    private string Create(string platformId, string profileId, string templateId)
    {
        var path = Path.Combine(_root.FullName, "Player.cmideproj");
        GameWorkspace.CreateProject(DesignerPlatforms.For(platformId), templateId, TargetProfileCatalog.Find(profileId)!, path);
        return Path.Combine(_root.FullName, "src");
    }

    [Theory]
    [InlineData("archimedes", "arc-a3000")]
    [InlineData("archimedes", "arc-a440-vga")]
    [InlineData("riscpc", "riscpc-610")]
    [InlineData("riscpc", "riscpc-hires")]
    public void EveryAcornProfileOffersBothPrograms(string platformId, string profileId)
    {
        var offered = AcornTests.Templates(platformId, profileId).ToArray();

        Assert.Contains(RiscOsWimpApps.MusicTemplateId, offered);
        Assert.Contains(RiscOsWimpApps.RetroLinkTemplateId, offered);
    }

    [Theory]
    [InlineData("archimedes", "arc-a3000")]
    [InlineData("riscpc", "riscpc-hires")]
    public void TheMusicProjectHasThePlayerTheSongsAndTheSoundEditor(string platformId, string profileId)
    {
        var source = Create(platformId, profileId, RiscOsWimpApps.MusicTemplateId);

        foreach (var name in new[] { "main.c", "dosplayer.c", "wimp_songs.c", "riscos_tune.c", "desk_wimp.c", "riscos_wimp.c" })
            Assert.True(File.Exists(Path.Combine(source, name)), name);
        Assert.DoesNotContain("#include <dos.h>", File.ReadAllText(Path.Combine(source, "dosaudio.h")));
        var editors = EditorLayouts.Resolve(platformId, ProjectKind.SourceApplication, null, new EditorPrefs([], []),
            projectEditors: EditorLayouts.ProjectEditors(_root.FullName));
        Assert.Contains(EditorIds.Sound, editors.Ids);
        var songs = RiscOsWimpApps.SongFiles(_root.FullName);
        Assert.Equal(Math.Min(SoundExamples.All.Count, RiscOsWimpApps.MaxSongs), songs.Count);
        Assert.All(songs, song => Assert.True(song.Name.Length is > 0 and <= 8 && "CTS1"u8.SequenceEqual(song.Data.AsSpan(0, 4)), song.Name));
        // the player's buffers (FILE_ROOM in wimp_songs.c)
        Assert.All(songs, song => Assert.True(song.Data.Length < 96 * 1024, song.Name));
    }

    [Fact]
    public void SongsWithoutSamplesAreSmaller()
    {
        var example = SoundExamples.All.First(item => item.Kind == SoundExampleKind.Mod);
        var song = DosPanelsMusic.Song(example);

        Assert.True(DosTrackerProject.SongFileOf(song, samples: false).Length < DosTrackerProject.SongFileOf(song).Length);
    }

    [Fact]
    public void TheDiscHoldsTheSongsInTheApplication()
    {
        Create("riscpc", "riscpc-610", RiscOsWimpApps.MusicTemplateId);
        var image = Path.Combine(_root.FullName, "RunImage");
        File.WriteAllBytes(image, new byte[60_000]);
        var disc = Path.Combine(_root.FullName, "player.adf");

        AcornPackage.Write(image, _root.FullName, disc, "Player", true, new DateTime(2026, 1, 1),
            songs: RiscOsWimpApps.SongFiles(_root.FullName));

        Assert.NotEmpty(Directory.GetFiles(Path.Combine(_root.FullName, "!Player", "Songs"), "*,ffd"));
        Assert.Contains("Set CStudio$Dir <Obey$Dir>", File.ReadAllText(Path.Combine(_root.FullName, "!Player", "!Run,feb")));
        Assert.Equal(800 * 1024, new FileInfo(disc).Length);
    }

    [Theory]
    [InlineData("archimedes", "arc-a3000")]
    [InlineData("riscpc", "riscpc-610")]
    public void TheRetroLinkProjectCarriesTheAgentCore(string platformId, string profileId)
    {
        var source = Create(platformId, profileId, RiscOsWimpApps.RetroLinkTemplateId);

        foreach (var name in new[] { "main.c", "retrolink.c", "retrolink.h", "riscos_serial.c" })
            Assert.True(File.Exists(Path.Combine(source, name)), name);
        Assert.False(RiscOsWimpApps.IsMusicProject(source));
        // Window > RetroLink, the other end of the link
        Assert.Equal(PlatformCommandState.Shown, PlatformRelevance.StateOf(platformId, PlatformCommand.RetroLink));

        var plan = SourceBuildPlan.Create(platformId, profileId, "Player", _root.FullName, _root.FullName, _ => null);
        if (!plan.CanBuild) return; // no WSL on this machine
        Assert.Contains("retrolink.o", plan.Steps.Single().Arguments[^1]);
    }
}
