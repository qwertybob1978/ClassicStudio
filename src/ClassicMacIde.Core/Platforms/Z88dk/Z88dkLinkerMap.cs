namespace ClassicMacIde.Core.Platforms.Z88dk;

internal static class Z88dkLinkerMap
{
    internal static void CheckSize(IEnumerable<string> lines, int memoryTop, string machine, IFormatProvider formatProvider)
    {
        foreach (var line in lines)
        {
            if (!line.StartsWith("__BSS_END_tail ", StringComparison.Ordinal))
            {
                continue;
            }

            var end = Convert.ToInt32(line.Split('$')[1].Split(' ', ';')[0], 16);
            if (end > memoryTop)
            {
                throw new InvalidDataException(string.Create(formatProvider,
                    $"The program needs {end - memoryTop} bytes more than {machine} has free."));
            }

            return;
        }
    }
}
