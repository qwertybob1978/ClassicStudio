int MacStudioRunForm(void)
{
    int formRunning = 1;
    int bridgeStarted = 0;
    InitGraf(&qd.thePort);
    InitFonts();
    InitWindows();
    InitMenus();
/*@MENUS@*/    TEInit();
    InitDialogs(NULL);
    InitCursor();

    DialogPtr dialog = GetNewDialog(/*@DIALOG_ID@*/, NULL, (WindowPtr)-1);
    if (dialog == NULL)
    {
        BridgeWriteError("FORM_RESOURCE", "Could not create the form dialog");
        BridgeFinish();
        return 1;
    }
    gDesignerDialog = dialog;
    ShowWindow((WindowPtr)dialog);
    bridgeStarted = BridgeStart();

/*@INITIALIZATION@*/    MacStudioFormDidLoad((/*@FORM_TYPE@*/)dialog);
    if (bridgeStarted)
        BridgeWriteMetadata();
    if (bridgeStarted && BridgeProcessRequest())
    {
        BridgeFinish();
        if (gTestSession)
        {
            DrawTestCompletionMarker(dialog);
            EventRecord event;
            while (1)
                WaitNextEvent(everyEvent, &event, 30, NULL);
        }
        CleanupDesignerWidgets(dialog);
        DisposeDialog(dialog);
        return (gTestFailed || gTelemetryFailed) ? 1 : 0;
    }

    EventRecord event;
    short item = 0;
    while (formRunning)
    {
        short clickedItemType;
        Handle clickedItemHandle;
        Rect clickedItemBounds;
        Boolean clickedControl = false;
        item = 0;
/*@POLL@*//*@EVENTS@*/        if (IsDialogEvent(&event))
            DialogSelect(&event, &dialog, &item);
        if (item > 0)
        {
            GetDialogItem(dialog, item, &clickedItemType, &clickedItemHandle, &clickedItemBounds);
            clickedControl = (clickedItemType & ctrlItem) != 0;
        }
        if (item > 0)
            ApplyRadioGroupSelection(item);
        if (event.what == mouseDown && !clickedControl)
        {
            Point where = event.where;
            SetPort((GrafPtr)dialog);
            GlobalToLocal(&where);
/*@WIDGET_EVENTS@*/        }
        if (item <= 0)
            continue;
        const char *controlId = BridgeControlId(item);
        int result = HandleDesignerControl(item);
        if (result == 0)
            DispatchUserControlEvent(dialog, item);
        ApplyRadioGroupSelection(item);
        if (*controlId != '\0')
        {
            BridgeWriteEvent("CLICK", controlId, result == 0 ? "HANDLED" : "UNHANDLED");
        }
        else
        {
            BridgeWriteError("UNKNOWN_CONTROL", "Dialog returned an unknown item number");
        }
        switch (item)
        {
/*@TEST_INTERACTIONS@*/            default:
                break;
        }
    }
    CleanupDesignerWidgets(dialog);
    DisposeDialog(dialog);
    BridgeFinish();
    return (gTestFailed || gTelemetryFailed || !bridgeStarted) ? 1 : 0;
}

