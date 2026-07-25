


all: run

run:
	nasm src/boot/boot.asm -f bin -o build/boot.bin
	nasm src/kernel/kernel.asm -f bin -o build/kernel.bin
	cat build/boot.bin build/kernel.bin > build/os.bin
	qemu-system-x86_64 -drive format=raw,file=build/os.bin


clean:
	rm build/boot.bin
	rm build/kernel.bin
	rm build/os.bin
