; Generated cartridge loader: fills the REU, copies the program to RAM and starts it.
.setcpu "6502"
source = $FB
destination = $FD
MMU = $FF00
BANKREG = $DE00
.segment "CODE"
image:
    jmp cold
    jmp cold
    .byte $FF, $43, $42, $4D      ; id, "CBM"
cold:
    sei
    ldx #0
:   lda stage_load,x             ; two pages: the tape buffer and the RS-232 input buffer
    sta $0B00,x
    lda stage_load + $100,x
    sta $0C00,x
    inx
    bne :-
    jmp $0B00
stage_load:
.org $0B00
stage:
    sei
    cld
    lda #$0A                       ; external function ROM at $8000, KERNAL and I/O
    sta MMU
    lda #$55
    sta $DF04
    lda #$AA
    sta $DF05
    lda $DF04
    cmp #$55
    beq :+
    jmp noreu
:
    lda $DF05
    cmp #$AA
    beq :+
    jmp noreu
:
    ; data: one DMA per 16 KB bank, straight from the cartridge
    ldx #0
dataloop:
    stx BANKREG
    inx
    stx BANKREG
    dex
    lda #$00
    sta $DF02
    sta $DF04
    sta $DF07
    sta $DF09
    sta $DF0A
    lda #$80
    sta $DF03
    lda reumiddle,x
    sta $DF05
    lda reuhigh,x
    sta $DF06
    lda #$40
    sta $DF08
    lda #$90                       ; execute at once: C128 to REU
    sta $DF01
    inx
    cpx #/*@DATA_BANKS@*/
    beq datadone
    jmp dataloop
datadone:
    ; program: byte copy from the banks that follow to $1C01
    lda #/*@PROGRAM_BANK@*/
    sta bank
    sta BANKREG
    lda #$00
    sta source
    lda #$80
    sta source + 1
    lda #$01
    sta destination
    lda #$1C
    sta destination + 1
    ldy #0
copy:
    lda (source),y
    sta (destination),y
    inc destination
    bne :+
    inc destination + 1
:   inc source
    bne :+
    inc source + 1
    lda source + 1
    cmp #$C0
    bne :+
    inc bank
    lda bank
    sta BANKREG
    lda #$80
    sta source + 1
:   lda remaining
    bne :+
    dec remaining + 1
:   dec remaining
    lda remaining
    ora remaining + 1
    beq copied
    jmp copy
copied:
    lda #0
    sta BANKREG
    sta MMU                        ; the standard configuration BASIC runs in
    cli
    jsr $1C0D                      ; the cc65 entry point
    jmp ($0A00)                    ; BASIC warm start
noreu:
    lda #0
    sta MMU
    cli
    jsr message
    jsr $FF5F                      ; SWAPPER: the same text on the other screen
    jsr message
forever:
    jmp forever
message:
    ldx #0
:   lda text,x
    beq :+
    jsr $FFD2
    inx
    bne :-
:   rts
text:
    .byte 147, 13, "REU REQUIRED - ATTACH A 16 MB REU", 13, 0
reumiddle:
    .byte /*@REU_MIDDLE@*/
reuhigh:
    .byte /*@REU_HIGH@*/
bank:
    .byte 0
remaining:
    .word program_end - program
stage_end:
.reloc
    .assert stage_end - stage <= 512, error, "loader stage too large"
    .res /*@BANK_SIZE@*/ - (* - image), $FF
