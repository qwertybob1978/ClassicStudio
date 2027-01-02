static pascal void DrawProgressBar/*@ITEM@*/(DialogPtr dialog, short item)
{
    short itemType;
    Handle itemHandle;
    Rect bounds;
    Rect fillBounds;
    GrafPtr previousPort;
    GetDialogItem(dialog, item, &itemType, &itemHandle, &bounds);
    (void)itemType;
    (void)itemHandle;
    GetPort(&previousPort);
    SetPort((GrafPtr)dialog);
    PenNormal();
    ForeColor(blackColor);
    EraseRect(&bounds);
    FrameRect(&bounds);
    fillBounds = bounds;
    fillBounds.left++;
    fillBounds.top++;
    fillBounds.right--;
    fillBounds.bottom--;
    if (fillBounds.right > fillBounds.left && fillBounds.bottom > fillBounds.top)
    {
        fillBounds.right = (short)(fillBounds.left + (long)(fillBounds.right - fillBounds.left) * gProgressValue/*@ITEM@*/ / 100);
        if (fillBounds.right > fillBounds.left)
            PaintRect(&fillBounds);
    }
    SetPort(previousPort);
}

