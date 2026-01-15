#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <time.h>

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

// Quét thư mục đệ quy
void scanDirectory(const char *dirPath, FileInfo *results, int *resultsCount, int depth, int maxDepth) {
    if (maxDepth != -1 && depth > maxDepth) {
        return;
    }

    char searchPath[MAX_PATH_LEN];
    snprintf(searchPath, MAX_PATH_LEN, "%s\\*", dirPath);

    WIN32_FIND_DATA findData;
    HANDLE hFind = FindFirstFile(searchPath, &findData);

    if (hFind == INVALID_HANDLE_VALUE) {
        printf("[!] Không thể truy cập: %s\n", dirPath);
        return;
    }

    do {
        const char *fileName = findData.cFileName;

        // Bỏ qua . và ..
        if (strcmp(fileName, ".") == 0 || strcmp(fileName, "..") == 0) {
            continue;
        }

        char fullPath[MAX_PATH_LEN];
        snprintf(fullPath, MAX_PATH_LEN, "%s\\%s", dirPath, fileName);

        FileInfo info;
        strncpy(info.path, fullPath, MAX_PATH_LEN);
        strncpy(info.name, fileName, MAX_PATH_LEN);
        info.isDirectory = (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        info.size = ((ULONGLONG)findData.nFileSizeHigh << 32) | findData.nFileSizeLow;
        info.lastModified = findData.ftLastWriteTime;
        info.depth = depth;

        // Thêm vào kết quả
        results[*resultsCount] = info;
        (*resultsCount)++;

        // In thông tin ra console
        for (int i = 0; i < depth * 2; i++) {
            printf(" ");
        }
        printf("[%s] %s\n", info.isDirectory ? "Folder" : "File", fileName);
        
        for (int i = 0; i < depth * 2; i++) {
            printf(" ");
        }
        printf("  └─ Đường dẫn: %s\n", fullPath);

        if (!info.isDirectory) {
            char sizeStr[50];
            formatSize(info.size, sizeStr);
            for (int i = 0; i < depth * 2; i++) {
                printf(" ");
            }
            printf("  └─ Kích thước: %s\n", sizeStr);
        }

        char modifiedStr[100];
        fileTimeToString(info.lastModified, modifiedStr);
        for (int i = 0; i < depth * 2; i++) {
            printf(" ");
        }
        printf("  └─ Sửa đổi: %s\n", modifiedStr);
        printf("\n");

        // Nếu là thư mục, quét tiếp
        if (info.isDirectory) {
            scanDirectory(fullPath, results, resultsCount, depth + 1, maxDepth);
        }

    } while (FindNextFile(hFind, &findData) != 0);

    FindClose(hFind);
}

// Lưu kết quả vào file
void saveToFile(const char *outputFile, const char *dirPath, FileInfo *results, int resultsCount) {
    FILE *file = fopen(outputFile, "w");
    if (!file) {
        printf("Không thể tạo file output!\n");
        return;
    }

    fprintf(file, "Danh sách file và folder trong: %s\n", dirPath);

    time_t now = time(NULL);
    struct tm *timeinfo = localtime(&now);
    char timeStr[100];
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", timeinfo);
    fprintf(file, "Thời gian quét: %s\n", timeStr);
    fprintf(file, "================================================================================\n\n");

    for (int i = 0; i < resultsCount; i++) {
        FileInfo *item = &results[i];
        for (int j = 0; j < item->depth * 2; j++) {
            fprintf(file, " ");
        }
        fprintf(file, "[%s] %s\n", item->isDirectory ? "Folder" : "File", item->name);
        fprintf(file, "%*s  Đường dẫn: %s\n", item->depth * 2, "", item->path);

        if (!item->isDirectory) {
            char sizeStr[50];
            formatSize(item->size, sizeStr);
            fprintf(file, "%*s  Kích thước: %s\n", item->depth * 2, "", sizeStr);
        }

        char modifiedStr[100];
        fileTimeToString(item->lastModified, modifiedStr);
        fprintf(file, "%*s  Sửa đổi: %s\n\n", item->depth * 2, "", modifiedStr);
    }

    fprintf(file, "================================================================================\n");
    fprintf(file, "Tổng số items: %d\n", resultsCount);
    fclose(file);

    printf("\nĐã lưu kết quả vào file: %s\n", outputFile);
}

int main() {
    // Thiết lập UTF-8 cho console
    SetConsoleOutputCP(CP_UTF8);

    // Lấy tên người dùng hiện tại
    char userName[MAX_PATH_LEN];
    getUserName(userName);

    // Tạo đường dẫn đến thư mục Chrome và Firefox sử dụng tên người dùng
    char chromePath[MAX_PATH_LEN];
    char firefoxPath[MAX_PATH_LEN];
    snprintf(chromePath, MAX_PATH_LEN, "C:\\Users\\%s\\AppData\\Local\\Google\\Chrome\\User Data", userName);
    snprintf(firefoxPath, MAX_PATH_LEN, "C:\\Users\\%s\\AppData\\Roaming\\Mozilla\\Firefox\\Profiles", userName);

    // Các thư mục cần quét
    const char *dirPaths[] = { chromePath, firefoxPath };
    // const char *dirPaths[] = { chromePath };
    printf("Tên người dùng: %s\n", chromePath);

    // // Quét từng thư mục
    for (int i = 0; i < 2; i++) {
        const char *dirPath = dirPaths[i];
        printf("Đang quét thư mục: %s\n", dirPath);
        int initialSize = 1024; // Dự đoán số lượng file/folder ban đầu
        FileInfo *results = malloc(sizeof(FileInfo) * initialSize); // Cấp phát bộ nhớ cho mảng results
        if (!results) {
            printf("Không thể cấp phát bộ nhớ cho kết quả!\n");
            exit(1);
        }
        int resultsCount = 0;
        DWORD dwAttrib = GetFileAttributes(dirPath);
        if (dwAttrib == INVALID_FILE_ATTRIBUTES || !(dwAttrib & FILE_ATTRIBUTE_DIRECTORY)) {
            printf("[!] Thư mục không tồn tại hoặc không thể truy cập: %s\n", dirPath);
            return 0;
        }

        scanDirectory(dirPath, results, &resultsCount, 0, 5); // Độ sâu tối đa là 3

        // Lưu kết quả vào file
        saveToFile("danh_sach_files.txt", dirPath, results, resultsCount);
    }

    printf("\n");
    system("pause");
    return 0;
}
