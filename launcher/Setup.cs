// Setup.cs : puts the mod into a bare game at the first start, and takes it out again. The game's exe is never shipped: the player's own file is changed
// (exe.patch = places and new bytes, bound to the SHA-1 of the one version the mod knows), the untouched one stays beside it as *.original.
using System;using System.IO;using System.Linq;using System.Reflection;using System.Security.Cryptography;
static class Setup{
 const string Bak=".original";
 static string Sha(byte[] b){using(var h=SHA1.Create())return BitConverter.ToString(h.ComputeHash(b));}
 static void Swap(string file,byte[] now){   // written beside it first, so a lack of space or of rights cannot leave half a file
  string t=file+".new",bak=file+Bak;File.WriteAllBytes(t,now);if(!File.Exists(bak))File.Copy(file,bak);File.Delete(file);File.Move(t,file);}
 // null = the mod is in place; else what is wrong
 public static string Install(string exe){
  byte[] p;using(var s=Assembly.GetExecutingAssembly().GetManifestResourceStream("exe.patch"))using(var m=new MemoryStream()){s.CopyTo(m);p=m.ToArray();}
  try{string pc=Path.GetDirectoryName(exe);byte[] b=File.ReadAllBytes(exe);string have=Sha(b),was=BitConverter.ToString(p,4,20),want=BitConverter.ToString(p,24,20);if(have==want)return null;
   if(have!=was)return "Другая версия игры: мод понимает только Spider-Man Web of Shadows.exe версии 1.1 (13 867 566 байт). Файл не изменён.";
   if(!File.Exists(Path.Combine(pc,"wos9.dll"))||!File.Exists(Path.Combine(pc,"dxvk9.dll")))return "Файлы мода распакованы не полностью. Распакуй архив в папку игры ещё раз.";
   int o=44,n=BitConverter.ToInt32(p,o);o+=4;for(int i=0;i<n;i++){int at=BitConverter.ToInt32(p,o),l=BitConverter.ToInt32(p,o+4);Buffer.BlockCopy(p,o+8,b,at,l);o+=8+l;}
   if(Sha(b)!=want)return "Файл игры не сошёлся после правки. Ничего не изменено.";
   string l19=Path.Combine(pc,"packs","L19.PCPACK"),mine=Path.Combine(pc,"wos-city","L19.PCPACK");if(File.Exists(mine)&&File.Exists(l19)&&!File.Exists(l19+Bak))Swap(l19,File.ReadAllBytes(mine));
   Swap(exe,b);return null;}
  catch(UnauthorizedAccessException){return "Windows не даёт менять файлы в этой папке. Перенеси игру из Program Files в обычную папку, например C:\\Games, и запусти снова.";}
  catch(IOException x){return x.Message;}}
 public static string Remove(string exe){
  try{string pc=Path.GetDirectoryName(exe),list=Path.Combine(pc,"wos-city","files.txt");foreach(string f in new[]{exe,Path.Combine(pc,"packs","L19.PCPACK")})if(File.Exists(f+Bak)){File.Copy(f+Bak,f,true);File.Delete(f+Bak);}
   if(!File.Exists(list))return "Нет списка файлов мода: wos-city\\files.txt. Файлы игры возвращены.";
   string root=Path.GetFullPath(pc)+"\\";foreach(string l in File.ReadAllLines(list)){if(l.Trim()=="")continue;string f=Path.GetFullPath(Path.Combine(pc,l.Trim()));if(f.StartsWith(root,StringComparison.OrdinalIgnoreCase)&&File.Exists(f))File.Delete(f);}
   foreach(string f in new[]{"modern.log","modern.ini","Spider-Man Web of Shadows_d3d9.log","menu\\webmenu.log","menu\\title\\webmenu.log"}){string q=Path.Combine(pc,f);if(File.Exists(q))File.Delete(q);}
   foreach(string f in new[]{"menu","sm3fac5","wos-city"}){var d=new DirectoryInfo(Path.Combine(pc,f));if(d.Exists&&(d.Attributes&FileAttributes.ReparsePoint)==0)d.Delete(true);}return null;}   // folders of the mod alone, with the cache its menu made
  catch(UnauthorizedAccessException){return "Windows не даёт менять файлы в этой папке.";}catch(IOException x){return x.Message;}}
}
