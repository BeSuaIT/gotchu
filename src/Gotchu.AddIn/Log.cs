using System;
using System.IO;
using System.Text;

namespace Gotchu.AddIn
{
    /// <summary>Ghi log chẩn đoán tối giản (không bao giờ ghi nội dung tài liệu).</summary>
    internal static class Log
    {
        private static readonly object Sync = new object();

        private static string LogPath
        {
            get
            {
                string dir = Path.Combine(
                    Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Gotchu");
                return Path.Combine(dir, "addin.log");
            }
        }

        public static void Info(string message)
        {
            Write("INFO", message);
        }

        public static void Error(string context, Exception ex)
        {
            Write("ERROR", context + ": " + (ex == null ? "(null)" : ex.GetType().Name + ": " + ex.Message));
        }

        private static void Write(string level, string message)
        {
            try
            {
                lock (Sync)
                {
                    string path = LogPath;
                    string dir = Path.GetDirectoryName(path);
                    if (!Directory.Exists(dir)) Directory.CreateDirectory(dir);
                    // Giữ log nhỏ: nếu > 128 KB thì bắt đầu lại.
                    FileInfo info = new FileInfo(path);
                    if (info.Exists && info.Length > 128 * 1024) File.WriteAllText(path, "", Encoding.UTF8);
                    File.AppendAllText(path,
                        DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + " [" + level + "] " + message + Environment.NewLine,
                        Encoding.UTF8);
                }
            }
            catch
            {
                // Không để lỗi ghi log ảnh hưởng Word.
            }
        }
    }
}
