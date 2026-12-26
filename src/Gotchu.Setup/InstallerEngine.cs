using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using Microsoft.Win32;

namespace Gotchu.Setup
{
    internal sealed class InstalledInfo
    {
        public bool Registered;
        public string Version;
        public string Language;
    }

    internal static class InstallerEngine
    {
        public const string Clsid = "{0F317010-C158-4190-AF30-F3203BD84317}";
        public const string ProgId = "Gotchu.WordAddIn";
        public const string ClassName = "Gotchu.AddIn.GotchuAddIn";
        public const string PayloadResource = "Gotchu.Setup.payload.Gotchu.AddIn.dll";
        private const string SettingsPath = @"Software\BeSuaIT\Gotchu";

        public static string Version3
        {
            get
            {
                object[] attrs = typeof(InstallerEngine).Assembly.GetCustomAttributes(typeof(AssemblyInformationalVersionAttribute), false);
                if (attrs.Length > 0) return ((AssemblyInformationalVersionAttribute)attrs[0]).InformationalVersion;
                return typeof(InstallerEngine).Assembly.GetName().Version.ToString(3);
            }
        }

        public static string Version4
        {
            get { return typeof(InstallerEngine).Assembly.GetName().Version.ToString(4); }
        }

        public static string InstallDir
        {
            get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Gotchu"); }
        }

        public static string TargetDll
        {
            get { return Path.Combine(InstallDir, "Gotchu.AddIn.dll"); }
        }

        public static bool IsWordRunning()
        {
            try
            {
                return Process.GetProcessesByName("WINWORD").Length > 0;
            }
            catch
            {
                return false;
            }
        }

        /// <summary>Trả về "x64", "x86" hoặc "none".</summary>
        public static string DetectOfficePlatform()
        {
            foreach (string path in new[]
            {
                @"SOFTWARE\Microsoft\Office\ClickToRun\Configuration",
                @"SOFTWARE\WOW6432Node\Microsoft\Office\ClickToRun\Configuration"
            })
            {
                try
                {
                    using (RegistryKey key = Registry.LocalMachine.OpenSubKey(path))
                    {
                        if (key != null)
                        {
                            string platform = Convert.ToString(key.GetValue("Platform"));
                            if (!string.IsNullOrEmpty(platform))
                            {
                                platform = platform.ToLowerInvariant();
                                if (platform == "x64") return "x64";
                                if (platform == "x86") return "x86";
                            }
                        }
                    }
                }
                catch
                {
                    // thử nguồn khác
                }
            }

            try
            {
                string pf = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles);
                string pf86 = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86);
                bool win64 = File.Exists(Path.Combine(pf, @"Microsoft Office\root\Office16\WINWORD.EXE"));
                bool win86 = File.Exists(Path.Combine(pf86, @"Microsoft Office\root\Office16\WINWORD.EXE"));
                if (win86 && !win64) return "x86";
                if (win64) return "x64";
                if (win86) return "x86";
            }
            catch
            {
                // ignored
            }
            return "none";
        }

        public static InstalledInfo GetInstalledInfo()
        {
            InstalledInfo info = new InstalledInfo();
            try
            {
                using (RegistryKey key = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Office\Word\Addins\" + ProgId))
                {
                    info.Registered = key != null && File.Exists(TargetDll);
                }
                using (RegistryKey key = Registry.CurrentUser.OpenSubKey(SettingsPath))
                {
                    if (key != null)
                    {
                        info.Version = Convert.ToString(key.GetValue("InstalledVersion"));
                        info.Language = Convert.ToString(key.GetValue("Language"));
                    }
                }
            }
            catch
            {
                // coi như chưa cài
            }
            if (string.IsNullOrEmpty(info.Version))
            {
                try
                {
                    if (File.Exists(TargetDll))
                    {
                        FileVersionInfo fvi = FileVersionInfo.GetVersionInfo(TargetDll);
                        string v = !string.IsNullOrEmpty(fvi.ProductVersion) ? fvi.ProductVersion : fvi.FileVersion;
                        if (!string.IsNullOrEmpty(v)) info.Version = v.Trim();
                    }
                }
                catch
                {
                    // giữ null nếu không đọc được
                }
            }
            if (info.Language != "vi" && info.Language != "en") info.Language = null;
            return info;
        }

        public static byte[] ReadPayload()
        {
            using (Stream stream = typeof(InstallerEngine).Assembly.GetManifestResourceStream(PayloadResource))
            {
                if (stream == null) throw new InvalidOperationException(SetupStrings.T("install.payload_missing"));
                using (MemoryStream copy = new MemoryStream())
                {
                    stream.CopyTo(copy);
                    return copy.ToArray();
                }
            }
        }

        public static void Install(string language)
        {
            byte[] payload = ReadPayload();
            Directory.CreateDirectory(InstallDir);
            File.WriteAllBytes(TargetDll, payload);

            string codeBase = "file:///" + TargetDll.Replace('\\', '/');
            using (RegistryKey inproc = Registry.CurrentUser.CreateSubKey(@"Software\Classes\CLSID\" + Clsid + @"\InprocServer32"))
            {
                inproc.SetValue("", "mscoree.dll");
                inproc.SetValue("ThreadingModel", "Both");
                inproc.SetValue("Class", ClassName);
                inproc.SetValue("Assembly", "Gotchu.AddIn, Version=" + Version4 + ", Culture=neutral, PublicKeyToken=null");
                inproc.SetValue("RuntimeVersion", "v4.0.30319");
                inproc.SetValue("CodeBase", codeBase);
            }
            using (RegistryKey prog = Registry.CurrentUser.CreateSubKey(@"Software\Classes\" + ProgId))
            {
                prog.SetValue("", Clsid);
            }
            using (RegistryKey progClsid = Registry.CurrentUser.CreateSubKey(@"Software\Classes\" + ProgId + @"\CLSID"))
            {
                progClsid.SetValue("", Clsid);
            }
            using (RegistryKey addin = Registry.CurrentUser.CreateSubKey(@"Software\Microsoft\Office\Word\Addins\" + ProgId))
            {
                addin.SetValue("FriendlyName", "Gọt Chữ");
                addin.SetValue("Description", "Chuẩn hóa ký tự, dấu câu và thể thức văn bản tiếng Việt theo Quy định chung, Nghị định 30/2020/NĐ-CP và APA 7.");
                addin.SetValue("LoadBehavior", 3, RegistryValueKind.DWord);
                addin.SetValue("CommandLineSafe", 0, RegistryValueKind.DWord);
            }
            using (RegistryKey settings = Registry.CurrentUser.CreateSubKey(SettingsPath))
            {
                settings.SetValue("InstalledVersion", Version3);
                settings.SetValue("Language", language == "en" ? "en" : "vi");
            }
        }

        public static void Uninstall()
        {
            DeleteKeyTree(@"Software\Microsoft\Office\Word\Addins\" + ProgId);
            DeleteKeyTree(@"Software\Classes\" + ProgId);
            DeleteKeyTree(@"Software\Classes\CLSID\" + Clsid);
            DeleteKeyTree(SettingsPath);
            try
            {
                if (Directory.Exists(InstallDir)) Directory.Delete(InstallDir, true);
            }
            catch
            {
                // Tệp có thể đang bị khóa; bỏ qua để không chặn gỡ cài đặt.
            }
        }

        private static void DeleteKeyTree(string path)
        {
            try
            {
                Registry.CurrentUser.DeleteSubKeyTree(path, false);
            }
            catch
            {
                // bỏ qua khóa không tồn tại / không xóa được
            }
        }
    }
}
