// Tệp lệnh (function file) tối giản cho Office Add-in.
// Nút trên ribbon dùng hành động ShowTaskpane nên không cần hàm ExecuteFunction.
// Giữ tệp này để manifest hợp lệ và sẵn sàng cho lệnh ribbon mở rộng sau này.
if (typeof Office !== 'undefined' && typeof Office.onReady === 'function') {
  Office.onReady(() => {
    // Không làm gì: task pane được Word mở từ SourceLocation trong manifest.
  });
}
