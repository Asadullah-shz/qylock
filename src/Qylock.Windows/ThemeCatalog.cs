using System.Text;
namespace Qylock.Windows;
public static class ThemeCatalog {
 public static IReadOnlyList<ThemeItem> Load(string root) {
  if(!Directory.Exists(root)) return [];
  return Directory.EnumerateDirectories(root).Select(Create).Where(x=>x is not null).Cast<ThemeItem>().OrderBy(x=>x.Name,StringComparer.CurrentCultureIgnoreCase).ToArray();
 }
 static ThemeItem? Create(string dir) {
  var id=Path.GetFileName(dir); var metadata=Path.Combine(dir,"metadata.desktop");
  var data=File.Exists(metadata)?Parse(metadata):new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
  var preview=new[]{"preview.jpg","preview.png","screenshot.png","background.png"}.Select(x=>Path.Combine(dir,x)).FirstOrDefault(File.Exists);
  if(preview is null) return null;
  return new ThemeItem { Id=id, Name=data.GetValueOrDefault("Name",Humanize(id)), Description=data.GetValueOrDefault("Description","Original Qylock theme preview."), Author=data.GetValueOrDefault("Author","Qylock contributor"), DirectoryPath=dir, PreviewPath=preview };
 }
 static Dictionary<string,string> Parse(string path) {
  var d=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
  foreach(var line in File.ReadLines(path,Encoding.UTF8)){var s=line.Trim();if(s.Length==0||s.StartsWith('#')||s.StartsWith('['))continue;var i=s.IndexOf('=');if(i>0)d[s[..i].Trim()]=s[(i+1)..].Trim();}
  return d;
 }
 static string Humanize(string id)=>string.Join(' ',id.Replace('_','-').Split('-',StringSplitOptions.RemoveEmptyEntries).Select(x=>char.ToUpperInvariant(x[0])+x[1..]));
}