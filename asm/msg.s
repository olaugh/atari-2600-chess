; below the board: a message
BOARDX: lda #0 / sta GRP0 / sta GRP1 / sta GRP0 / sta PF2 / sta ENABL / sta ENAM0 / ldx #4
wx1: sta WSYNC / dex / bne wx1 / stx COLUBK
 lda msg / asl / bpl wx2 / lda #2 / bne wx4          ; $40: not a legal move
wx2: lda msg / cmp #3 / bcc wx4 / bit fr / bvc wx4 / cmp #4 / beq wx3 / lda side / eor hum / cmp #$40 / lda #6 / bcc wx4 / lda #5 / bne wx4
wx3: lda #7
wx4: tax / lda MCO,x / sta tmp / lda MLO,x / ldy MHI,x / ldx #0
wx5: sta pt,x / clc / adc #9 / sty pt+1,x / inx / inx / cpx #12 / bne wx5
 sta WSYNC / lda #0 / sta HMM0 / sta HMBL
 lda #XTX / ldx #0 / jsr mSETX / lda #XTX+8 / ldx #1 / jsr mSETX / sta WSYNC / sta HMOVE
 lda #3 / sta NUSIZ0 / sta NUSIZ1 / lda #1 / sta VDELP0 / lda tmp / sta COLUP0 / sta COLUP1
wx6: ldx #6
wx7: sta WSYNC / dex / bne wx7
 lda #8 / sta row / ldy #9 / lda (pt),y / sta GRP0 / sta WSYNC
TXT: lda (pt+2),y / sta GRP1 / lda (pt+4),y / sta GRP0 / lda (pt+6),y / sta t2 / lda (pt+8),y / tax / lda (pt+10),y / tay / lda t2 / nop / nop
 sta GRP1 / stx GRP0 / sty GRP1 / sta GRP0 / ldy row / lda (pt),y / sta GRP0 / dec row / bpl TXT
 lda #0 / sta GRP0 / sta GRP1 / sta GRP0 / sta GRP1 / sta VDELP0
 ldx #5
wx8: sta WSYNC / dex / bne wx8
 lda #2 / sta VBLANK / lda #OVER / sta TIM64T
wx9: lda INTIM / bne wx9 / jmp G_FR
mSETX: sta WSYNC / sec
msx1: sbc #15 / bcs msx1 / eor #7 / asl / asl / asl / asl / sta HMP0,x / sta RESP0,x / rts
