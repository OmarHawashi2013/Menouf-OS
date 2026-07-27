



all: run


run:
	mkdir -p build
	
	nasm src/boot/boot.asm -f bin -o build/boot.bin
	nasm src/kernel/kernel.asm -f bin -o build/kernel.bin
	
	dd if=/dev/zero of=drive.img bs=1024 count=1440
	mkfs.vfat -F 12 drive.img
	
	dd if=build/boot.bin of=drive.img conv=notrunc bs=1 count=3
	
	dd if=build/boot.bin of=drive.img conv=notrunc bs=1 skip=90 seek=90 count=422
	
	echo "Hello from Menouf OS on the Main Drive!" > build/test.txt
	mcopy -i drive.img build/kernel.bin ::KERNEL.BIN
	mcopy -i drive.img build/test.txt ::TEST.TXT
	
	qemu-system-x86_64 -drive format=raw,file=drive.img




fat:
	gcc tools/fat/fat.c -g -o fat
	./fat drive.img "TEST    TXT"



clean:
	rm -f build/boot.bin build/kernel.bin build/test.txt fat drive.img
