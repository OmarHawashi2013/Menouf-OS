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

read_disk_error:
	mov si, fail_disk
	call puts
	jmp wait_key_and_reboot

wait_key_and_reboot:
	mov ah, 0
	int 0x16
	jmp 0xfff0:0

.read_disk_halt:
	cli
	hlt



main:

	xor ax, ax
	mov ds, ax
	mov es, ax



	mov ss, ax
	mov sp, 0x7c00


	mov si, hello
	call puts
	


	mov [ebr_dn], dl
	
	mov ax, 1
	mov cl, 1
	mov bx, 0x7e00
	call read_disk


	

	hlt

.halt:
	jmp .halt




lba_to_chs:
	push ax
	push dx

	xor dx, dx
	div word [bdb_spt]
	
	inc dx
	mov cx, dx
	
	xor dx, dx
	div word [bdb_heads]

	mov dh, dl
	mov ch, al
	shl ah, 6
	or cl, ah

	pop ax
	mov dl, al
	pop ax
	ret


read_disk:

	push ax
	push bx
	push cx
	push dx
	push di

	push cx
	call lba_to_chs
	pop ax

	mov ah, 0x02
	mov di, 3

.retry:
	pusha
	stc
	int 0x13
	jnc disk_done
	popa
	call disk_reset

	dec di
	test di, di

	jnz .retry

fail:
	jmp read_disk_error


disk_done:
	popa

	push di
	push dx
	push cx
	push bx
	push ax

	ret



disk_reset:
	pusha
	mov ah, 0
	int 0x13
	jc read_disk_error
	popa
	ret



hello: db "Welecome to Menouf OS.", endl, 0
fail_disk: db "Failed To Read The disk", endl, 0



times 510 - ($ - $$) db 0
dw 0xaa55
