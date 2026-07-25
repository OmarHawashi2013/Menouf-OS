[org 0x7c00]
[bits 16]

%define endl 0x0d, 0x0a

; fat12 header

jmp short start
nop

bdb_oem: db "MSWIN4.1"
bdb_bps: dw 512
bdb_nopc: db 1
bdb_rs: dw 1
bdb_fc: db 2
bdb_dec: dw 0x0e0
bdb_ts: dw 2880
bdb_mdt: db 0x0f0
bdb_spf: dw 9
bdb_spt: dw 18
bdb_heads: dw 2
bdb_hs: dd 0
bdb_lsc: dd 0

ebr_dn: db 0
		db 0
ebr_s: db 0x29
ebr_vi: db 0x12, 0x34, 0x56, 0x78
ebr_vl: db "MENOFIA OS!"
ebr_si: db "FAT12   "


; fat12 header


start:
	jmp main


puts:
	push si
	push ax


.loop:
	lodsb
	or al, al
	jz .done

	mov ah, 0x0e
	int 0x10

	jmp .loop


.done:
	pop ax
	pop si
	ret



main:

	xor ax, ax
	mov ds, ax
	mov es, ax



	mov ss, ax
	mov sp, 0x7c00



	mov si, hello
	call puts


	hlt

.halt:
	jmp .halt



hello: db "Welecome to Menouf OS.", endl, 0



times 510 - ($ - $$) db 0
dw 0xaa55
