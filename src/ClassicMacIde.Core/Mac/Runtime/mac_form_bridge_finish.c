static void BridgeFinish(void)
{
    if (gTelemetryFile >= 0)
    {
        BridgeWriteRaw("DONE\r");
        FSClose(gTelemetryFile);
        gTelemetryFile = -1;
        FlushVol(0, gTelemetryVolumeRefNum);
    }
}
