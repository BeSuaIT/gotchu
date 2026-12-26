using System;
using System.Collections;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Net;
using System.Net.Http;
using System.Security.Cryptography;
using System.Text;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;

namespace Gotchu.Setup
{
    internal sealed class UpdateInfo
    {
        public string LatestVersion;
        public string Tag;
        public string AssetName;
        public string AssetUrl;
        public string ChecksumUrl;
    }

    internal static class UpdateService
    {
        private const string DefaultFeed = "https://api.github.com/repos/BeSuaIT/gotchu/releases/latest";

        static UpdateService()
        {
            try { ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12; } catch { }
        }

        private static string FeedUrl
        {
            get
            {
                string env = Environment.GetEnvironmentVariable("GOTCHU_UPDATE_FEED");
                return string.IsNullOrEmpty(env) ? DefaultFeed : env;
            }
        }

        public static Version ParseVersion(string text)
        {
            if (string.IsNullOrEmpty(text)) return null;
            string s = text.Trim();
            if (s.StartsWith("v", StringComparison.OrdinalIgnoreCase)) s = s.Substring(1);
            int cut = s.IndexOfAny(new[] { '-', '+', ' ' });
            if (cut >= 0) s = s.Substring(0, cut);
            Version v;
            if (!Version.TryParse(s, out v)) return null;
            return new Version(
                Math.Max(v.Major, 0),
                Math.Max(v.Minor, 0),
                Math.Max(v.Build, 0),
                Math.Max(v.Revision, 0));
        }

        /// <summary>Trả về null nếu đang dùng bản mới nhất; ném lỗi nếu không kiểm tra được.</summary>
        public static async Task<UpdateInfo> CheckAsync()
        {
            using (HttpClient client = new HttpClient())
            {
                client.Timeout = TimeSpan.FromSeconds(10);
                client.DefaultRequestHeaders.UserAgent.ParseAdd("Gotchu-Setup/" + InstallerEngine.Version3);
                client.DefaultRequestHeaders.Accept.ParseAdd("application/vnd.github+json");
                string json = await client.GetStringAsync(FeedUrl).ConfigureAwait(false);

                JavaScriptSerializer serializer = new JavaScriptSerializer();
                Dictionary<string, object> root = serializer.Deserialize<Dictionary<string, object>>(json);
                if (root == null) throw new InvalidOperationException("Empty response from update feed.");

                object tagObj;
                if (!root.TryGetValue("tag_name", out tagObj)) throw new InvalidOperationException("Missing tag_name in update feed.");
                string tag = Convert.ToString(tagObj, CultureInfo.InvariantCulture);
                Version latest = ParseVersion(tag);
                if (latest == null) throw new InvalidOperationException("Invalid version tag: " + tag);

                Version current = ParseVersion(InstallerEngine.Version4);
                if (latest <= current) return null;

                string latestText = latest.Major + "." + latest.Minor + "." + latest.Build;
                string preferredName = "Gotchu-Setup-" + latestText + ".exe";
                string chosenName = null;
                string chosenUrl = null;
                string fallbackName = null;
                string fallbackUrl = null;

                object assetsObj;
                if (root.TryGetValue("assets", out assetsObj) && assetsObj is IEnumerable && !(assetsObj is string))
                {
                    foreach (object item in (IEnumerable)assetsObj)
                    {
                        IDictionary<string, object> asset = item as IDictionary<string, object>;
                        if (asset == null) continue;
                        string name = Convert.ToString(asset.ContainsKey("name") ? asset["name"] : null, CultureInfo.InvariantCulture);
                        string url = Convert.ToString(asset.ContainsKey("browser_download_url") ? asset["browser_download_url"] : null, CultureInfo.InvariantCulture);
                        if (string.IsNullOrEmpty(name) || string.IsNullOrEmpty(url)) continue;
                        if (!name.EndsWith(".exe", StringComparison.OrdinalIgnoreCase)) continue;
                        if (!name.StartsWith("Gotchu-Setup", StringComparison.OrdinalIgnoreCase)) continue;
                        if (name.Equals(preferredName, StringComparison.OrdinalIgnoreCase))
                        {
                            chosenName = name;
                            chosenUrl = url;
                            break;
                        }
                        if (fallbackName == null && name.IndexOf("Setup", StringComparison.OrdinalIgnoreCase) >= 0)
                        {
                            fallbackName = name;
                            fallbackUrl = url;
                        }
                    }
                }

                if (chosenName == null)
                {
                    chosenName = fallbackName;
                    chosenUrl = fallbackUrl;
                }
                if (chosenName == null) throw new InvalidOperationException(SetupStrings.T("update.no_asset"));

                UpdateInfo info = new UpdateInfo();
                info.LatestVersion = latestText;
                info.Tag = tag;
                info.AssetName = chosenName;
                info.AssetUrl = chosenUrl;
                info.ChecksumUrl = FindChecksumUrl(root, chosenName);
                return info;
            }
        }

        private static string FindChecksumUrl(Dictionary<string, object> root, string assetName)
        {
            string wanted = assetName + ".sha256";
            object assetsObj;
            if (!root.TryGetValue("assets", out assetsObj) || !(assetsObj is IEnumerable) || assetsObj is string) return null;
            foreach (object item in (IEnumerable)assetsObj)
            {
                IDictionary<string, object> asset = item as IDictionary<string, object>;
                if (asset == null) continue;
                string name = Convert.ToString(asset.ContainsKey("name") ? asset["name"] : null, CultureInfo.InvariantCulture);
                if (string.Equals(name, wanted, StringComparison.OrdinalIgnoreCase))
                {
                    return Convert.ToString(asset.ContainsKey("browser_download_url") ? asset["browser_download_url"] : null, CultureInfo.InvariantCulture);
                }
            }
            return null;
        }

        private static bool CanWriteDirectory(string dir)
        {
            try
            {
                Directory.CreateDirectory(dir);
                string probe = Path.Combine(dir, ".gotchu-write-" + Guid.NewGuid().ToString("N") + ".tmp");
                File.WriteAllText(probe, "x");
                File.Delete(probe);
                return true;
            }
            catch
            {
                return false;
            }
        }

        /// <summary>Lưu bộ cài mới vào cùng thư mục với bộ cài hiện tại; nếu không ghi được thì dùng thư mục tạm.</summary>
        public static string GetTargetPath(UpdateInfo update)
        {
            string fileName = "Gotchu-Setup-" + update.LatestVersion + ".exe";
            string currentDir = Path.GetDirectoryName(Application.ExecutablePath);
            if (CanWriteDirectory(currentDir))
            {
                string sameFolder = Path.Combine(currentDir, fileName);
                if (!string.Equals(sameFolder, Application.ExecutablePath, StringComparison.OrdinalIgnoreCase))
                    return sameFolder;
            }
            string fallback = Path.Combine(Path.GetTempPath(), "Gotchu", "Updates");
            Directory.CreateDirectory(fallback);
            return Path.Combine(fallback, fileName);
        }

        public static async Task DownloadAsync(UpdateInfo update, string targetPath, IProgress<int> progress)
        {
            string temp = targetPath + ".download";
            try
            {
                if (File.Exists(temp)) File.Delete(temp);
                using (WebClient client = new WebClient())
                {
                    client.Headers.Add("User-Agent", "Gotchu-Setup/" + InstallerEngine.Version3);
                    if (progress != null)
                    {
                        client.DownloadProgressChanged += delegate(object sender, DownloadProgressChangedEventArgs e)
                        {
                            progress.Report(e.ProgressPercentage);
                        };
                    }
                    await client.DownloadFileTaskAsync(new Uri(update.AssetUrl), temp).ConfigureAwait(false);
                }
                if (File.Exists(targetPath)) File.Delete(targetPath);
                File.Move(temp, targetPath);
            }
            catch
            {
                try { if (File.Exists(temp)) File.Delete(temp); } catch { }
                throw;
            }
        }

        public static async Task<bool> VerifyChecksumAsync(UpdateInfo update, string filePath)
        {
            if (string.IsNullOrEmpty(update.ChecksumUrl)) return true;
            using (HttpClient client = new HttpClient())
            {
                client.Timeout = TimeSpan.FromSeconds(15);
                client.DefaultRequestHeaders.UserAgent.ParseAdd("Gotchu-Setup/" + InstallerEngine.Version3);
                string checksumText = await client.GetStringAsync(update.ChecksumUrl).ConfigureAwait(false);
                string expected = null;
                foreach (string token in (checksumText ?? "").Split(new[] { ' ', '\t', '\r', '\n' }, StringSplitOptions.RemoveEmptyEntries))
                {
                    if (token.Length == 64)
                    {
                        expected = token;
                        break;
                    }
                }
                if (expected == null) return false;

                string actual;
                using (SHA256 sha = SHA256.Create())
                using (FileStream stream = File.OpenRead(filePath))
                {
                    byte[] hash = sha.ComputeHash(stream);
                    StringBuilder sb = new StringBuilder(hash.Length * 2);
                    for (int i = 0; i < hash.Length; i++) sb.Append(hash[i].ToString("x2", CultureInfo.InvariantCulture));
                    actual = sb.ToString();
                }
                return string.Equals(actual, expected, StringComparison.OrdinalIgnoreCase);
            }
        }

        private static string EscapePowerShell(string value)
        {
            return (value ?? "").Replace("'", "''");
        }

        /// <summary>
        /// Khởi động tiến trình PowerShell ẩn: chờ bộ cài hiện tại thoát, xóa tệp cài cũ,
        /// rồi mở bộ cài mới. Sau đó thoát ngay tiến trình hiện tại.
        /// </summary>
        public static void LaunchReplacementAndExit(string newExePath)
        {
            string oldExe = Application.ExecutablePath;
            string script =
                "$ErrorActionPreference='SilentlyContinue';" +
                "Start-Sleep -Milliseconds 700;" +
                "$old='" + EscapePowerShell(oldExe) + "';" +
                "for($i=0;$i -lt 80;$i++){ if(-not (Test-Path -LiteralPath $old)){ break }; try { Remove-Item -LiteralPath $old -Force -ErrorAction Stop; break } catch { Start-Sleep -Milliseconds 250 } };" +
                "Start-Process -FilePath '" + EscapePowerShell(newExePath) + "';";
            string encoded = Convert.ToBase64String(Encoding.Unicode.GetBytes(script));
            ProcessStartInfo psi = new ProcessStartInfo(
                "powershell.exe",
                "-NoProfile -NonInteractive -ExecutionPolicy Bypass -WindowStyle Hidden -EncodedCommand " + encoded);
            psi.UseShellExecute = false;
            psi.CreateNoWindow = true;
            Process.Start(psi);
            Environment.Exit(0);
        }
    }
}
