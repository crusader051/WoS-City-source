// Classic 1.0.1. The profile pins the PE layout, code, imports, hook
// targets, DLL vtables, globals and resources to the validated 1.1 image.
using System;using System.IO;using System.Linq;using System.Reflection;using System.Security.Cryptography;
static class Setup{
 const string Bak=".original";
 static string Sha(byte[] b){using(var h=SHA1.Create())return BitConverter.ToString(h.ComputeHash(b));}
 static string Digest(byte[] b){using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(b)).Replace("-","");}
 static int I(byte[] b,int o){return BitConverter.ToInt32(b,o);}
 static bool Same(byte[] b,int i,byte[] a,int j,int n){for(int k=0;k<n;k++)if(b[i+k]!=a[j+k])return false;return true;}
 static string Profile(byte[] b,byte[] p,out bool installed){
  installed=false;
  if(b.Length!=13867566||b[0]!=77||b[1]!=90||I(b,60)!=0x110||I(b,0x110)!=0x4550||I(b,0x114)!=0x5014c||
    BitConverter.ToUInt16(b,0x128)!=0x10b||I(b,0x144)!=0x400000)return "PE32 layout";
  // Accept only differences in COFF timestamp, CheckSum, pre-existing
  // LAA bit and the non-loaded overlay. No wildcard inside any section.
  byte[] q=(byte[])b.Clone();
  Array.Clear(q,0x118,4);Array.Clear(q,0x168,4);q[0x126]&=0xdf;
  Array.Clear(q,0xd39000,q.Length-0xd39000);
  byte[] original=Convert.FromBase64String("A2J6YDMv7v/yD1zB8g9cwcXz7P+EwA+VwfMPEE0ofn1+fQ8v2nYF8w8Rk6ABAAAPL9l2BfMPEYukAQAADy/RdgXzDxGLoAEAAC/RdgXzDxGDpAEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAGQzZA==");
  bool clean=true,done=true;int at=48,old=0;
  if(I(p,44)!=33||Digest(p)!="8F51050C36DD108964B8468AA9476089DC84C7845D2FB5C0C7E7DB4ACC1EB458")return "exe.patch";
  for(int n=0;n<33;n++){
   int o=I(p,at),l=I(p,at+4);at+=8;
   bool before=Same(q,o,original,old,l),after=Same(b,o,p,at,l);
   if(!before&&!after)return "unexpected bytes +0x"+o.ToString("X");
   clean&=before;done&=after;
   Buffer.BlockCopy(original,old,q,o,l);old+=l;at+=l;
  }
  if(!clean&&!done)return "partial patch";
  if(Digest(q)!="42334E63F5A37944B8463D1463BC4A98C2E57D40E26A08EC13F15AEE2991DAAD")return "image, sections or hook signatures";
  installed=done;return null;
 }
 static void Replace(string path,byte[] now,byte[] expected){
  string tmp=path+"."+Guid.NewGuid().ToString("N")+".tmp";
  try{File.WriteAllBytes(tmp,now);
   if(!File.ReadAllBytes(tmp).SequenceEqual(now)||!File.ReadAllBytes(path).SequenceEqual(expected))throw new IOException("Changed during install: "+path);
   File.Replace(tmp,path,null);
  }finally{if(File.Exists(tmp))File.Delete(tmp);}
 }
 static void Backup(string path,byte[] contents){
  string bak=path+Bak;if(!File.Exists(bak))File.Copy(path,bak,false);
  if(!File.ReadAllBytes(bak).SequenceEqual(contents))throw new IOException("Backup mismatch: "+bak);
 }
 static void NoLink(string path){
  if((File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)throw new IOException("Linked path: "+path);
 }
 static byte[] Patch(){
  using(var s=Assembly.GetExecutingAssembly().GetManifestResourceStream("exe.patch"))using(var m=new MemoryStream()){s.CopyTo(m);return m.ToArray();}
 }

 // Read exports as data only. Never load the candidate DLL into the installer.
 static int Raw(byte[] b,int pe,int rva,int count,bool code){
  if(rva<=0||count<=0)throw new InvalidDataException();
  int sec=pe+24+BitConverter.ToUInt16(b,pe+20);
  for(int i=0;i<BitConverter.ToUInt16(b,pe+6);i++,sec+=40){
   long delta=(long)rva-I(b,sec+12),pos=I(b,sec+20)+delta;
   if(delta>=0&&delta+count<=I(b,sec+16)&&pos>=0&&pos+count<=b.Length&&(!code||(I(b,sec+36)&0x20000000)!=0))return (int)pos;
  }
  throw new InvalidDataException();
 }
 static bool Exports(string path,params string[] names){
  try{
   byte[] b=File.ReadAllBytes(path);int pe=I(b,60);
   if(b[0]!=77||b[1]!=90||pe<64||I(b,pe)!=0x4550||BitConverter.ToUInt16(b,pe+4)!=332||BitConverter.ToUInt16(b,pe+24)!=267)return false;
   int dir=I(b,pe+120),d=Raw(b,pe,dir,40,false),n=I(b,d+24),nf=I(b,d+20);
   if(n<1||n>65536||nf<1||nf>65536)return false;
   int f=Raw(b,pe,I(b,d+28),nf*4,false),a=Raw(b,pe,I(b,d+32),n*4,false),o=Raw(b,pe,I(b,d+36),n*2,false);
   foreach(string key in names){
    byte[] token=System.Text.Encoding.ASCII.GetBytes(key+"\0");bool found=false;
    for(int i=0;i<n;i++){
     int r=I(b,a+i*4);if(b[Raw(b,pe,r,1,false)]!=token[0]||!Same(b,Raw(b,pe,r,token.Length,false),token,0,token.Length))continue;
     int index=BitConverter.ToUInt16(b,o+i*2);if(index>=nf)return false;
     int addr=I(b,f+4*index);if(addr>=dir&&(long)addr-dir<I(b,pe+124))return false;
     Raw(b,pe,addr,1,true);found=true;break;
    }
    if(!found)return false;
   }
   return true;
  }catch(Exception){return false;}
 }
 public static string Install(string exe){
  try{
   string pc=Path.GetDirectoryName(exe);NoLink(exe);
   byte[] p=Patch(),b=File.ReadAllBytes(exe);bool done;
   string why=Profile(b,p,out done);
   if(why!=null)return "Incompatible WoS 1.1 / EXE unchanged: "+why+"\r\nSHA-1 "+Sha(b).Replace("-","")+"\r\nSHA-256 "+Digest(b);
   foreach(string file in new[]{"wos9.dll","dxvk9.dll","fonts.bin","texts.bin","texts-en.bin","wos-city\\L19.PCPACK"})
    if(!File.Exists(Path.Combine(pc,file)))return "Missing: "+file;
   if(!Exports(Path.Combine(pc,"AWL.dll"),"?GetConfigNumber@Win@Aspyr@@YANPBDN_N@Z","?SetConfigNumber@Win@Aspyr@@YAXPBDN@Z"))return "AWL.dll: incompatible configuration exports. EXE unchanged. SHA-256 "+Digest(b);
   if(!Exports(Path.Combine(pc,"binkw32.dll"),"_BinkOpen@8","_BinkGoto@12"))return "binkw32.dll: incompatible movie exports. EXE unchanged. SHA-256 "+Digest(b);
   if(Digest(File.ReadAllBytes(Path.Combine(pc,"texts.bin")))!="A6648CFAB806E41FE955F12AC453C58D9DA6B73E9CEE6C9E21A81A5E6B4B5F91"&&!UpdateEngine.TrustedHash(pc,"texts.bin",Digest(File.ReadAllBytes(Path.Combine(pc,"texts.bin")))))return "Invalid localization file: texts.bin";
   if(Digest(File.ReadAllBytes(Path.Combine(pc,"texts-en.bin")))!="D45F7867C0FEA0F1F057B95C655002EA4F56140E827D209873A0911726E84666"&&!UpdateEngine.TrustedHash(pc,"texts-en.bin",Digest(File.ReadAllBytes(Path.Combine(pc,"texts-en.bin")))))return "Invalid localization file: texts-en.bin";
   if(Digest(File.ReadAllBytes(Path.Combine(pc,"fonts.bin")))!="DA438C329103C29AC4F1A39848994440C6418830F58A3C2002122976E378FC4A"&&!UpdateEngine.TrustedHash(pc,"fonts.bin",Digest(File.ReadAllBytes(Path.Combine(pc,"fonts.bin")))))return "Invalid localization file: fonts.bin";
   if(done)return null;
   string packs=Path.Combine(pc,"packs"),l19=Path.Combine(packs,"L19.PCPACK"),mine=Path.Combine(pc,"wos-city","L19.PCPACK");
   NoLink(packs);NoLink(l19);
   byte[] now=(byte[])b.Clone();
   for(int i=0,k=48;i<33;i++){int o=I(p,k),l=I(p,k+4);Buffer.BlockCopy(p,k+8,now,o,l);k+=8+l;}
   if(Profile(now,p,out done)!=null||!done||(Sha(b)==BitConverter.ToString(p,4,20)&&Sha(now)!=BitConverter.ToString(p,24,20)))return "Patch verification failed";
   byte[] city=File.ReadAllBytes(l19),mod=File.ReadAllBytes(mine);
   if(Digest(mod)!="00299245C6452957FF116FE4701C89704FCD916F1786106FD6AA0A1CC07D153D"&&!UpdateEngine.TrustedHash(pc,"wos-city/L19.PCPACK",Digest(mod)))return "Bad L19 payload";
   bool change=!city.SequenceEqual(mod);
   if(!change&&!File.Exists(l19+Bak))return "Missing original L19 backup";
   if(File.Exists(exe+Bak)&&!File.ReadAllBytes(exe+Bak).SequenceEqual(b))return "Backup mismatch: "+exe+Bak;
   if(change)Backup(l19,city);Backup(exe,b);
   if(change)Replace(l19,mod,city);
   try{Replace(exe,now,b);}catch{if(change)Replace(l19,city,mod);throw;}
   return null;
  }catch(Exception x){return x.Message;}
 }
 public static string Remove(string exe){
  try{string pc=Path.GetDirectoryName(exe),list=Path.Combine(pc,"wos-city","files.txt");foreach(string f in new[]{exe,Path.Combine(pc,"packs","L19.PCPACK")})if(File.Exists(f+Bak)){NoLink(Path.GetDirectoryName(f));NoLink(f+Bak);if(File.Exists(f)){NoLink(f);Replace(f,File.ReadAllBytes(f+Bak),File.ReadAllBytes(f));}else File.Copy(f+Bak,f);File.Delete(f+Bak);}
   if(!File.Exists(list))return "Нет списка файлов мода: wos-city\\files.txt. Файлы игры возвращены.";
   NoLink(list);if(Digest(File.ReadAllBytes(list))!="8AB6BE434AF0C60BDC795597CFCDC358B02A48FE7460B29D209973C564C48D4E"&&!UpdateEngine.TrustedHash(pc,"wos-city/files.txt",Digest(File.ReadAllBytes(list))))return "Unexpected mod file list. Original game restored.";
   string root=Path.GetFullPath(pc)+"\\";foreach(string l in File.ReadAllLines(list)){if(l.Trim()=="")continue;if(!UpdateEngine.Allowed(l.Trim().Replace((char)92,(char)47)))continue;string f=Path.GetFullPath(Path.Combine(pc,l.Trim()));if(f.StartsWith(root,StringComparison.OrdinalIgnoreCase)&&File.Exists(f)){for(string t=f;t.Length>=root.Length;t=Path.GetDirectoryName(t))NoLink(t);File.Delete(f);}}
   string marker=Path.Combine(pc,"wos-city","update.json");if(File.Exists(marker)){NoLink(marker);File.Delete(marker);}// Keep user settings and any unrelated files.
   return null;}
  catch(UnauthorizedAccessException){return "Windows не даёт менять файлы в этой папке.";}catch(IOException x){return x.Message;}}
}
