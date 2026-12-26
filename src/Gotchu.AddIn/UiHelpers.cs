using System;
using System.Drawing;
using System.Windows.Forms;

namespace Gotchu.AddIn
{
    public sealed class WindowWrapper : IWin32Window
    {
        private readonly IntPtr handle;
        public WindowWrapper(IntPtr handle) { this.handle = handle; }
        public IntPtr Handle { get { return handle; } }
    }

    internal static class UiHelpers
    {
        public static IWin32Window OwnerFromApp(dynamic app)
        {
            try
            {
                if (app == null) return null;
                dynamic window = app.ActiveWindow;
                if (window == null) return null;
                long hwnd = Convert.ToInt64(window.Hwnd);
                if (hwnd == 0) return null;
                return new WindowWrapper(new IntPtr(hwnd));
            }
            catch
            {
                return null;
            }
        }

        public static void ShowError(IWin32Window owner, Exception ex)
        {
            string message = ex == null ? "Có lỗi không xác định." : ex.Message;
            Log.Error("UI error", ex);
            if (owner != null)
                MessageBox.Show(owner, message, "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Error);
            else
                MessageBox.Show(message, "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }

        public static void ShowInfo(IWin32Window owner, string message)
        {
            if (owner != null)
                MessageBox.Show(owner, message, "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Information);
            else
                MessageBox.Show(message, "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Information);
        }

        public static DialogResult ShowWarning(IWin32Window owner, string message)
        {
            if (owner != null)
                return MessageBox.Show(owner, message, "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return MessageBox.Show(message, "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
    }
}
