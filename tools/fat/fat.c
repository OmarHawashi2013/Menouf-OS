#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

//typedef uint8_t bool;
#define true 1
#define false 0

typedef struct 
{
    uint8_t BootJumpInstruction[3];
    uint8_t OemIdentifier[8];
    uint16_t BytesPerSector;
    uint8_t SectorsPerCluster;
    uint16_t ReservedSectors;
    uint8_t FatCount;
    uint16_t DirEntryCount;
    uint16_t TotalSectors;
    uint8_t MediaDescriptorType;
    uint16_t SectorsPerFat;
    uint16_t SectorsPerTrack;
    uint16_t Heads;
    uint32_t HiddenSectors;
    uint32_t LargeSectorCount;

    // extended boot record
    uint8_t DriveNumber;
    uint8_t _Reserved;
    uint8_t Signature;
    uint32_t VolumeId;          // serial number, value doesn't matter
    uint8_t VolumeLabel[11];    // 11 bytes, padded with spaces
    uint8_t SystemId[8];

    // ... we don't care about code ...

} __attribute__((packed)) BootSector;

typedef struct 
{
    uint8_t Name[11];
    uint8_t Attributes;
    uint8_t _Reserved;
    uint8_t CreatedTimeTenths;
    uint16_t CreatedTime;
    uint16_t CreatedDate;
    uint16_t AccessedDate;
    uint16_t FirstClusterHigh;
    uint16_t ModifiedTime;
    uint16_t ModifiedDate;
    uint16_t FirstClusterLow;
    uint32_t Size;
} __attribute__((packed)) DirectoryEntry;


BootSector g_BootSector;
uint8_t* g_Fat = NULL;
DirectoryEntry* g_RootDirectory = NULL;
uint32_t g_RootDirectoryEnd;


bool readBootSector(FILE* disk)
{
    return fread(&g_BootSector, sizeof(g_BootSector), 1, disk) > 0;
}

bool readSectors(FILE* disk, uint32_t lba, uint32_t count, void* bufferOut)
{
    bool ok = true;
    ok = ok && (fseek(disk, lba * g_BootSector.BytesPerSector, SEEK_SET) == 0);
    ok = ok && (fread(bufferOut, g_BootSector.BytesPerSector, count, disk) == count);
    return ok;
}

bool readFat(FILE* disk)
{
    g_Fat = (uint8_t*) malloc(g_BootSector.SectorsPerFat * g_BootSector.BytesPerSector);
    return readSectors(disk, g_BootSector.ReservedSectors, g_BootSector.SectorsPerFat, g_Fat);
}

bool readRootDirectory(FILE* disk)
{
    uint32_t lba = g_BootSector.ReservedSectors + g_BootSector.SectorsPerFat * g_BootSector.FatCount;
    uint32_t size = sizeof(DirectoryEntry) * g_BootSector.DirEntryCount;
    uint32_t sectors = (size / g_BootSector.BytesPerSector);
    if (size % g_BootSector.BytesPerSector > 0)
        sectors++;

    g_RootDirectoryEnd = lba + sectors;
    g_RootDirectory = (DirectoryEntry*) malloc(sectors * g_BootSector.BytesPerSector);
    return readSectors(disk, lba, sectors, g_RootDirectory);
}

DirectoryEntry* findFile(const char* name)
{
    for (uint32_t i = 0; i < g_BootSector.DirEntryCount; i++)
    {
        if (memcmp(name, g_RootDirectory[i].Name, 11) == 0)
            return &g_RootDirectory[i];
    }

    return NULL;
}

bool readFile(DirectoryEntry* fileEntry, FILE* disk, uint8_t* outputBuffer)
{
    bool ok = true;
    uint16_t currentCluster = fileEntry->FirstClusterLow;
    uint32_t bytesPerCluster = g_BootSector.SectorsPerCluster * g_BootSector.BytesPerSector;

    do {
        uint32_t lba = g_RootDirectoryEnd + (currentCluster - 2) * g_BootSector.SectorsPerCluster;
        ok = ok && readSectors(disk, lba, g_BootSector.SectorsPerCluster, outputBuffer);
        
        outputBuffer += bytesPerCluster;

        uint32_t fatIndex = currentCluster * 3 / 2;
        
        uint8_t b1 = g_Fat[fatIndex];
        uint8_t b2 = g_Fat[fatIndex + 1];
        
        if (currentCluster % 2 == 0) {
            currentCluster = b1 | ((b2 & 0x0F) << 8);
        } else {
            currentCluster = (b1 >> 4) | (b2 << 4);
        }

    } while (ok && currentCluster < 0x0FF8); 

    return ok;
}


/*int main(int argc, char** argv)
{
    if (argc < 3) {
        printf("Syntax: %s <disk image> <file name>\n", argv[0]);
        return -1;
    }

    FILE* disk = fopen(argv[1], "rb");
    if (!disk) {
        fprintf(stderr, "Cannot open disk image %s!\n", argv[1]);
        return -1;
    }

    if (!readBootSector(disk)) {
        fprintf(stderr, "Could not read boot sector!\n");
        return -2;
    }

    if (!readFat(disk)) {
        fprintf(stderr, "Could not read FAT!\n");
        free(g_Fat);
        return -3;
    }

    if (!readRootDirectory(disk)) {
        fprintf(stderr, "Could not read FAT!\n");
        free(g_Fat);
        free(g_RootDirectory);
        return -4;
    }

    DirectoryEntry* fileEntry = findFile(argv[2]);
    if (!fileEntry) {
        fprintf(stderr, "Could not find file %s!\n", argv[2]);
        free(g_Fat);
        free(g_RootDirectory);
        return -5;
    }

    uint8_t* buffer = (uint8_t*) malloc(fileEntry->Size + g_BootSector.BytesPerSector);
    if (!readFile(fileEntry, disk, buffer)) {
        fprintf(stderr, "Could not read file %s!\n", argv[2]);
        free(g_Fat);
        free(g_RootDirectory);
        free(buffer);
        return -5;
    }

    for (size_t i = 0; i < fileEntry->Size; i++)
    {
        if (isprint(buffer[i])) fputc(buffer[i], stdout);
        else printf("<%02x>", buffer[i]);
    }
    printf("\n");

    free(buffer);
    free(g_Fat);
    free(g_RootDirectory);
    return 0;
}

*/

/*int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Syntax: %s <disk image>\n", argv[0]);
        return -1;
    }

    FILE* disk = fopen(argv[1], "rb");
    if (!disk) {
        fprintf(stderr, "Cannot open disk image %s!\n", argv[1]);
        return -1;
    }

    if (!readBootSector(disk)) {
        fprintf(stderr, "Could not read boot sector!\n");
        fclose(disk);
        return -2;
    }

    if (!readFat(disk)) {
        fprintf(stderr, "Could not read FAT!\n");
        free(g_Fat);
        fclose(disk);
        return -3;
    }

    if (!readRootDirectory(disk)) {
        fprintf(stderr, "Could not read Root Directory!\n");
        free(g_Fat);
        free(g_RootDirectory);
        fclose(disk);
        return -4;
    }

    // --- كود استعراض شكل الـ Directory والمكونات ---
    printf("\n==================================================\n");
    printf("   MENOUF OS - FAT12 ROOT DIRECTORY ROOT LIST\n");
    printf("==================================================\n");
    printf("%-12s | %-10s | %-10s\n", "File Name", "Type", "Size (Bytes)");
    printf("--------------------------------------------------\n");

    int fileCount = 0;
    for (uint32_t i = 0; i < g_BootSector.DirEntryCount; i++)
    {
        // 0x00 تعني أن الـ Entry فارغ، و 0xE5 تعني أن الملف ممسوح
        if (g_RootDirectory[i].Name[0] == 0x00)
            break; // نهاية الـ Directory المكتوب
        
        if ((uint8_t)g_RootDirectory[i].Name[0] == 0xE5)
            continue; // تخطي الملفات المحذوفة

        // تخطي الـ Long File Name (LFN) entries والـ Volume Label إذا أردت ملفات فقط
        if (g_RootDirectory[i].Attributes == 0x0F)
            continue; 

        // طباعة الاسم المكون من 11 حرف (8 اسم + 3 امتداد)
        printf("[");
        for (int j = 0; j < 11; j++)
        {
            if (isprint(g_RootDirectory[i].Name[j]))
                putchar(g_RootDirectory[i].Name[j]);
            else
                putchar(' ');
        }
        printf("] | ");

        // تحديد هل هو مجلد أم ملف عادي بناءً على الـ Attributes (0x10 تعني Directory)
        if (g_RootDirectory[i].Attributes & 0x10) {
            printf("%-10s | ", "<DIR>");
        } else {
            printf("%-10s | ", "FILE");
        }

        // طباعة حجم الملف بالبايت
        printf("%-10u\n", g_RootDirectory[i].Size);
        fileCount++;
    }

    printf("--------------------------------------------------\n");
    printf(" Total Files Found: %d\n", fileCount);
    printf("==================================================\n\n");

    // تنظيف الذاكرة
    free(g_Fat);
    free(g_RootDirectory);
    fclose(disk);
    return 0;
}*/

int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Syntax: %s <disk image>\n", argv[0]);
        return -1;
    }

    FILE* disk = fopen(argv[1], "rb");
    if (!disk) {
        fprintf(stderr, "Cannot open disk image %s!\n", argv[1]);
        return -1;
    }

    if (!readBootSector(disk)) {
        fprintf(stderr, "Could not read boot sector!\n");
        fclose(disk);
        return -2;
    }

    if (!readFat(disk)) {
        fprintf(stderr, "Could not read FAT!\n");
        free(g_Fat);
        fclose(disk);
        return -3;
    }

    if (!readRootDirectory(disk)) {
        fprintf(stderr, "Could not read Root Directory!\n");
        free(g_Fat);
        free(g_RootDirectory);
        fclose(disk);
        return -4;
    }

    printf("\n=======================================================\n");
    printf("     MENOUF OS - DETAILED FILE METADATA INSPECTOR      \n");
    printf("=======================================================\n");

    int fileCount = 0;
    for (uint32_t i = 0; i < g_BootSector.DirEntryCount; i++)
    {
        // 0x00 تعني نهاية الدليل، و 0xE5 تعني ملف محذوف
        if (g_RootDirectory[i].Name[0] == 0x00)
            break; 
        
        if (g_RootDirectory[i].Name[0] == 0xE5)
            continue; 

        // تخطي ملفات الـ Long File Name الوهمية
        if (g_RootDirectory[i].Attributes == 0x0F)
            continue; 

        fileCount++;
        printf("\n[%d] File Entry Information:\n", fileCount);
        printf("-------------------------------------------------------\n");
        
        // 1. طباعة الاسم الخام كما هو مخزن بالمسافات (11 بايت)
        printf("  Raw FAT Name      : [");
        for (int j = 0; j < 11; j++) {
            putchar(isprint(g_RootDirectory[i].Name[j]) ? g_RootDirectory[i].Name[j] : ' ');
        }
        printf("]\n");

        // 2. طباعة حجم الملف
        printf("  File Size         : %u Bytes\n", g_RootDirectory[i].Size);

        // 3. فك شفرة الـ Cluster البداية (دمج الـ High والـ Low للـ FAT12/FAT16)
        uint32_t firstCluster = ((uint32_t)g_RootDirectory[i].FirstClusterHigh << 16) | g_RootDirectory[i].FirstClusterLow;
        printf("  Starting Cluster  : %u (Hex: 0x%04X)\n", firstCluster, firstCluster);

        // 4. تحليل وفك شفرة الـ Attributes (الخصائص)
        uint8_t attr = g_RootDirectory[i].Attributes;
        printf("  Attributes (0x%02X) : ", attr);
        if (attr == 0) printf("Normal ");
        if (attr & 0x01) printf("Read-Only ");
        if (attr & 0x02) printf("Hidden ");
        if (attr & 0x04) printf("System ");
        if (attr & 0x08) printf("Volume-Label ");
        if (attr & 0x10) printf("Directory(<DIR>) ");
        if (attr & 0x20) printf("Archive ");
        printf("\n");

        // 5. فك شفرة تاريخ ووقت التعديل (Modified Date & Time)
        uint16_t time = g_RootDirectory[i].ModifiedTime;
        uint16_t date = g_RootDirectory[i].ModifiedDate;

        int hour   = (time >> 11) & 0x1F;
        int minute = (time >> 5) & 0x3F;
        int second = (time & 0x1F) * 2; // ثواني الـ FAT بتضرب في 2 لأن مساحتها 5 بت بس

        int year  = ((date >> 9) & 0x7F) + 1980; // سنين الـ FAT بتبدأ المحاسبة فيها من سنة 1980
        int month = (date >> 5) & 0x0F;
        int day   = date & 0x1F;

        printf("  Last Modified     : %02d/%02d/%04d @ %02d:%02d:%02d\n", day, month, year, hour, minute, second);
        printf("-------------------------------------------------------\n");
    }

    printf("\n=======================================================\n");
    printf(" Inspection Finished. Total Files Analyzed: %d\n", fileCount);
    printf("=======================================================\n\n");

    free(g_Fat);
    free(g_RootDirectory);
    fclose(disk);
    return 0;
}
