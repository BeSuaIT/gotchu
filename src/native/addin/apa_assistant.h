#pragma once
#include <windows.h>
#include <ole2.h>

// Dialog "Trợ lý APA 7": tạo trang bìa từ biểu mẫu, gợi ý dòng tiêu đề để gán Heading 1–5,
// kiểm tra danh mục tham khảo & trích dẫn (chỉ báo cáo, không sửa nội dung).
void showApaAssistantDialog(HINSTANCE hInst, HWND owner, IDispatch* app);
