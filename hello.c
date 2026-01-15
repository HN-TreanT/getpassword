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

// Hiển thị dạng tree
void displayTree(const char *dirPath, const char *prefix, int depth, int maxDepth) {
    if (maxDepth != -1 && depth > maxDepth) {
        return;
    }

    char searchPath[MAX_PATH_LEN];
    snprintf(searchPath, MAX_PATH_LEN, "%s\\*", dirPath);

    WIN32_FIND_DATA findData;
    HANDLE hFind = FindFirstFile(searchPath, &findData);

    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }

    char folders[MAX_PATH_LEN][MAX_PATH_LEN];
    ULONGLONG sizes[MAX_PATH_LEN];
    int folderCount = 0;
    int fileCount = 0;

    do {
        const char *fileName = findData.cFileName;
        if (strcmp(fileName, ".") == 0 || strcmp(fileName, "..") == 0) continue;

        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            strncpy(folders[folderCount], fileName, MAX_PATH_LEN);
            folderCount++;
        } else {
            sizes[fileCount] = ((ULONGLONG)findData.nFileSizeHigh << 32) | findData.nFileSizeLow;
            fileCount++;
        }
    } while (FindNextFile(hFind, &findData) != 0);

    FindClose(hFind);

    // Hiển thị folders
    for (int i = 0; i < folderCount; i++) {
        int isLast = (i == folderCount - 1 && fileCount == 0);
        printf("%s%s📁 %s\n", prefix, isLast ? "└── " : "├── ", folders[i]);

        char newPrefix[MAX_PATH_LEN];
        snprintf(newPrefix, MAX_PATH_LEN, "%s%s", prefix, isLast ? "    " : "│   ");
        displayTree(folders[i], newPrefix, depth + 1, maxDepth);
    }

    // Hiển thị files
    for (int i = 0; i < fileCount; i++) {
        int isLast = (i == fileCount - 1);
        printf("%s%s📄 %s", prefix, isLast ? "└── " : "├── ", findData.cFileName);

        char sizeStr[50];
        formatSize(sizes[i], sizeStr);
        printf(" (%s)\n", sizeStr);
    }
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

    printf("========================================\n");
    printf("CHƯƠNG TRÌNH QUÉT FILE VÀ FOLDER\n");
    printf("========================================\n\n");

    // Nhập đường dẫn
    char dirPath[MAX_PATH_LEN];
    printf("Nhập đường dẫn thư mục (ví dụ: C:\\Users\\YourName\\Documents): ");
    fgets(dirPath, MAX_PATH_LEN, stdin);
    dirPath[strcspn(dirPath, "\n")] = 0;  // Xóa ký tự '\n' nếu có

    // Kiểm tra đường dẫn có tồn tại không
    DWORD attr = GetFileAttributes(dirPath);
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
        printf("Đường dẫn không tồn tại hoặc không phải là thư mục!\n");
        return 1;
    }

    // Chọn chế độ
    printf("\nChọn chế độ:\n");
    printf("1. Hiển thị chi tiết (mất nhiều thời gian hơn)\n");
    printf("2. Hiển thị dạng tree (nhanh hơn)\n");
    printf("Nhập lựa chọn (1 hoặc 2): ");
    int choice;
    scanf("%d", &choice);

    int maxDepth;
    printf("Nhập độ sâu tối đa (-1 để không giới hạn): ");
    scanf("%d", &maxDepth);

    printf("\n================================================================================\n");
    printf("Đang quét thư mục: %s\n", dirPath);
    printf("================================================================================\n\n");

    if (choice == 1) {
        FileInfo results[MAX_PATH_LEN];
        int resultsCount = 0;
        scanDirectory(dirPath, results, &resultsCount, 0, maxDepth);

        printf("================================================================================\n");
        printf("Tổng số items tìm thấy: %d\n", resultsCount);

        // Thống kê
        int totalFiles = 0;
        int totalFolders = 0;
        ULONGLONG totalSize = 0;

        for (int i = 0; i < resultsCount; i++) {
            if (results[i].isDirectory) {
                totalFolders++;
            } else {
                totalFiles++;
                totalSize += results[i].size;
            }
        }

        printf("\n=== THỐNG KÊ ===\n");
        printf("Tổng số file: %d\n", totalFiles);
        printf("Tổng số folder: %d\n", totalFolders);
        printf("Tổng dung lượng: ");
        char sizeStr[50];
        formatSize(totalSize, sizeStr);
        printf("%s\n", sizeStr);

        // Lưu vào file
        printf("\nBạn có muốn lưu kết quả vào file không? (y/n): ");
        getchar(); // Xóa ký tự '\n' còn lại trong buffer
        char save = getchar();
        if (save == 'y' || save == 'Y') {
            saveToFile("danh_sach_files.txt", dirPath, results, resultsCount);
        }

    } else if (choice == 2) {
        printf("📁 %s\n", dirPath);
        displayTree(dirPath, "", 0, maxDepth);
    } else {
        printf("Lựa chọn không hợp lệ!\n");
    }

    printf("\n");
    system("pause");
    return 0;
}

