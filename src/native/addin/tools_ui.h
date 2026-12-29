#pragma once
#include <windows.h>
#include <ole2.h>

// Tiện ích bổ sung 3.1.0 — hộp thoại Đọc số tiền và các thao tác có xác nhận.
// Ý tưởng nhóm tiện ích lấy cảm hứng từ add-in "Chuẩn hóa thể thức" của
// Nguyễn Ngọc Tiến (@tiennn.ict) — https://ngoctien.id.vn/ (Apache-2.0).
void showMoneyReaderDialog(HINSTANCE hInst, HWND owner, IDispatch* app);

void toolCenterTables(HWND owner, IDispatch* app);
void toolCenterImages(HWND owner, IDispatch* app);
void toolRepeatHeaderRows(HWND owner, IDispatch* app);
void toolAlignTableCells(HWND owner, IDispatch* app, bool centerBoth);
void toolKeepWithNext(HWND owner, IDispatch* app);
void toolHighlightPlaceholders(HWND owner, IDispatch* app);
