using ClassicMacIde.Core;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Dos;

/// <summary>Display and target profiles of the FreeRTOS-on-MS-DOS platform.</summary>
public static class FreeRTOSx86TargetProfiles
{
    /// <summary>The FreeRTOS profiles plus every graphics card PCem emulates (design-only until a runtime exists).</summary>
    public static IReadOnlyList<TargetProfile> Hardware => _hardware ??=
        Array.AsReadOnly(All.Concat(PcemVideoCards.CreateTargetProfiles(All)).ToArray());

    private static IReadOnlyList<TargetProfile>? _hardware;

    public static IReadOnlyList<TargetProfile> All { get; } =
        Array.AsReadOnly(
        new TargetProfile[]
        {
            new(
                "dos-8088-hercules",
                "DOS FreeRTOS — 8088 / Hercules LVGL 1-bpp (720 × 348)",
                MacArchitecture.Intel8088,
                720,
                348,
                DisplayColorMode.Monochrome,
                1,
                TargetVerificationState.Candidate,
                graphicsBackendId: "hercules",
                isFullScreen: true) { PlatformId = DosRetroPlatform.PlatformId },
            new(
                "dos-80386-vga",
                "DOS FreeRTOS — 80386 / VGA + VESA (planned, 16 colors)",
                MacArchitecture.Intel80386,
                640,
                480,
                DisplayColorMode.Color,
                4,
                TargetVerificationState.Candidate,
                graphicsBackendId: "vga",
                isFullScreen: true,
                buildSupported: false) { PlatformId = DosRetroPlatform.PlatformId },
            new(
                Source.HiResEditions.DosVga,
                "DOS — 80386 / VGA 640 × 480, 16 colours, high-resolution games",
                MacArchitecture.Intel80386,
                640,
                480,
                DisplayColorMode.Color,
                4,
                TargetVerificationState.Candidate,
                graphicsBackendId: "vga",
                isFullScreen: true,
                buildSupported: false) { PlatformId = DosRetroPlatform.PlatformId },
            new(
                Source.HiResEditions.DosCompaq,
                "DOS — Compaq Portable III / 386, amber plasma 640 × 400, 1-bit games and applications",
                MacArchitecture.Intel80386,
                640,
                400,
                DisplayColorMode.Monochrome,
                1,
                TargetVerificationState.Candidate,
                graphicsBackendId: "compaq",
                isFullScreen: true,
                buildSupported: false) { PlatformId = DosRetroPlatform.PlatformId },
            new(
                "dos-8088-cga-320-palette0",
                "DOS FreeRTOS — 8088 / CGA 320 × 200 (Palette 0)",
                MacArchitecture.Intel8088,
                320,
                200,
                DisplayColorMode.Color,
                2,
                TargetVerificationState.Candidate,
                graphicsBackendId: "cga",
                isFullScreen: true,
                buildSupported: false) { PlatformId = DosRetroPlatform.PlatformId },
            new(
                "dos-8088-cga-320-palette1",
                "DOS FreeRTOS — 8088 / CGA 320 × 200 (Palette 1)",
                MacArchitecture.Intel8088,
                320,
                200,
                DisplayColorMode.Color,
                2,
                TargetVerificationState.Candidate,
                graphicsBackendId: "cga",
                isFullScreen: true,
                buildSupported: false) { PlatformId = DosRetroPlatform.PlatformId },
            new(
                "dos-8088-cga-640",
                "DOS FreeRTOS — 8088 / CGA 640 × 200 (1-bpp)",
                MacArchitecture.Intel8088,
                640,
                200,
                DisplayColorMode.Monochrome,
                1,
                TargetVerificationState.Candidate,
                graphicsBackendId: "cga",
                isFullScreen: true,
                buildSupported: true) { PlatformId = DosRetroPlatform.PlatformId },
        });
}
