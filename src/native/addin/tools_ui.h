#pragma once
#include <windows.h>
#include <ole2.h>

// Tiện ích bổ sung — hộp thoại Đọc số tiền và các thao tác có xác nhận.
// Ý tưởng nhóm tiện ích lấy cảm hứng từ add-in "Chuẩn hóa thể thức" của
// Nguyễn Ngọc Tiến (@tiennn.ict) — https://ngoctien.id.vn/ (Apache-2.0).
void showMoneyReaderDialog(HINSTANCE hInst, HWND owner, IDispatch* app);

void toolCenterTables(HWND owner, IDispatch* app);
void toolCenterImages(HWND owner, IDispatch* app);
void toolRepeatHeaderRows(HWND owner, IDispatch* app);
void toolAlignTableCells(HWND owner, IDispatch* app, bool centerBoth);
void toolKeepWithNext(HWND owner, IDispatch* app);
void toolHighlightPlaceholders(HWND owner, IDispatch* app);

// --- 3.3.0 ---
void toolCheckFormatting(HWND owner, IDispatch* app);
void toolClearCheckComments(HWND owner, IDispatch* app);
void toolPageSetup(HWND owner, IDispatch* app);
void toolPageNumbers(HWND owner, IDispatch* app);
void toolOrientationPage(HWND owner, IDispatch* app, bool landscape);
void toolRemoveTrailingPage(HWND owner, IDispatch* app);
void toolDivider(HWND owner, IDispatch* app, int role);
void toolCleanBreaks(HWND owner, IDispatch* app);
void toolConvertLayout(HWND owner, IDispatch* app, int mode);
void toolFontSize(HWND owner, IDispatch* app, int size);
void toolTone(HWND owner, IDispatch* app, bool newStyle);
void toolIy(HWND owner, IDispatch* app, bool useI);
void toolDecimalComma(HWND owner, IDispatch* app);
void toolSpacing(HWND owner, IDispatch* app, int dir);
void toolFitOrphan(HWND owner, IDispatch* app);
void toolCleanExcel(HWND owner, IDispatch* app);
void showQrCodeDialog(HINSTANCE hInst, HWND owner, IDispatch* app);
void toolUnicode(HWND owner, IDispatch* app);
void showSpacingOptionsDialog(HINSTANCE hInst, HWND owner);
