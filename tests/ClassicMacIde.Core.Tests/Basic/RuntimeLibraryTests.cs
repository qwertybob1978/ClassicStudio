using ClassicMacIde.Core.Basic;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Tests.Basic;

/// <summary>The C libraries under RetroBASIC, called from C, and what BASIC programs see of them.</summary>
public sealed class RuntimeLibraryTests
{
    /// <summary>A console backend for the tests: its clock changes only after many reads, and it counts scrolls.</summary>
    private const string FakeConsole = """
        #include <stdio.h>
        #include "retro_console_hw.h"

        static unsigned long reads;
        static int scrolls;
        #ifdef NO_CLOCK
        const unsigned char rcon_hw_clock = 0;
        #else
        const unsigned char rcon_hw_clock = 1;
        #endif

        void rcon_hw_open(void) {}
        void rcon_hw_close(unsigned char column, unsigned char row) { (void)column; (void)row; }
        unsigned char rcon_hw_columns(void) { return 80; }
        unsigned char rcon_hw_rows(void) { return 25; }
        void rcon_hw_put(unsigned char column, unsigned char row, char c) { (void)column; (void)row; (void)c; }
        void rcon_hw_newline(unsigned char from_row) { if (from_row >= 24) ++scrolls; }
        void rcon_hw_locate(unsigned char column, unsigned char row) { (void)column; (void)row; }
        void rcon_hw_cursor(unsigned char column, unsigned char row, unsigned char visible)
        { (void)column; (void)row; (void)visible; }
        void rcon_hw_clear(void) {}
        void rcon_hw_color(unsigned char foreground, unsigned char background) { (void)foreground; (void)background; }
        int rcon_hw_key(void) { return 0; }
        /* The first second ends at the 200000th read, far later than 60000 keyboard polls. */
        unsigned int rcon_hw_seconds(void) { return rcon_hw_clock && ++reads >= 200000ul; }
        unsigned int rcon_hw_entropy(void) { return 1; }
        void rcon_hw_beep(void) {}

        int main(void)
        {
            int column;
            rcon_open();
            rcon_sleep(1);
            printf("slept until the second ended: %d\n", reads >= 200000ul);
            rcon_locate(0, 24);
            for (column = 0; column < 80; ++column) rcon_put('x');
            printf("scrolls after the last column: %d\n", scrolls);
            rcon_put('y');
            printf("scrolls after one more: %d\n", scrolls);
            return 0;
        }
        """;

    private const string FileProgram = """
        #include <stdio.h>
        #include "retro_file.h"

        static char text[8];

        static void item(void)
        {
            int result = rfile_read_item(1, text, (int)sizeof text);
            printf("%d [%s]\n", result, text);
        }

        int main(void)
        {
            rfile_open(1, "items.txt", RFILE_OUTPUT);
            rfile_write_quoted(1, "a \"b\" c");
            rfile_write(1, ",");
            rfile_write_quoted(1, "");
            rfile_write(1, ",\"x\" junk,12345678,ok\n");
            rfile_write(1, "a long line\nshort\n");
            rfile_close(1);
            rfile_open(1, "items.txt", RFILE_INPUT);
            item();
            item();
            item();
            item();
            item();
            printf("%d [%s]\n", rfile_read_line(1, text, (int)sizeof text), text);
            printf("%d [%s]\n", rfile_read_line(1, text, (int)sizeof text), text);
            rfile_close(1);
            return 0;
        }
        """;

    private static string RunC(IReadOnlyList<string> runtime, string program, params string[] defines)
    {
        var directory = Directory.CreateTempSubdirectory("retrobasic-c-").FullName;
        using var cleanup = BasicTestTools.Cleanup(directory);
        foreach (var name in runtime) File.WriteAllText(Path.Combine(directory, name), BasicBuild.ReadRuntimeFile(name));
        File.WriteAllText(Path.Combine(directory, "test.c"), program);
        var exe = Path.Combine(directory, "test.exe");
        var environment = new Dictionary<string, string>
        {
            ["PATH"] = Path.GetDirectoryName(BasicTestTools.Gcc) + Path.PathSeparator + Environment.GetEnvironmentVariable("PATH"),
        };
        var sources = runtime.Where(name => name.EndsWith(".c", StringComparison.Ordinal));
        var compile = new ToolCommand(BasicTestTools.Gcc!,
            ["-std=c89", "-pedantic", "-Wall", "-Wextra", "-Werror", .. defines, "-o", exe, "test.c", .. sources],
            directory, environment);
        var (code, output) = BasicBuildRunner.Run(compile, TimeSpan.FromMinutes(3));
        Assert.True(code == 0, output);
        var (exit, result) = BasicBuildRunner.Run(new ToolCommand(exe, [], directory, environment), TimeSpan.FromSeconds(120));
        Assert.True(exit == 0, result);
        return result.Replace("\r", "");
    }

    private static readonly string[] Console =
        ["retro_console.h", "retro_console_hw.h", "retro_console.c", "retro_console_input.c", "retro_console_time.c"];

    [BasicFact(BasicHost.Gcc)]
    public void SleepWaitsForTheClockAndALineWrapsOnlyWithTheNextCharacter() => Assert.Equal(
        "slept until the second ended: 1\nscrolls after the last column: 0\nscrolls after one more: 1\n",
        RunC(Console, FakeConsole));

    [BasicFact(BasicHost.Gcc)]
    public void SleepDoesNotHangWithoutAClock() => Assert.StartsWith(
        "slept until the second ended: 0\n", RunC(Console, FakeConsole, "-DNO_CLOCK"));

    [BasicFact(BasicHost.Gcc)]
    public void FilesKeepQuotesAndReportWhatDoesNotFit() => Assert.Equal(
        "0 [a \"b\" c]\n0 []\n13 [x]\n15 [1234567]\n0 [ok]\n15 [a long ]\n0 [short]\n",
        RunC(["retro_file.h", "retro_file.c"], FileProgram));

    private static BasicRun Run(string program)
    {
        var directory = BasicTestTools.NewProject(program);
        using var cleanup = BasicTestTools.Cleanup(directory);
        return BasicTestTools.Run(BasicHost.Gcc, directory);
    }

    /// <summary>Writes one line to a file and reads it with the given statements.</summary>
    private static BasicRun Read(string written, string read) => Run(
        $"OPEN \"t.txt\" FOR OUTPUT AS #1\n{written}\nCLOSE\nOPEN \"t.txt\" FOR INPUT AS #1\n{read}\n");

    [BasicTheory(BasicHost.Gcc)]
    [InlineData("PRINT #1, \"abc\"", "INPUT #1, n", 13)]
    [InlineData("PRINT #1, \"40000\"", "INPUT #1, n", 13)]
    [InlineData("PRINT #1, \"-\"", "INPUT #1, n", 13)]
    [InlineData("PRINT #1, \"&H10000\"", "INPUT #1, n", 13)]
    [InlineData("PRINT #1, \"1 2\"", "INPUT #1, n", 13)]
    [InlineData("PRINT #1, \"00000000000000000000000000000000001\"", "INPUT #1, n", 13)]
    [InlineData("PRINT #1, \"300\"", "DIM b AS BYTE\nINPUT #1, b", 6)]
    [InlineData("WRITE #1, \"abcde\"", "DIM s$ AS STRING * 4\nINPUT #1, s$", 15)]
    [InlineData("PRINT #1, \"abcde\"", "DIM s$ AS STRING * 4\nLINE INPUT #1, s$", 15)]
    public void AFileValueThatDoesNotFitStopsTheProgram(string written, string read, int error)
    {
        var run = Read(written, read);

        Assert.Equal(1, run.ExitCode);
        Assert.StartsWith($"Error {error} in line", run.Output);
    }

    [BasicFact(BasicHost.Gcc)]
    public void WhatPrintAndWriteWroteIsReadBack()
    {
        var run = Read("q$ = CHR$(34)\nWRITE #1, q$ + \"a\" + q$ + \", b\" + q$, -32768\nPRINT #1, 5\nPRINT #1,",
            "INPUT #1, s$, n\nPRINT s$; n\nINPUT #1, n\nPRINT n\nLINE INPUT #1, s$\nPRINT LEN(s$)");

        Assert.Equal("\"a\", b\"-32768 \n 5 \n 0 \n", run.Output);
    }

    [BasicFact(BasicHost.Gcc)]
    public void AFileNumberMayBeHexadecimalOrSigned()
    {
        var run = Read("PRINT #1, \"&Hffff,+7,-32768,32767  \"", "INPUT #1, a, b, c, d\nPRINT a; b; c; d");

        Assert.Equal("-1  7 -32768  32767 \n", run.Output);
    }

    [BasicFact(BasicHost.Gcc)]
    public void TheReferenceExampleOfStaticCountsToThree()
    {
        var entry = ReferenceTopics.Markdown.Replace("\r", "").Split("### STATIC\n")[1];
        var example = entry.Split("```basic\n")[1].Split("```")[0];

        Assert.Equal(" 1 \n 2 \n 3 \n", Run(example).Output);
    }
}
