#include <stddef.h>
#include <stdint.h>

#include "shutils.h"
#include "shell.h"

#include "../kernel/memory.h"
#include "../kernel/pci.h"
#include "../kernel/print.h"

#include "../arch/x86/time.h"

#include "../drivers/nvme.h"

#include "../fs/exfat.h"

uint8_t sh_cd(int argc, char** argv) {
    if (argc < 2) {
        sh_wd_t root_wd = {ef_root_dir_file, "/"};
        sh_set_wd(root_wd);
        return 0;
    }

    char* path = argv[1];

    ef_file_t new_wd_file;
    ef_get_file(&new_wd_file, path);
    if (!ef_is_directory(&new_wd_file)) {
        sh_printf("cd: %s: Not a directory\n", path);
        return -1;
    }

    sh_wd_t new_wd;
    strmove(new_wd.path, path);
    memmove(&(new_wd.file), &new_wd_file, sizeof(new_wd_file));

    sh_set_wd(new_wd);

    return 0;
}

uint8_t sh_echo(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '\0') continue;
        sh_printf("%s ", argv[i]);
    }

    sh_printf("\n");

    return 0;
}

int64_t atoi_hex(char* str) {
    int len = strlen(str);

    if (len <= 2 || len > U64_MAX_HEX_DIGITS) return -1;
    if (str[0] != '0' || str[1] != 'x') return -1;

    uint64_t ret = 0;
    uint8_t shift = 0;
    for (int i = len - 1; i >= 2; i--) {
        uint64_t digit = -1;
        
        if ('0' <= str[i] && str[i] <= '9') digit = str[i] - '0';
        if ('a' <= str[i] && str[i] <= 'f') digit = str[i] - 'a' + 0xa;
        if ('A' <= str[i] && str[i] <= 'F') digit = str[i] - 'A' + 0xA;
        
        if (digit == -1ULL) return -1;

        ret |= digit << (uint64_t)(shift);
        shift += 4;
    }
    
    return ret;
}

int64_t atoi_dec(char* str) {
    int len = strlen(str);

    int64_t ret = 0;
    int64_t mult = 1;
    for (int i = len - 1; i >= 0; i--) {
        int digit = -1;

        if ('0' <= str[i] && str[i] <= '9') digit = str[i] - '0';
        if (i == 0 && str[i] == '-') return -ret;
        
        if (digit == -1) return -1;

        ret += digit * mult;
        mult *= 10;
    }
    
    return ret;
}

int64_t atoi(char* str) {
    if (str == NULL || str[0] == '\0') return 0;
    return (str[0] == '0' && str[1] == 'x') ? atoi_hex(str) : atoi_dec(str);
}

uint8_t sh_x(int argc, char** argv) {
    if (argc < 3) return -1;

    uint64_t addr = atoi(argv[1]);
    uint64_t num = atoi(argv[2]);
    uint64_t cols = (argc == 4) ? atoi(argv[3]) : 2;

    return sh_x_parsed((uint64_t*)addr, num, cols, SH_X_PRINT_ADDRESSES);
}

uint8_t sh_x_parsed(uint64_t* addr, uint64_t num, uint64_t cols, uint8_t print_addresses) {
    for (uint64_t i = 0; i < num; i += cols) {
        if (print_addresses) sh_printf_no_draw("%x: ", addr);

        for (uint64_t j = i; j < i + cols && j < num; j++) {
            sh_printf_no_draw("%x ", *addr);
            addr++;
        }

        sh_printf_no_draw("\n");
    }

    return 0;
}

uint8_t sh_sleep(int argc, char** argv) {
    if (argc != 2) return -1;

    uint64_t ms = atoi(argv[1]);
    sleep_ms(ms);

    return 0;
}

uint8_t sh_read(int argc, char** argv) {
    if (argc < 3) return -1;

    uint64_t lba = atoi(argv[1]);
    uint64_t blocks = atoi(argv[2]);

    uint8_t __attribute__((aligned(NVME_PAGE_SIZE))) buf[blocks*EXFAT_SECTOR_SIZE] = {};
    nvme_read(buf, lba, blocks);

    sh_x_parsed((uint64_t*)buf, 64*blocks, 4, SH_X_NO_PRINT_ADDRESSES);

    return 0;
}

uint8_t sh_ls(int argc, char** argv) {
    sh_wd_t curr_wd = sh_get_wd();
    char* path = (argc < 2) ? curr_wd.path : argv[1];

    if (strcmp(path, "/") == 0) {
        ef_list_directory_contents(&ef_root_dir_file);
        return 0;
    }

    ef_file_t directory;
    ef_get_file(&directory, path);
    ef_list_directory_contents(&directory);

    return 0;
}

uint8_t sh_memset(int argc, char** argv) {
    if (argc < 4) return -1;

    void* addr = (void*)atoi(argv[1]);
    uint8_t c = (uint8_t)atoi(argv[2]);
    uint64_t n = atoi(argv[3]);

    memset(addr, c, n);

    return 0;
}

uint8_t sh_memcpy(int argc, char** argv) {
    if (argc < 4) return -1;

    void* dst = (void*)atoi(argv[1]);
    void* src = (void*)atoi(argv[2]);
    uint64_t n = atoi(argv[3]);

    memcpy(dst, src, n);

    return 0;
}

uint8_t sh_cmp(int argc, char** argv) {
    if (argc < 4) return -1;

    uint64_t* s1 = (uint64_t*)atoi(argv[1]);
    uint64_t* s2 = (uint64_t*)atoi(argv[2]);
    uint64_t n = atoi(argv[3]);

    for (uint64_t i = 0; i < n; i += 8) {
        if (s1[i/8] == s2[i/8]) continue;

        sh_printf_no_draw("%x: %x %x\n", i, s1[i/8], s2[i/8]);
    }

    return 0;
}

uint8_t sh_pciprobe(int argc, char** argv) {
    if (argc == 1) return sh_pci_list_devices();
    if (argc == 2 || argc >= 6) return -1;

    uint8_t bus = (uint8_t)atoi(argv[1]);
    uint8_t dev = (uint8_t)atoi(argv[2]);
    uint8_t func = (argc >= 4) ? (uint8_t)atoi(argv[3]) : 0;
    if (argc >= 5) {
        sh_printf("%x\n", PCI_read_at_offset(bus, dev, func, (uint8_t)atoi(argv[4])));
        return 0;
    }

    return sh_pci_list_device_registers(bus, dev, func);
}

uint8_t sh_pci_list_devices() {
    for (uint16_t busdev = 0; busdev < (1<<8)*(1<<5); busdev++) {
        uint8_t bus = busdev >> 5, dev = busdev & 0x1f;
        uint32_t info = PCI_get_device_type(bus, dev);
        switch (info) {
            case PCI_DEVICE_NVME:
                sh_printf("%x: NVMe block device.\n", busdev);
                break;
            case PCI_DEVICE_XHCI:
                sh_printf("%x: XHCI USB 3.0 Controller\n", busdev);
                break;
            case PCI_DEVICE_VGA:
                sh_printf("%x: VGA Compatible Display Controller\n", busdev);
                break;
            case PCI_DEVICE_NONE:
                break;
            default:
                sh_printf("%x: Unknown PCI device (Class %d, Subclass %d, Interface %d)\n", busdev, info>>24, info>>16&0xff, info>>8&0xff);
                break;
        }
    }

    return 0;
}

uint8_t sh_pci_list_device_registers(uint8_t bus, uint8_t dev, uint8_t func) {
    static const char* reg_names[0x10] = {"Device|Vendor", "Status|Command", "Class|Subclass|PIB|Revision", "BIST|Header Type|Latency Timer|Cache Line Size", "BAR0", "BAR1", "BAR2", "BAR3", "BAR4", "BAR5", "Cardbus CIS Pointer", "Subsystem|Vendor Subsystem", "Expansion ROM Base Address", "Reserved|Capabilities", "Reserved", "Max Latency|Min Grant|Interupt Pin|Interupt Line"};

    for (int i = 0; i < 0x10; i++) {
        sh_printf("%s: %x\n", reg_names[i], PCI_read_at_offset(bus, dev, func, i*4));
    }

    return 0;
}

uint8_t sh_wheel_of_names(int argc, char** argv) {
    if (argc == 1) return -1;

    uint64_t result = system_clock_ms % (argc - 1);

    sh_printf("Verifying integrity of wheel...");
    sleep_ms(1000);
    sh_printf(" Confirmed.\nChecking rigging status...");
    sleep_ms(1000);
    sh_printf(" Not rigged.\nPreparing wheel...\n");
    sleep_ms(1000);

    for (uint32_t i = 0; i < 2000; i++) {
        sh_clear_current_line();
        sh_printf("%s", argv[1 + (i % (argc-1))]);
        sleep_ms(1);
    }
    for (uint32_t i = result; i <= 20 + result; i++) {
        sh_clear_current_line();
        sh_printf("%s", argv[1 + (i % (argc-1))]);
        sleep_ms((i-result)*(i-result));
    }
    sh_printf("\n");

    return 0;
}
