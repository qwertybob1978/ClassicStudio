short MacStudioAlertShow/*@ID@*/(const char *message)
{
    Str255 text;
    size_t length;
    short item;
    if (message == NULL)
        message = "/*@MESSAGE@*/";
    /* An automated Build & Test run answers the default button instead of waiting for a person. */
    if (gTestSession)
        return 1;
    length = strlen(message);
    if (length > 255)
        length = 255;
    text[0] = (unsigned char)length;
    memcpy(text + 1, message, length);
    ParamText(text, "\p", "\p", "\p");
/*@SHOW_ALERT@*/    return item;
}

