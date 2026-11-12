#include "commands.h"
#include "../stdint.h"
#include "../stdlib.h"
#include "../stdio.h"
#include "../drivers/vga.h"
#include "../panic.h"
#include "../string.h"
#include "../drivers/keyboard.h"
#include "../io.h"
#include "../drivers/device.h"
#include "../drivers/pci.h"
#include "../drivers/pit.h"
#include "../file_systems/fat12.h"
#include "../ctype.h"

uint8_t shell_clear_command(uint8_t argc, char** argv) {
  clrscr();
  return 0;
}

uint8_t shell_echo_command(uint8_t argc, char** argv) {
  if (argc < 1) {
    return 0;
  }
  for (uint8_t i = 1; i < argc; i++) {
    printf("%s", argv[1]);
  }
  putc('\n');
  return 0;
}

uint8_t shell_reboot_command(uint8_t argc, char** argv) {
  uint8_t good = 0x02;
  while (good & 0x02) {
    good = inb(0x64);
  }
  outb(0x64, 0xFE);
  halt();
  return 0;
}

uint8_t shell_rf_command(uint8_t argc, char** argv) {
  if (argc < 3) {
    printf("No argument.\n");
    return 0;
  }

  uint8_t device_id = (uint8_t)atoi(argv[1]);
  if (device_manager_get_device_count() <= device_id) {
    printf("Device ID out of bounds.\n");
    return 0;
  }

  char* file_path = argv[2];

  fat12_t fat;
  if (!fat12_init(&fat, device_manager_get(device_id))) {
    return 0;
  }

  char buffer[100];
  uint32_t read;
  fat12_file_t* file = fat12_open(&fat, file_path);
  if (file == nullptr) {
    fat12_deinit(&fat);
    return 0;
  }

  while ((read = fat12_read(&fat, file, sizeof(buffer), buffer))) {
    for (uint32_t i = 0; i < read; i++) {
      putc(buffer[i]);
    }
  }

  fat12_close(&fat, file);
  fat12_deinit(&fat);
  return 0;
}

uint8_t shell_rm_command(uint8_t argc, char** argv) {
  if (argc < 2) {
    printf("No argument.\n");
    return 0;
  }

  fat12_t fat;
  uint8_t device_id = (uint8_t)atoi(argv[1]);
  if (device_manager_get_device_count() <= device_id) {
    printf("Device ID out of bounds.\n");
    return 0;
  }
  if (!fat12_init(&fat, device_manager_get(device_id))) {
    printf("Too bad...\n");
    return 0;
  }

  printf("FAT12 Info:\n");
  char name[12] = {};
  char system_id[9] = {};
  memcpy((void*)name, fat.data.boot_sector.fat.volume_label, 11);
  memcpy((void*)system_id, fat.data.boot_sector.fat.system_id, 8);
  name[11] = '\0';
  system_id[8] = '\0';

  printf("\t- Volume Name: %s\n", name);
  printf("\t- Volume ID: %d\n", fat.data.boot_sector.fat.volume_id);
  printf("\t- System ID: %s\n", system_id);

  printf("FAT12 Root files:\n");

  fat12_file_t* file = fat12_open(&fat, "/");
  fat12_directory_entry_t entry;
  int i = 0;
  while (fat12_read_entry(&fat, file, &entry) && i++ < 5) {
    putc('\t');
    for (int i = 0; i < 11; i++) {
      putc(entry.name[i]);
    }
    putc('\n');
  }
  fat12_close(&fat, file);

  fat12_deinit(&fat);

  printf("Success!\n");
  return 0;
}

uint8_t shell_stclr_command(uint8_t argc, char** argv) {
  uint8_t color = 0x0F;
  if (argc > 1) {
    color = (uint8_t)atoi(argv[1]);
  }
  vga_set_color(color);
  return 0;
}

uint8_t shell_stkbd_command(uint8_t argc, char** argv) {
  if (argc < 2) {
    for (uint8_t i = 0; i < sizeof(LAYOUTS) / sizeof(char*); i++) {
      if (memcmp(LAYOUTS[i], keyboard_get_layout(), 256) == 0) {
        printf("Current keybord layout: %s\n", LAYOUT_NAMES[i]);
        return 0;
      } 
    }
    uint8_t previous_color = vga_get_color();
    vga_set_color(vga_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK));
    printf("Error: Could not find keybord layout.\n");
    vga_set_color(previous_color);
    return 1;
  }

  uint8_t previous_color = vga_get_color();
  for (uint8_t i = 0; i < sizeof(LAYOUT_NAMES) / sizeof(char*); i++) {
    if (strcmp(LAYOUT_NAMES[i], argv[1]) == 0) {
      keyboard_set_layout(LAYOUTS[i]);
      vga_set_color(vga_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
      printf("Set keybord layout to \"%s\".\n", argv[1]);
      vga_set_color(previous_color);
      return 0;
    }
  }

  vga_set_color(vga_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK));
  printf("Error: Could not find keybord layout named \"%s\".\n", argv[1]);
  vga_set_color(previous_color);
  return 1;
}

uint8_t shell_lsdevs_command(uint8_t argc, char** argv) {
  uint16_t device_count = device_manager_get_device_count();
  if (device_count == 0) {
    printf("No device found.\n");
    return 0;
  }

  for (uint16_t i = 0; i < device_count; i++) {
    Device* device = device_manager_get(i);
    char* type = "Unknown";
    if (device->type == DEVICE_TYPE_BYTE) {
      type = "Byte";
    } else if (device->type == DEVICE_TYPE_BLOCK) {
      type = "Block";
    }
    printf("\t- %s: uid: %d, type: %s\n", device->name, device->uinque_id, type);
  }

  return 0;
} 

uint8_t shell_pciinfo_command(uint8_t argc, char** argv) {
  if (argc == 1) {
    for (uint8_t id = 0; id < pci_get_device_count(); id++) {
      PCIDevice* device = pci_get_device(id);
      printf("- Device %u[ bus: 0x%x, slot: 0x%x, headers_count: %u]\n", id, device->bus, device->slot, device->functions_count);
    }
  } else if (argc == 2) {
    uint8_t id = (uint8_t)atoi(argv[1]);
    
    if (id >= pci_get_device_count()) {
      printf("No PCI device with id %u.\n", id);
      return 0;
    }

    PCIDevice* device = pci_get_device(id);
    printf("- Device %u: [ bus: 0x%x, slot: 0x%x, headers_count: %u]:\n", id, device->bus, device->slot, device->functions_count);
    
    for (uint8_t function = 0; function < device->functions_count; function++) {
      printf(
        "\t- Header %u: [type: 0x%x, class: 0x%x, subclass: 0x%x, vendor: 0x%x, device: 0x%x]\n",
        function,
        device->headers[function].header_type,
        device->headers[function].class_code,
        device->headers[function].subclass_code,
        device->headers[function].vendor_id,
        device->headers[function].device_id
      );
    }
  } else if (argc == 3) {
    return 0;
  }
  return 0;
}

uint8_t shell_ping_command(uint8_t argc, char** argv) {
  pit_play_square(494);
  pit_sleep(50);
  pit_stop_square();
  pit_sleep(1000);
  printf("pong!\n");
  pit_play_square(245);
  pit_sleep(50);
  pit_stop_square();
  return 0;
}

uint8_t shell_help_command(uint8_t argc, char** argv) {
  for (uint16_t i = 0; i < sizeof(BUILTIN_COMMANDS_STR) / sizeof(char*); i++) {
    printf("%s, ", BUILTIN_COMMANDS_STR[i]);
  }
  putc('\n');
  return 0;
}

uint8_t shell_testrd_command(uint8_t argc, char** argv) {
  if (argc < 3) {
    printf("No argument.\n");
    return 0;
  }
  uint8_t device_id = (uint8_t)atoi(argv[1]);
  if (device_id >= device_manager_get_device_count()) {
    printf("Device ID out of bounds.\n");
    return 0;
  }
  Device* device = device_manager_get(device_id);
  uint8_t buffer[512];
  uint16_t address = (uint16_t)atoi(argv[2]);
  if (!device->read(device, address, buffer, 1)) {
    printf("Failed to read device.\n");
    return 1;
  }
  for (uint16_t i = 0; i < sizeof(buffer) / 2; i++) {
    if (!(i % 16)) {
      printf("\n%X: ", i);
    }
    printf("%X ", buffer[i]);
  }
  printf("\nDone! %i\n", address);
  return 0;
}

uint8_t shell_testwr_command(uint8_t argc, char** argv) {
  if (argc < 3) {
    printf("No argument.\n");
    return 0;
  }

  uint8_t device_id = (uint8_t)atoi(argv[1]);
  if (device_id >= device_manager_get_device_count()) {
    printf("Device ID out of bounds.\n");
    return 0;
  }

  uint16_t address = (uint16_t)atoi(argv[2]);

  Device* device = device_manager_get(device_id);
  uint8_t buffer[512];
  memset(buffer, 0x67, 512);
  device->write(device, address, buffer, 1);
  printf("Done! %i\n", address);
  return 0;
}
