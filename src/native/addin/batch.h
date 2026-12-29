#pragma once
#include <windows.h>
#include <ole2.h>
#include <string>
#include <vector>
#include "../core/presets.h"

using namespace gotchu;

// Dialog "Gọt hàng loạt": chọn nhiều tệp .docx / thư mục, chọn chuẩn, Gọt và lưu bản sao (-gotchu) hoặc ghi đè.
// `initial` là thiết lập hiện tại (chỉ dùng để điền sẵn các ô, không bị thay đổi bởi dialog).
void showBatchDialog(HINSTANCE hInst, HWND owner, IDispatch* app,
                     const std::vector<std::wstring>& protectedTerms, const Profile& initial);
