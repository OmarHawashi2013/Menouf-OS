#include <stdio.h>


typedef struct {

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

	
} BootSector ;


int main(int argc, char** argv) {

	if (argc < 3) {
		print("write it good man.", argv[0]);
		return -1;
	}



	FILE* disk = open(argv[1], "rb");



	return 0;
}
