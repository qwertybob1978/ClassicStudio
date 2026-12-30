; ClassicStudio BBC Micro start-up code for cc65 (linked with none.lib).
.export   __STARTUP__ : absolute = 1
.export   _exit
.import   _main, zerobss, initlib, donelib
.import   __STACKSTART__
.include  "zeropage.inc"

.segment  "STARTUP"

        lda     #<__STACKSTART__
        sta     c_sp
        lda     #>__STACKSTART__
        sta     c_sp+1
        jsr     zerobss
        jsr     initlib
        jsr     _main
_exit:  jsr     donelib
        rts
