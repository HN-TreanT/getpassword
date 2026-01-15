#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include <windows.h>
#include <wincrypt.h>

// Hàm xử lý kết quả truy vấn và in ra
static int callback(void *NotUsed, int argc, char **argv, char **azColName) {
    for (int i = 0; i < argc; i++) {
        printf("%s = %s\n", azColName[i], argv[i] ? argv[i] : "NULL");
    }
    return 0;
}

// Hàm giải mã mật khẩu được lưu trong cơ sở dữ liệu của Chrome
// void decryptPassword(const char* encryptedData, int dataSize) {
//     DATA_BLOB encrypted;
//     DATA_BLOB decrypted;
//     BOOL result;

//     encrypted.pbData = (BYTE*)encryptedData;
//     encrypted.cbData = dataSize;

//     result = CryptUnprotectData(&encrypted, NULL, NULL, NULL, NULL, 0, &decrypted);

//     if (result) {
//         printf("Decrypted password: %.*s\n", decrypted.cbData, decrypted.pbData);
//         LocalFree(decrypted.pbData);
//     } else {
//         printf("Failed to decrypt password.\n");
//     }
// }

int main() {
    sqlite3 *db;
    char *errMsg = 0;
    const char *dbPath = "C:\\Users\\%s\\Desktop\\Login_Data_Copy\\Login Data"; // Đường dẫn tới tệp sao chép

    // Mở cơ sở dữ liệu SQLite
    int rc = sqlite3_open(dbPath, &db);
    if (rc) {
        fprintf(stderr, "Không thể mở cơ sở dữ liệu: %s\n", sqlite3_errmsg(db));
        return 1;
    }

    // Truy vấn dữ liệu từ bảng logins
    const char *sql = "SELECT origin_url, username_value, password_value FROM logins";
    rc = sqlite3_exec(db, sql, callback, 0, &errMsg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", errMsg);
        sqlite3_free(errMsg);
    }

    // Đóng cơ sở dữ liệu
    sqlite3_close(db);

    return 0;
}
