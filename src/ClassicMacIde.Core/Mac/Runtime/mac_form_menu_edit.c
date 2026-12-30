/* Applies an Edit menu command (3 Cut, 4 Copy, 5 Paste, 6 Clear) to the dialog's active text field. */
static void MacStudioDialogCopy(TEHandle text)
{
    long start = (*text)->selStart;
    long end = (*text)->selEnd;
    if (end <= start)
        return;
    HLock((*text)->hText);
    if (ZeroScrap() == noErr)
        PutScrap(end - start, 'TEXT', *(*text)->hText + start);
    HUnlock((*text)->hText);
}

static void MacStudioDialogEdit(DialogPtr dialog, short command)
{
    TEHandle text = ((DialogPeek)dialog)->textH;
    if (text == NULL)
        return;
    switch (command)
    {
        case 3:
            MacStudioDialogCopy(text);
            TEDelete(text);
            break;
        case 4:
            MacStudioDialogCopy(text);
            break;
        case 5:
        {
            long offset;
            Handle scrap = NewHandle(0);
            long length;
            if (scrap == NULL)
                break;
            length = GetScrap(scrap, 'TEXT', &offset);
            if (length > 0)
            {
                HLock(scrap);
                TEDelete(text);
                TEInsert(*scrap, length, text);
                HUnlock(scrap);
            }
            DisposeHandle(scrap);
            break;
        }
        case 6:
            TEDelete(text);
            break;
        default:
            break;
    }
}

