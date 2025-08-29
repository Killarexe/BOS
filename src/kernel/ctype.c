#include "ctype.h"

char islower(char chr) {
  return chr >= 'a' && chr <= 'z';
}

char toupper(char chr) {
  return islower(chr) ? (chr - 'a' + 'A') : chr;
}

char isspace(char chr) {
  return chr == ' ' || chr == '\t' || chr == '\n' || chr == '\v' || chr == '\f' || chr == '\r';
}
