#ifndef COMMANDS_H
#define COMMANDS_H

#include "stdint.h"

typedef struct ShellCommand {
  char* name;
  char* desciption;
  uint8_t (*execute)(uint8_t argc, uint8_t** argv);
} ShellCommand;

uint8_t shell_clear_command(uint8_t argc, char** argv);
uint8_t shell_echo_command(uint8_t argc, char** argv);
uint8_t shell_reboot_command(uint8_t argc, char** argv);
uint8_t shell_rf_command(uint8_t argc, char** argv);
uint8_t shell_rm_command(uint8_t argc, char** argv);
uint8_t shell_stclr_command(uint8_t argc, char** argv);
uint8_t shell_stkbd_command(uint8_t argc, char** argv);
uint8_t shell_lsdevs_command(uint8_t argc, char** argv);
uint8_t shell_pciinfo_command(uint8_t argc, char** argv);
uint8_t shell_testrd_command(uint8_t argc, char** argv);
uint8_t shell_testwr_command(uint8_t argc, char** argv);
uint8_t shell_ping_command(uint8_t argc, char** argv);
uint8_t shell_help_command(uint8_t argc, char** argv);

static const char* BUILTIN_COMMANDS_STR[] = {
  "clear",
  "echo",
  "reboot",
  "cd",
  "ld",
  "md",
  "rf",
  "ef",
  "wf",
  "cf",
  "rm",
  "stclr",
  "stkbd",
  "lsdevs",
  "pciinfo",
  "read",
  "write",
  "ping",
  "help"
};

static uint8_t (*BUILTIN_COMMANDS_FUNC[]) (uint8_t, char**) = {
  &shell_clear_command,
  &shell_echo_command,
  &shell_reboot_command,
  &shell_ping_command,
  &shell_ping_command,
  &shell_ping_command,
  &shell_rf_command,
  &shell_ping_command,
  &shell_ping_command,
  &shell_ping_command,
  &shell_rm_command,
  &shell_stclr_command,
  &shell_stkbd_command,
  &shell_lsdevs_command,
  &shell_pciinfo_command,
  &shell_testrd_command,
  &shell_testwr_command,
  &shell_ping_command,
  &shell_help_command
};

#endif
