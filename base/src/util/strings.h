#pragma once

#include <windows.h>

namespace Strings
{
  inline char *Concat(const char *str1, const char *str2)
  {
    char result[256];
    strcpy_s(result, sizeof(result), str1);
    strcat_s(result, sizeof(result), str2);
    char *output = new char[strlen(result) + 1];
    strcpy_s(output, strlen(result) + 1, result);
    return output;
  }

  inline char *Center(const char *str, const char *ref)
  {
    size_t len_center = strlen(str);
    size_t len_ref = strlen(ref);

    if (len_center >= len_ref)
    {
      char *result = (char *)malloc(len_center + 1);
      strcpy_s(result, sizeof(result), str);
      return result;
    }

    size_t total_padding = len_ref - len_center;
    size_t left_padding = total_padding / 2;
    size_t right_padding = total_padding - left_padding;

    char *result = (char *)malloc(len_ref + 1);

    memset(result, ' ', len_ref);
    memcpy(result + left_padding, str, len_center);
    result[len_ref] = '\0';

    return result;
  }
}