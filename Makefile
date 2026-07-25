


all: run

run:
	nasm src/boot/boot.asm -f bin -o build/boot.bin
	nasm src/kernel/kernel.asm -f bin -o build/kernel.bin
	gcc -g -o tools/fat tools/fat/fat.c
	cat build/boot.bin build/kernel.bin > drive.img
	qemu-system-x86_64 -drive format=raw,file=drive.img

mkdrive:
	qemu-img create -f raw drive.img 10M

clean:
	rm build/boot.bin
	rm build/kernel.bin
	rm build/os.bin
