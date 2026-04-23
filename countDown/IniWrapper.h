#pragma once
#include <windows.h>

// 读取整数
static int Ini_GetInt(LPCSTR section, LPCSTR key, int def = 0)
{
    return GetPrivateProfileIntA(section, key, def, "config.ini");
}

// 写入整数
static void Ini_SetInt(LPCSTR section, LPCSTR key, int value)
{
    char buf[16];
    wsprintfA(buf, "%d", value);
    WritePrivateProfileStringA(section, key, buf, "config.ini");
}