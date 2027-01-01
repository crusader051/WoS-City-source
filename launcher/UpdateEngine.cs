using System;
using System.Collections;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;

static class UpdateEngine
{
    public const string Api = "https://api.github.com/repos/crusader051/WoS-City-source/releases?per_page=30";
    const string Prefix = "image/pc/";
    const string Marker = "wos-city/update.json";
    const long MaxZip = 2147483648L, MaxExtract = 4294967296L;
    static readonly JavaScriptSerializer Json = new JavaScriptSerializer { MaxJsonLength=8*1024*1024, RecursionLimit=64 };
    static readonly HashSet<string> KeepSettings = new HashSet<string>(new string[]{"sm3air.txt","sm3anim.txt","swingfeel.txt"},StringComparer.OrdinalIgnoreCase);
    static readonly string[] Important = {"wos9.dll","dxvk9.dll","fonts.bin","texts.bin","texts-en.bin","wos-city/L19.PCPACK","wos-city/files.txt"};
    public sealed class Release { public string Tag, Name, Url, Digest, Published; public long Size; public bool Preview; }
    public sealed class Installed { public string Tag, Digest, Published; public Dictionary<string,string> Hashes = new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase); }
    static string S(Dictionary<string,object> d,string k) {object v;return d.TryGetValue(k,out v)&&v!=null?Convert.ToString(v,CultureInfo.InvariantCulture):"";}
    static bool B(Dictionary<string,object>d,string k){return String.Equals(S(d,k),"True",StringComparison.OrdinalIgnoreCase);}
    static bool HashOk(string h){return Regex.IsMatch(h??"","^[a-fA-F0-9]{64}$");}
    static string Hex(byte[] b){return BitConverter.ToString(b).Replace("-","").ToLowerInvariant();}
    public static string HashFile(string p){using(var f=File.OpenRead(p))using(var h=SHA256.Create())return Hex(h.ComputeHash(f));}
    static string HashBytes(byte[] b){using(var h=SHA256.Create())return Hex(h.ComputeHash(b));}
    static bool HashEquals(string a,string b){return HashOk(a)&&HashOk(b)&&String.Equals(a,b,StringComparison.OrdinalIgnoreCase);}
    public static Release ParseLatest(string json)
    {
        var releases=Json.DeserializeObject(json) as object[];
        if(releases==null)throw new IOException("Invalid GitHub releases response.");
        var result=new List<Release>();
        foreach(var item in releases){
            var r=item as Dictionary<string,object>;if(r==null||B(r,"draft"))continue;
            string tag=S(r,"tag_name"),published=S(r,"published_at");DateTimeOffset dt;
            if(!Regex.IsMatch(tag,@"^[vVwW]?\d+(?:\.\d+){0,3}(?:[-._][A-Za-z0-9]+)*$")||!DateTimeOffset.TryParse(published,CultureInfo.InvariantCulture,DateTimeStyles.AssumeUniversal,out dt))continue;
            object raw;if(!r.TryGetValue("assets",out raw))continue;var assets=raw as object[];if(assets==null)continue;
            var viable=new List<Release>();
            foreach(var a0 in assets){var a=a0 as Dictionary<string,object>;if(a==null)continue;string name=S(a,"name"),url=S(a,"browser_download_url"),digest=S(a,"digest");long size;
                if(!Regex.IsMatch(name,@"^WoS-City-[A-Za-z0-9._-]+\.zip$",RegexOptions.IgnoreCase)||name.IndexOf("source",StringComparison.OrdinalIgnoreCase)>=0||name.IndexOf("launcher",StringComparison.OrdinalIgnoreCase)>=0)continue;
                if(!String.Equals(S(a,"state"),"uploaded",StringComparison.OrdinalIgnoreCase)||!Int64.TryParse(S(a,"size"),out size)||size<=0||size>MaxZip)continue;
                Uri u;if(!Uri.TryCreate(url,UriKind.Absolute,out u)||u.Scheme!="https"||u.Host!="github.com"||u.Query.Length!=0||Uri.UnescapeDataString(u.AbsolutePath)!="/crusader051/WoS-City-source/releases/download/"+tag+"/"+name)continue;
                if(!digest.StartsWith("sha256:",StringComparison.OrdinalIgnoreCase)||!HashOk(digest.Substring(7)))continue;
                viable.Add(new Release{Tag=tag,Name=name,Url=url,Digest=digest.Substring(7).ToLowerInvariant(),Size=size,Published=dt.ToString("o",CultureInfo.InvariantCulture),Preview=B(r,"prerelease")});
            }
            if(viable.Count>1)throw new IOException("Release "+tag+" has multiple matching mod ZIP files. Publish one WoS-City-<version>.zip.");
            if(viable.Count==1)result.Add(viable[0]);
        }
        if(result.Count==0)throw new IOException("No published WoS City ZIP with SHA-256 found on GitHub.");
        return result.OrderByDescending(x=>DateTimeOffset.Parse(x.Published,CultureInfo.InvariantCulture)).First();
    }
    static bool TrustedRedirect(Uri u){return u.Scheme=="https"&&u.IsDefaultPort&&u.UserInfo.Length==0&&(u.Host=="github.com"||u.Host=="api.github.com"||u.Host=="release-assets.githubusercontent.com"||u.Host=="objects.githubusercontent.com"||u.Host=="github-releases.githubusercontent.com");}
    static HttpWebResponse Connect(string url,bool api)
    {
        ServicePointManager.SecurityProtocol=(SecurityProtocolType)3072;
        Uri u=new Uri(url);for(int i=0;i<6;i++){
            if(!TrustedRedirect(u))throw new IOException("Untrusted GitHub redirect.");
            var req=(HttpWebRequest)WebRequest.Create(u);req.UserAgent="WoS-City-Launcher/1.1";req.Accept=api?"application/vnd.github+json":"application/octet-stream";req.AllowAutoRedirect=false;req.Timeout=30000;req.ReadWriteTimeout=60000;
            if(api)req.Headers["X-GitHub-Api-Version"]="2022-11-28";
            var response=(HttpWebResponse)req.GetResponse();int code=(int)response.StatusCode;
            if(code>=300&&code<400){string loc=response.Headers["Location"];response.Dispose();if(String.IsNullOrEmpty(loc))throw new IOException("Empty redirect.");u=new Uri(u,loc);continue;}
            if(code!=200){response.Dispose();throw new IOException("GitHub returned "+code);}
            return response;
        }throw new IOException("Too many redirects.");
    }
    public static Release Latest(){using(var r=Connect(Api,true))using(var st=r.GetResponseStream())using(var memory=new MemoryStream()){var b=new byte[32768];int n;while((n=st.Read(b,0,b.Length))>0){if(memory.Length+n>8*1024*1024)throw new IOException("GitHub response too large.");memory.Write(b,0,n);}return ParseLatest(Encoding.UTF8.GetString(memory.ToArray()));}}
    static void Download(Release rel,string dest,Action<string> progress)
    {
        using(var r=Connect(rel.Url,false))using(var s=r.GetResponseStream())using(var f=new FileStream(dest,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
            if(r.ContentLength>=0&&r.ContentLength!=rel.Size)throw new IOException("Release size changed.");
            var b=new byte[128*1024];int n,last=-1;long got=0;while((n=s.Read(b,0,b.Length))>0){got+=n;if(got>rel.Size||got>MaxZip)throw new IOException("Download exceeds expected size.");f.Write(b,0,n);int p=(int)(got*100/rel.Size);if(p!=last){progress("Downloading "+rel.Tag+" — "+p+"%");last=p;}}
            if(got!=rel.Size)throw new IOException("Incomplete download.");f.Flush(true);
        }
        if(!HashEquals(HashFile(dest),rel.Digest))throw new IOException("SHA-256 verification failed. Nothing installed.");
    }
    static string Normalize(string rel)
    {
        rel=rel.Replace('\\','/');if(String.IsNullOrEmpty(rel)||rel.Length>240||rel.StartsWith("/")||rel.Contains(":")||rel.IndexOf('\0')>=0)throw new IOException("Unsafe path in update.");
        foreach(string part in rel.Split('/')){if(part==""||part=="."||part==".."||part.EndsWith(".")||part.EndsWith(" ")||part.IndexOfAny(Path.GetInvalidFileNameChars())>=0||Regex.IsMatch(part,@"^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\.|$)",RegexOptions.IgnoreCase))throw new IOException("Unsafe ZIP path: "+rel);}
        return rel;
    }
    public static bool Allowed(string rel)
    {
        var s=rel.ToLowerInvariant();
        if(s.EndsWith(".original")||s.EndsWith(".bak")||s.Contains("/cache/")||s.EndsWith(".log"))return false;
        if(s.StartsWith("menu/")||s.StartsWith("sm3fac5/"))return true;
        if(s.StartsWith("wos-city/"))return new[]{"wos-city/l19.pcpack","wos-city/dxvk-license.txt","wos-city/imgui-license.txt","wos-city/files.txt"}.Contains(s);
        return Regex.IsMatch(s,@"^(?:wos9\.dll|dxvk9\.dll|(?:block|modules|streets|units|lamps|fonts|glyphs|glyphs-big|marks|texts|texts-en|sm3anim|sm3dodge|suitgame|suitpull)\.bin|(?:sm3air|sm3anim|swingfeel)\.txt|panel\d+\.bgr)$");
    }
    static string Under(string root,string rel)
    {
        root=Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar);string path=Path.GetFullPath(Path.Combine(root,rel.Replace('/',Path.DirectorySeparatorChar)));
        if(!path.StartsWith(root+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("Path outside game directory.");
        for(string cur=path;cur.Length>=root.Length;cur=Path.GetDirectoryName(cur)){if(File.Exists(cur)||Directory.Exists(cur)){if((File.GetAttributes(cur)&FileAttributes.ReparsePoint)!=0)throw new IOException("Linked path: "+cur);}if(cur.Equals(root,StringComparison.OrdinalIgnoreCase))break;}
        return path;
    }
    public static Installed ReadInstalled(string pc){try{string f=Under(pc,Marker);if(!File.Exists(f)||new FileInfo(f).Length>65536)return null;var m=Json.Deserialize<Installed>(File.ReadAllText(f));return m!=null&&HashOk(m.Digest)&&m.Hashes!=null?m:null;}catch{return null;}}
    public static bool IsCurrent(string pc,Release rel){var a=ReadInstalled(pc);if(a==null||!HashEquals(a.Digest,rel.Digest))return false;foreach(var n in Important){string h;string p=Under(pc,n);if(!a.Hashes.TryGetValue(n,out h)||!File.Exists(p)||!HashEquals(h,HashFile(p)))return false;}return true;}
    public static bool TrustedHash(string pc,string file,string observed){try{var a=ReadInstalled(pc);string h;return a!=null&&a.Hashes.TryGetValue(file,out h)&&HashEquals(h,observed);}catch{return false;}}
    static byte[] ReadSmall(ZipArchiveEntry e,int limit){if(e==null||e.Length>limit)throw new IOException("Missing or excessive mod manifest.");using(var m=new MemoryStream())using(var s=e.Open()){s.CopyTo(m);return m.ToArray();}}
    sealed class Write {public string Rel,Stage,Dest,Backup;public bool Existed,Done;}
    static string WorkDir(string pc){string x=Under(pc,"wos-city-update-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(x);return x;}
    static void Clean(string root,string stage){if(!Path.GetFullPath(stage).StartsWith(Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar)+Path.DirectorySeparatorChar+"wos-city-update-",StringComparison.OrdinalIgnoreCase))throw new IOException("Unexpected staging directory.");if(Directory.Exists(stage))Directory.Delete(stage,true);}
    static void Apply(string pc,Release rel,string zip,string work,Func<bool> running,Action<string> progress,ref bool retain)
    {
        if(!File.Exists(Under(pc,"Spider-Man Web of Shadows.exe")))throw new IOException("Select the original game EXE first.");
        if(running())throw new IOException("Close Web of Shadows before updating.");
        progress("Verifying "+rel.Tag+"...");
        if(new FileInfo(zip).Length!=rel.Size||!HashEquals(HashFile(zip),rel.Digest))throw new IOException("Archive SHA-256 does not match GitHub.");
        var plan=new List<Write>();var installed=new Installed{Tag=rel.Tag,Digest=rel.Digest,Published=rel.Published};
        using(var z=ZipFile.OpenRead(zip)){
            if(z.Entries.Count>4096)throw new IOException("Too many files.");
            var manifestBytes=ReadSmall(z.GetEntry(Prefix+"wos-city/files.txt"),1024*1024);
            var manifest=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach(var raw in Encoding.UTF8.GetString(manifestBytes).TrimStart('\uFEFF').Split(new[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries)){string name=Normalize(raw.Trim());if(!Allowed(name))throw new IOException("Not a mod-owned path: "+name);manifest.Add(name);}
            var seen=new HashSet<string>(StringComparer.OrdinalIgnoreCase);long total=0;
            foreach(var e in z.Entries){if(e.FullName.EndsWith("/")||e.FullName.EndsWith("\\"))continue;
                if(!e.FullName.StartsWith(Prefix,StringComparison.OrdinalIgnoreCase))continue;
                string name=Normalize(e.FullName.Substring(Prefix.Length));
                if(!manifest.Contains(name)||!Allowed(name)||!seen.Add(name))throw new IOException("Unexpected or duplicate ZIP path: "+name);
                if(e.Length<0||e.Length>MaxExtract||(total+=e.Length)>MaxExtract)throw new IOException("Archive is too large.");
                var dest=Under(pc,name);if(Directory.Exists(dest))throw new IOException("File conflicts with directory: "+name);
                if(KeepSettings.Contains(name)&&File.Exists(dest))continue;
                string stage=Under(work,"new/"+name),backup=Under(work,"old/"+name);
                Directory.CreateDirectory(Path.GetDirectoryName(stage));
                using(var f=new FileStream(stage,FileMode.CreateNew,FileAccess.Write,FileShare.None))using(var s=e.Open())s.CopyTo(f);
                if(new FileInfo(stage).Length!=e.Length)throw new IOException("Truncated ZIP entry.");
                var h=HashFile(stage);
                if(Important.Contains(name,StringComparer.OrdinalIgnoreCase))installed.Hashes[name]=h;
                if(File.Exists(dest)&&new FileInfo(dest).Length==e.Length&&HashEquals(HashFile(dest),h))continue;
                plan.Add(new Write{Rel=name,Stage=stage,Dest=dest,Backup=backup,Existed=File.Exists(dest)});
            }
            foreach(var n in Important)if(!seen.Contains(n)||!installed.Hashes.ContainsKey(n))throw new IOException("Missing required mod file: "+n);
        }
        // The running update-capable launcher is deliberately not replaced by an older EXE included in the ZIP.
        string mark=Under(pc,Marker),ms=Under(work,"new/"+Marker);Directory.CreateDirectory(Path.GetDirectoryName(ms));
        File.WriteAllText(ms,Json.Serialize(installed),new UTF8Encoding(false));
        plan.Add(new Write{Rel=Marker,Stage=ms,Dest=mark,Backup=Under(work,"old/"+Marker),Existed=File.Exists(mark)});
        if(running())throw new IOException("Close Web of Shadows before installing the update.");
        progress("Installing "+rel.Tag+"...");
        try{
            int n=0;foreach(var f in plan){
                if(running())throw new IOException("The game was opened during update. Rolling back.");
                Under(pc,f.Rel);Directory.CreateDirectory(Path.GetDirectoryName(f.Dest));Directory.CreateDirectory(Path.GetDirectoryName(f.Backup));
                if(f.Existed){if(!File.Exists(f.Dest))throw new IOException("Update target changed: "+f.Rel);File.Replace(f.Stage,f.Dest,f.Backup,true);}
                else{if(File.Exists(f.Dest))throw new IOException("Update target appeared: "+f.Rel);File.Move(f.Stage,f.Dest);}
                f.Done=true;if((++n%15)==0)progress("Installing "+rel.Tag+" — "+n+"/"+plan.Count);
            }
        }catch(Exception original){
            var failed=new List<string>();foreach(var f in plan.Where(x=>x.Done).Reverse()){try{Under(pc,f.Rel);if(f.Existed){if(File.Exists(f.Dest))File.Replace(f.Backup,f.Dest,null,true);else File.Move(f.Backup,f.Dest);}else if(File.Exists(f.Dest))File.Delete(f.Dest);}catch{failed.Add(f.Rel);}}
            if(failed.Count>0){retain=true;throw new IOException("Update failed; recovery files retained at "+work+". "+String.Join(", ",failed),original);}
            throw new IOException("Update failed; previous mod restored. "+original.Message,original);
        }
        progress("Updated to "+rel.Tag+".");
    }
    public static string Run(string pc,Func<bool> running,Action<string> progress)
    {
        if(running())throw new IOException("Close Web of Shadows before updating.");
        var rel=Latest();if(IsCurrent(pc,rel))return "You already have "+rel.Tag+".";
        var old=ReadInstalled(pc);DateTimeOffset a,b;if(old!=null&&DateTimeOffset.TryParse(old.Published,out a)&&DateTimeOffset.TryParse(rel.Published,out b)&&b<a)throw new IOException("GitHub has an older release. Existing files were not changed.");
        string work=WorkDir(pc);bool retain=false;
        try{string z=Under(work,"release.zip");Download(rel,z,progress);Apply(pc,rel,z,work,running,progress,ref retain);return "Update complete: "+rel.Tag+(rel.Preview?" (pre-release)":"")+". Press Play.";}
        finally{if(!retain)try{Clean(pc,work);}catch{}}
    }
    public static string TestLocal(string pc,string zip,string tag,string digest,Action<string> progress,Func<bool> running=null)
    {var rel=new Release{Tag=tag,Name=Path.GetFileName(zip),Digest=digest,Size=new FileInfo(zip).Length,Published=DateTimeOffset.UtcNow.ToString("o")};if(IsCurrent(pc,rel))return "Already installed";string work=WorkDir(pc);bool retain=false;try{Apply(pc,rel,zip,work,running??(()=>false),progress,ref retain);return "Test update complete";}finally{if(!retain)Clean(pc,work);}}
}
