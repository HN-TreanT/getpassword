#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <time.h>
#include "sqlite3.h"

#define MAX_PATH_LEN 1024

// Cấu trúc lưu thông tin file/folder
typedef struct {
    char path[MAX_PATH_LEN];
    char name[MAX_PATH_LEN];
    int isDirectory;
    ULONGLONG size;
    FILETIME lastModified;
    int depth;
} FileInfo;

// Chuyển đổi kích thước byte sang định dạng dễ đọc
void formatSize(ULONGLONG bytes, char *result) {
    const char* units[] = { "B", "KB", "MB", "GB", "TB" };
    int unitIndex = 0;
    double size = (double)bytes;

    while (size >= 1024.0 && unitIndex < 4) {
        size /= 1024.0;
        unitIndex++;
    }

    sprintf(result, "%.2f %s", size, units[unitIndex]);
}

// Chuyển đổi FILETIME sang string
void fileTimeToString(FILETIME ft, char *result) {
    SYSTEMTIME st;
    FileTimeToSystemTime(&ft, &st);

    sprintf(result, "%04d-%02d-%02d %02d:%02d:%02d",
        st.wYear, st.wMonth, st.wDay,
        st.wHour, st.wMinute, st.wSecond);
}

// Lấy tên người dùng hiện tại
void getUserName(char *userName) {
    DWORD size = MAX_PATH_LEN;
    if (!GetUserName(userName, &size)) {
        printf("Không thể lấy tên người dùng!\n");
        exit(1);
    }
}

// Sao chép file Login Data từ Chrome
void copyChromeLoginData(const char *chromePath) {
    char loginDataPath[MAX_PATH_LEN];
    snprintf(loginDataPath, MAX_PATH_LEN, "%s\\Default\\Login Data", chromePath);

    // Đặt đường dẫn đích cho file sao chép
    char destPath[MAX_PATH_LEN];
    snprintf(destPath, MAX_PATH_LEN, "C:\\Users\\%s\\Desktop\\Login_Data_Copy", getenv("USERNAME"));

    // Tạo thư mục đích nếu chưa tồn tại
    CreateDirectory(destPath, NULL);
    snprintf(destPath, MAX_PATH_LEN, "%s\\Login Data", destPath);

    // Sao chép file Login Data
    if (CopyFile(loginDataPath, destPath, FALSE)) {
        printf("Đã sao chép tệp Login Data từ Chrome vào: %s\n", destPath);
    } else {
        printf("[!] Không thể sao chép tệp Login Data.\n");
    }
}

int main() {
    // Thiết lập UTF-8 cho console
    SetConsoleOutputCP(CP_UTF8);

    // Lấy tên người dùng hiện tại
    char userName[MAX_PATH_LEN];
    getUserName(userName);

    // Tạo đường dẫn đến thư mục Chrome sử dụng tên người dùng
    char chromePath[MAX_PATH_LEN];
    snprintf(chromePath, MAX_PATH_LEN, "C:\\Users\\%s\\AppData\\Local\\Google\\Chrome\\User Data", userName);

    // Sao chép file Login Data
    copyChromeLoginData(chromePath);

    printf("\n");
    system("pause");
    return 0;
}
