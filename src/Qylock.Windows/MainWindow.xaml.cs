using System.IO;
using System.Diagnostics;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media.Imaging;
namespace Qylock.Windows;
public partial class MainWindow:Window {
 readonly List<ThemeItem> all; readonly UserSettings settings;
 public MainWindow(){InitializeComponent();all=ThemeCatalog.Load(Path.Combine(AppContext.BaseDirectory,"Themes")).ToList();settings=UserSettings.Load();ThemeList.ItemsSource=all;ThemeList.SelectedItem=all.FirstOrDefault(t=>t.Id.Equals(settings.SelectedThemeId,StringComparison.OrdinalIgnoreCase))??all.FirstOrDefault();Status.Text=all.Count==0?"No theme previews found. Run from the published package.":$"{all.Count} original theme previews available";}
 void Theme_Changed(object sender,SelectionChangedEventArgs e){if(ThemeList.SelectedItem is not ThemeItem t)return;ThemeName.Text=t.Name;ThemeDescription.Text=t.Description;ThemeAuthor.Text="Designed by "+t.Author;ThemeId.Text=t.Id;try{var b=new BitmapImage();b.BeginInit();b.CacheOption=BitmapCacheOption.OnLoad;b.UriSource=new Uri(t.PreviewPath);b.EndInit();Preview.Source=b;}catch(Exception ex){Preview.Source=null;Status.Text="Preview failed: "+ex.Message;}settings.SelectedThemeId=t.Id;try{settings.Save();}catch(IOException ex){Status.Text="Could not save selection: "+ex.Message;}}
 void Search_Changed(object sender,TextChangedEventArgs e){var q=SearchBox.Text.Trim();var matches=string.IsNullOrEmpty(q)?all:all.Where(t=>t.Name.Contains(q,StringComparison.OrdinalIgnoreCase)||t.Description.Contains(q,StringComparison.OrdinalIgnoreCase)||t.Id.Contains(q,StringComparison.OrdinalIgnoreCase)).ToList();var old=(ThemeList.SelectedItem as ThemeItem)?.Id;ThemeList.ItemsSource=matches;ThemeList.SelectedItem=matches.FirstOrDefault(t=>t.Id==old)??matches.FirstOrDefault();Status.Text=$"{matches.Count} of {all.Count} themes";}
 void Lock_Click(object sender,RoutedEventArgs e){try{WindowsLockService.Lock();}catch(Exception ex){MessageBox.Show(this,ex.Message,"Unable to lock Windows",MessageBoxButton.OK,MessageBoxImage.Error);}}
 void Settings_Click(object sender,RoutedEventArgs e)=>Open("ms-settings:lockscreen");
 void OpenTheme_Click(object sender,RoutedEventArgs e){if(ThemeList.SelectedItem is ThemeItem t)Open(t.DirectoryPath);}
 void Open(string path){try{Process.Start(new ProcessStartInfo(path){UseShellExecute=true});}catch(Exception ex){MessageBox.Show(this,ex.Message,"Could not open",MessageBoxButton.OK,MessageBoxImage.Warning);}}
}