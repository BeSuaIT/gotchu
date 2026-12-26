using System;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Windows.Forms;

namespace Gotchu.AddIn
{
    internal static class RibbonResources
    {
        private const string Prefix = "Gotchu.AddIn.";

        public static string LoadRibbonXml()
        {
            string lang = Localization.Lang == "en" ? "en" : "vi";
            string resource = Prefix + (lang == "en" ? "ribbon.en.xml" : "ribbon.xml");
            Assembly asm = Assembly.GetExecutingAssembly();
            using (Stream stream = asm.GetManifestResourceStream(resource))
            {
                if (stream == null) throw new InvalidOperationException("Không tìm thấy tài nguyên " + resource + " trong add-in.");
                using (StreamReader reader = new StreamReader(stream, System.Text.Encoding.UTF8))
                {
                    return reader.ReadToEnd();
                }
            }
        }

        public static Icon LoadAppIcon()
        {
            try
            {
                Assembly asm = Assembly.GetExecutingAssembly();
                using (Stream stream = asm.GetManifestResourceStream(Prefix + "icons.icon.ico"))
                {
                    if (stream == null) return null;
                    return new Icon(stream);
                }
            }
            catch
            {
                return null;
            }
        }

        public static Image LoadIcon(string fileName)
        {
            Assembly asm = Assembly.GetExecutingAssembly();
            using (Stream stream = asm.GetManifestResourceStream(Prefix + "icons." + fileName))
            {
                if (stream == null) return null;
                // Sao chép vào MemoryStream để Image không giữ stream của manifest resource.
                using (MemoryStream copy = new MemoryStream())
                {
                    stream.CopyTo(copy);
                    copy.Position = 0;
                    return Image.FromStream(copy);
                }
            }
        }
    }

    /// <summary>Chuyển Image thành IPictureDisp để Office hiển thị trên ribbon.</summary>
    internal sealed class PictureConverter : AxHost
    {
        private PictureConverter() : base("") { }

        public static stdole.IPictureDisp Convert(Image image)
        {
            if (image == null) return null;
            return (stdole.IPictureDisp)GetIPictureDispFromPicture(image);
        }
    }
}
