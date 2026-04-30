#pragma once

#include <windows.h>
#include <stdint.h>
#include <stdio.h>  // 解决 sprintf 未定义
#include<iostream>
#include<string>
#include<vector>

bool IsAutoStartEnabled();
void SetAutoStart(bool enable);
#define REG_AUTOSTART_KEY  L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define REG_APP_NAME        L"CountdownApp"

bool IsAutoStartEnabled()
{
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_AUTOSTART_KEY, 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return false;

    WCHAR path[MAX_PATH] = { 0 };
    DWORD size = sizeof(path);
    bool exists = (RegQueryValueExW(hKey, REG_APP_NAME, NULL, NULL, (LPBYTE)path, &size) == ERROR_SUCCESS);
    RegCloseKey(hKey);
    return exists;
}

void SetAutoStart(bool enable)
{
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_AUTOSTART_KEY, 0, KEY_WRITE, &hKey) != ERROR_SUCCESS)
        return;

    if (enable)
    {
        // 获取自身完整路径
        WCHAR exePath[MAX_PATH] = { 0 };
        GetModuleFileNameW(NULL, exePath, MAX_PATH);

        // 带引号，防止路径有空格
        WCHAR regValue[MAX_PATH + 2] = { 0 };
        swprintf_s(regValue, L"\"%s\"", exePath);

        RegSetValueExW(hKey, REG_APP_NAME, 0, REG_SZ, (LPBYTE)regValue, (wcslen(regValue) + 1) * sizeof(WCHAR));
    }
    else
    {
        RegDeleteValueW(hKey, REG_APP_NAME);
    }

    RegCloseKey(hKey);
}
static void GetIniPath(char* path, DWORD size)
{
    GetModuleFileNameA(NULL, path, size);
    char* lastSlash = strrchr(path, '\\');
    if (lastSlash)
    {
        *(lastSlash + 1) = 0;
        strcat_s(path, size, "config.ini");
    }
}

static void EnsureConfigExists()
{
    char iniPath[MAX_PATH];
    GetIniPath(iniPath, MAX_PATH);

    if (GetFileAttributesA(iniPath) == INVALID_FILE_ATTRIBUTES)
    {
        HANDLE hFile = CreateFileA(iniPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile != INVALID_HANDLE_VALUE)
        {
            const char defaultConfig[] =
                "[TargetTime]\r\n"
                "Year=2099\r\n"
                "Month=12\r\n"
                "Day=31\r\n"
                "Hour=23\r\n"
                "Min=59\r\n"
                "Sec=59\r\n"
                "[displayFormat]\r\n"
                "typeOfTimeTextCorret=0 \r\n"
                "TimeFormat=%d\xe6\x97\xa5 %02d\xe5\xb0\x8f\xe6\x97\xb6 %02d\xe5\x88\x86\xe9\x92\x9f %02d\xe7\xa7\x92\r\n"
                "textBeforeCountDown = <c = white>\xE8\xAF\xB7< / c> <c = red><size = 2>\xE7\x82\xB9\xE5\x87\xBB< / size>< / c> <c = white>\xE6\xAD\xA4\xE5\xA4\x84\xE5\xB9\xB6\xE7\x82\xB9\xE5\x87\xBB\xE8\xAE\xBE\xE7\xBD\xAE\xE6\x9D\xA5\xE4\xBF\xAE\xE6\x94\xB9\xE6\xAD\xA4\xE6\x96\x87\xE6\x9C\xAC < / c>"
                "typeOfBeforeTextCorret=0 \r\n";

            DWORD written;
            WriteFile(hFile, defaultConfig, sizeof(defaultConfig) - 1, &written, NULL);
            CloseHandle(hFile);
        }
    }
}

static int Ini_GetInt(const char* section, const char* key, int def)
{
    char iniPath[MAX_PATH];
    GetIniPath(iniPath, MAX_PATH);
    return GetPrivateProfileIntA(section, key, def, iniPath);
}

static void Ini_GetString(const char* section, const char* key, char* out, int outSize, const char* def)
{
    char iniPath[MAX_PATH];
    GetIniPath(iniPath, MAX_PATH);
    GetPrivateProfileStringA(section, key, def, out, outSize, iniPath);
}

static void LoadTargetTime(int& y, int& m, int& d, int& h, int& mi, int& s)
{
    EnsureConfigExists();
    y = Ini_GetInt("TargetTime", "Year", 2099);
    m = Ini_GetInt("TargetTime", "Month", 12);
    d = Ini_GetInt("TargetTime", "Day", 31);
    h = Ini_GetInt("TargetTime", "Hour", 23);
    mi = Ini_GetInt("TargetTime", "Min", 59);
    s = Ini_GetInt("TargetTime", "Sec", 59);
}

inline int64_t GetCountdownSeconds()
{
    int y, m, d, h, mi, s;
    LoadTargetTime(y, m, d, h, mi, s);

    SYSTEMTIME st;
    GetLocalTime(&st);

    SYSTEMTIME tt = st;
    tt.wYear = y;
    tt.wMonth = m;
    tt.wDay = d;
    tt.wHour = h;
    tt.wMinute = mi;
    tt.wSecond = s;

    FILETIME ftNow, ftTarget;
    SystemTimeToFileTime(&st, &ftNow);
    SystemTimeToFileTime(&tt, &ftTarget);

    ULARGE_INTEGER uNow, uTarget;
    uNow.LowPart = ftNow.dwLowDateTime;
    uNow.HighPart = ftNow.dwHighDateTime;
    uTarget.LowPart = ftTarget.dwLowDateTime;
    uTarget.HighPart = ftTarget.dwHighDateTime;

    int64_t delta = (int64_t)(uTarget.QuadPart - uNow.QuadPart);
    return delta < 0 ? 0 : delta / 10000000i64;
}

inline void SplitTime(int64_t sec, int& days, int& hours, int& mins, int& secs)
{
    days = (int)(sec / 86400);
    hours = (int)((sec % 86400) / 3600);
    mins = (int)((sec % 3600) / 60);
    secs = (int)(sec % 60);
}

inline void GetDisplayFormat(char* buf, int bufSize)
{
    Ini_GetString("displayFormat", "TimeFormat", buf, bufSize, "%d day %02d hour %02d min %02d sec");
}
inline void GetTextBeforeCountDown(char* buf, int bufSize) { Ini_GetString("displayFormat", "textBeforeCountDown", buf, bufSize, "software went wrong,pls submit a issue or try fix it! "); }
inline int GettypeOfBeforeTextCorret() {return Ini_GetInt("displayFormat", "typeOfBeforeTextCorret", 0);}
inline int GettypeOfTimeTextCorret() { return Ini_GetInt("displayFormat", "typeOfTimeTextCorret", 0); }


//用于替换GetTextBeforeCountDown的富文本解析
struct RichFragment
{
    std::string text;
    ImVec4 color = { 1,1,1,1 };
    float scale = 1.0f;
};

// 解析 <c=red><size=2>文字</c>
static void ParseRichText(const char* text, std::vector<RichFragment>& out)
{
    std::string s = text;
    std::string buf;
    ImVec4 color = { 1,1,1,1 };
    float scale = 1;

    for (int i = 0; i < s.size(); i++)
    {
        if (s[i] == '<')
        {
            if (!buf.empty())
            {
                out.push_back({ buf, color, scale });
                buf.clear();
            }

            int end = s.find('>', i);
            if (end == -1) break;
            std::string tag = s.substr(i + 1, end - i - 1);
            i = end;

            if (tag == "c=red") color = { 1,0,0,1 };
            else if (tag == "c=blue") color = { 0,0,1,1 };
            else if (tag == "c=green") color = { 0,1,0,1 };
            else if (tag == "c=white") color = { 1,1,1,1 };
            else if (tag == "size=2") scale = 2;
            else if (tag == "size=3") scale = 3;
            else if (tag == "/c") color = { 1,1,1,1 };
            else if (tag == "/size") scale = 1;
        }
        else
        {
            buf += s[i];
        }
    }

    if (!buf.empty())
        out.push_back({ buf, color, scale });
    }


float GetRichTextWidth(const char* text)
{
    std::vector<RichFragment> frags;
    ParseRichText(text, frags);

    float totalWidth = 0;

    for (auto& f : frags)
    {
        // 重点：计算每一段的真实宽度 = 文字宽度 × 它自己的缩放
        totalWidth += ImGui::CalcTextSize(f.text.c_str()).x * f.scale;
    }

    return totalWidth;
}

void DrawRichText(const char* text, float x = 0)
{
    std::vector<RichFragment> frags;
    ParseRichText(text, frags);

    ImGui::SetCursorPosX(x);

    // 循环富文本片段
    for (int i = 0; i < frags.size(); i++)
    {
        auto& f = frags[i];

        ImGui::SetWindowFontScale(f.scale);
        ImGui::TextColored(f.color, "%s", f.text.c_str());
        ImGui::SetWindowFontScale(1.0f);


        if (i != frags.size() - 1)
        {
            ImGui::SameLine(0.0f, 0.0f);
        }
    }
}

// 绘制【支持富文本】的倒计时时间
void DrawRichTextTime(const char* format, int days, int hours, int mins, int secs, float x = 0)
{
    // 1. 先格式化字符串（把 %d 变成真实数字）
    char buffer[512];
    snprintf(buffer, sizeof(buffer), format, days, hours, mins, secs);

    // 2. 直接用你现有的富文本绘制！完美支持颜色、大小
    DrawRichText(buffer, x);
}