// The EeeKids program for the maintainer's PC: makes an update, tries it in the VM, publishes it, makes the card image.
// Built as EeeKids.exe for the .NET that is part of Windows (C# 5). start.ps1 can start it from this source too. Everything it does goes into the logs folder.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;
using System.Windows.Forms;

[assembly: System.Reflection.AssemblyTitle("EeeKids")]
[assembly: System.Reflection.AssemblyProduct("EeeKids")]
[assembly: System.Reflection.AssemblyDescription("Makes, tries and publishes the updates of the Eee PC")]
[assembly: System.Reflection.AssemblyVersion("1.1.0.0")]
[assembly: System.Runtime.Versioning.TargetFramework(".NETFramework,Version=v4.8", FrameworkDisplayName = ".NET Framework 4.8")]

namespace EeeKids {

class Stop : Exception { public Stop(string s) : base(s) { } }          // something the maintainer can read
class Cancelled : Exception { }

class Package {
    public string V, Name, Notes, Dir, File, Sha;
    public bool Signed, Works, Published, Failed;
}

// ---- the work, without any window ----
class Work {
    public const string Vm = "EeePC-701", Repo = "k0w4l5k1j/eeekids";
    public const int Slow = 3;                                          // measured: about the speed of the real Eee PC 701
    public static readonly bool Win = Path.DirectorySeparatorChar == '\\';
    public readonly string Root, Sys, Base, Key, Updates, Logs, Images, NextFile, SignKey, VBox;
    readonly string site = Environment.GetEnvironmentVariable("EEEKIDS_SITE") ?? "https://github.com/" + Repo + "/releases/latest/download/";
    readonly double pace = Environment.GetEnvironmentVariable("EEEKIDS_PACE") == null ? 1 : 0.02;       // tests don't wait
    readonly object lk = new object();
    public event Action<string> Line = delegate { };
    public event Action<int> Step = delegate { };
    public event Action<string> Detail = delegate { };
    public volatile bool Cancel;
    bool fast;

    public Work(string root) {
        Root = root; Sys = Path.Combine(root, "system"); Base = Path.Combine(Sys, "base"); Key = Path.Combine(Sys, "vm-key");
        Updates = Path.Combine(root, "updates"); Logs = Path.Combine(root, "logs"); Images = Path.Combine(root, "card-image"); NextFile = Path.Combine(Sys, "next.txt");
        SignKey = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), ".ssh", "eeekids-update");
        foreach (string d in new[] { Updates, Logs, Images }) Directory.CreateDirectory(d);
        VBox = FindVBox();
        ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12;
    }
    static string FindVBox() {
        if (!Win) return "VBoxManage";
        var dirs = new List<string>();
        dirs.Add(Environment.GetEnvironmentVariable("VBOX_MSI_INSTALL_PATH"));
        try { dirs.Add(Microsoft.Win32.Registry.GetValue(@"HKEY_LOCAL_MACHINE\SOFTWARE\Oracle\VirtualBox", "InstallDir", null) as string); } catch { }
        dirs.Add(Path.Combine(Environment.GetEnvironmentVariable("ProgramFiles") ?? @"C:\Program Files", @"Oracle\VirtualBox"));
        foreach (string d in dirs) if (!string.IsNullOrEmpty(d) && File.Exists(Path.Combine(d, "VBoxManage.exe"))) return Path.Combine(d, "VBoxManage.exe");
        return null;
    }

    // -- log --
    public string LogFile { get { return Path.Combine(Logs, "eeekids-" + DateTime.Now.ToString("yyyy-MM-dd") + ".log"); } }
    public void Log(string s) {
        lock (lk) { try { File.AppendAllText(LogFile, DateTime.Now.ToString("HH:mm:ss") + "  " + s + Environment.NewLine, new UTF8Encoding(false)); } catch (IOException) { } }
        Line(s);
    }

    // -- programs --
    static string Quote(string a) {
        if (a.Length > 0 && a.IndexOfAny(new[] { ' ', '\t', '"' }) < 0) return a;
        var b = new StringBuilder("\""); int back = 0;
        foreach (char c in a) {
            if (c == '\\') { back++; continue; }
            if (c == '"') { b.Append('\\', back * 2 + 1); } else b.Append('\\', back);
            back = 0; b.Append(c);
        }
        return b.Append('\\', back * 2).Append('"').ToString();
    }
    static string Exe(string n) { return Win ? n + ".exe" : n; }
    public class Out { public int Code; public List<string> Lines = new List<string>(); public string Text { get { return string.Join("\n", Lines.ToArray()).Trim(); } } }
    /// Runs a program without a window. quiet: its lines go only to the caller. seconds: it is ended after that time, so nothing can hang.
    public Out Run(string exe, int seconds, bool quiet, params string[] args) {
        if (Cancel) throw new Cancelled();
        var o = new Out(); var info = new ProcessStartInfo(exe, string.Join(" ", args.Select(Quote).ToArray()));
        info.UseShellExecute = false; info.CreateNoWindow = true; info.RedirectStandardInput = info.RedirectStandardOutput = info.RedirectStandardError = true;
        info.StandardOutputEncoding = info.StandardErrorEncoding = new UTF8Encoding(false); info.WorkingDirectory = Root;
        using (var p = new Process()) {
            p.StartInfo = info;
            p.OutputDataReceived += (s, e) => { if (e.Data == null) return; lock (o) o.Lines.Add(e.Data); if (!quiet && e.Data.Trim() != "") { Log("   " + e.Data); Detail(e.Data.Trim()); } };
            p.ErrorDataReceived += (s, e) => { if (e.Data != null && e.Data.Trim() != "") Log("   " + e.Data); };
            try { p.Start(); } catch (System.ComponentModel.Win32Exception) { throw new Stop("The program " + Path.GetFileName(exe) + " was not found on this PC."); }
            {
                p.StandardInput.Close(); p.BeginOutputReadLine(); p.BeginErrorReadLine();
                var end = DateTime.UtcNow.AddSeconds(seconds);
                while (!p.WaitForExit(200)) {
                    if (!Cancel && DateTime.UtcNow < end) continue;
                    try { p.Kill(); } catch { }
                    p.WaitForExit(3000);
                    if (Cancel) throw new Cancelled();
                    Log("   (no answer after " + seconds + " seconds)"); o.Code = -1; return o;
                }
                p.WaitForExit(); o.Code = p.ExitCode;
            }
        }
        return o;
    }
    void Must(Out o, string why) { if (o.Code != 0) throw new Stop(why); }
    void Pause(double seconds) {
        var end = DateTime.UtcNow.AddSeconds(seconds * pace);
        while (DateTime.UtcNow < end) { if (Cancel) throw new Cancelled(); Thread.Sleep(50); }
    }

    // -- the VM --
    public Out VB(params string[] a) { return Run(VBox, 60, true, a); }
    void MustVB(params string[] a) { var o = VB(a); if (o.Code != 0) throw new Stop("VirtualBox did not do this: " + string.Join(" ", a) + ". The log says why."); }
    public Dictionary<string, string> Info() {
        var d = new Dictionary<string, string>();
        if (VBox == null) return d;
        foreach (string l in VB("showvminfo", Vm, "--machinereadable").Lines) { int i = l.IndexOf('='); if (i > 0) d[l.Substring(0, i).Trim('"')] = l.Substring(i + 1).Trim('"'); }
        return d;
    }
    public string State() { string s; return Info().TryGetValue("VMState", out s) ? s : ""; }
    void Speed(int cap) { MustVB("controlvm", Vm, "cpuexecutioncap", cap.ToString()); fast = cap > Slow; Log(fast ? "The VM works at full speed now." : "The VM has the speed of the Eee PC again."); }
    /// Always called at the end, also after an error or Stop.
    public void SlowAgain() {
        if (!fast) return;
        bool c = Cancel; Cancel = false;
        try { if (State() == "running") Speed(Slow); fast = false; } catch (Exception e) { Log("The VM's speed was not put back: " + e.Message); } finally { Cancel = c; }
    }
    void StartVm(bool full) {
        if (VBox == null) throw new Stop("VirtualBox was not found on this PC.");
        string s = State();
        if (s == "") throw new Stop("VirtualBox does not know the VM " + Vm + ".");
        if (s == "paused") MustVB("controlvm", Vm, "resume");
        else if (s != "running") { Log("Starting the VM..."); MustVB("startvm", Vm, "--type", "gui"); Pause(3); }
        if (full) Speed(100);
        Detail("Waiting for the VM. This can take a few minutes.");
        var end = DateTime.UtcNow.AddMinutes(6);
        while (!Answers()) {
            if (DateTime.UtcNow > end) throw new Stop("The VM did not answer for 6 minutes. Look at its window; if it is stuck, close it with \"Power off\" and try again.");
            Pause(2);
        }
    }
    bool Answers() {
        var c = new TcpClient();
        try {
            c.Connect("127.0.0.1", 2222); var s = c.GetStream(); s.ReadTimeout = 15000;
            var b = new byte[4]; int n = 0, r; while (n < 4 && (r = s.Read(b, n, 4 - n)) > 0) n += r;
            return Encoding.ASCII.GetString(b).StartsWith("SSH");
        } catch (Exception e) { if (e is SocketException || e is IOException) return false; throw; } finally { c.Close(); }
    }
    string[] Ssh(string port, int connect) {
        return new[] { port, "2222", "-i", Key, "-o", "StrictHostKeyChecking=no", "-o", "UserKnownHostsFile=" + (Win ? "NUL" : "/dev/null"), "-o", "LogLevel=ERROR", "-o", "BatchMode=yes",
            "-o", "IdentitiesOnly=yes", "-o", "ConnectTimeout=" + connect, "-o", "ServerAliveInterval=15", "-o", "ServerAliveCountMax=8" };
    }
    Out Root_(string script, int seconds, bool quiet, int connect = 60) {
        string b = Convert.ToBase64String(Encoding.UTF8.GetBytes(script.Replace("\r", "") + "\n"));
        return Run(Exe("ssh"), seconds, quiet, Ssh("-p", connect).Concat(new[] { "root@127.0.0.1", "echo " + b + " | base64 -d > /tmp/eee.sh && bash /tmp/eee.sh" }).ToArray());
    }
    Out Copy(int seconds, bool folder, string from, string to) { return Run(Exe("scp"), seconds, true, (folder ? new[] { "-r" } : new string[0]).Concat(Ssh("-P", 60)).Concat(new[] { from, to }).ToArray()); }
    const string There = "root@127.0.0.1:";
    void SendBase() {
        Detail("Copying about 2000 files into the VM.");
        Must(Root_("rm -rf /root/eee-base /root/eee-site", 120, false), "The VM does not let this program in. Use More > Prepare the VM again.");
        Must(Copy(1200, true, Base, There + "/root/eee-base"), "The files could not be copied into the VM.");
    }

    // -- packages --
    public static string Sha(string f) { using (var s = File.OpenRead(f)) using (var h = SHA256.Create()) return BitConverter.ToString(h.ComputeHash(s)).Replace("-", "").ToLower(); }
    static void Put(string f, string s) { File.WriteAllText(f, s, new UTF8Encoding(false)); }
    public static bool GoodName(string s) { return Regex.IsMatch(s ?? "", @"^\d{1,4}\.\d{1,4}\.\d{1,4}$"); }
    public string Last() { try { string s = File.ReadAllText(Path.Combine(Base, "VERSION")).Trim(); return GoodName(s) ? s : "0.1.0"; } catch (IOException) { return "0.1.0"; } }
    /// Left together with new files: the number and what is new.
    public string[] Next() {
        try { var l = File.ReadAllLines(NextFile); if (l.Length > 0 && GoodName(l[0].Trim()) && new Version(l[0].Trim()) > new Version(Last())) return new[] { l[0].Trim(), l.Length > 1 ? l[1].Trim() : "" }; } catch (IOException) { }
        return null;
    }
    public Package Newest() {
        string d = Directory.GetDirectories(Updates).Where(x => Regex.IsMatch(Path.GetFileName(x), @"^\d{12}$") && File.Exists(Path.Combine(x, "latest.json"))).OrderBy(x => x, StringComparer.Ordinal).LastOrDefault();
        return d == null ? null : Read(d);
    }
    Package Read(string d) {
        var p = new Package { Dir = d, V = Path.GetFileName(d) };
        try {
            var j = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(File.ReadAllText(Path.Combine(d, "latest.json")));
            object x; Func<string, string> g = k => j.TryGetValue(k, out x) ? Convert.ToString(x) : "";
            if (g("version") != p.V) return null;
            p.Name = GoodName(g("name")) ? g("name") : p.V; p.Notes = g("notes"); p.File = Path.GetFileName(g("file")); p.Sha = g("sha256");
        } catch (Exception e) { if (e is ArgumentException || e is InvalidOperationException || e is IOException) return null; throw; }
        p.Signed = File.Exists(Path.Combine(d, "latest.json.sig")); p.Works = File.Exists(Path.Combine(d, "works-in-vm.txt")); p.Published = File.Exists(Path.Combine(d, "published.txt")); p.Failed = !p.Works && File.Exists(Path.Combine(d, "failed-in-vm.txt"));
        return p;
    }
    void Whole(Package p) { string f = Path.Combine(p.Dir, p.File); if (!File.Exists(f) || Sha(f) != p.Sha.ToLower()) throw new Stop("The package is damaged. Make the update again."); }
    void CheckSignKey() {
        // never make a new one here: the Eee PC trusts only this key
        if (!File.Exists(SignKey) || !File.Exists(SignKey + ".pub")) throw new Stop("The key that signs updates is missing: " + SignKey + ". Put your copy back there. A new key would not work, because the Eee PC trusts only the old one.");
        Func<string, string> body = f => string.Join(" ", File.ReadAllText(f).Trim().Split(' ').Take(2).ToArray());
        string mine = Path.Combine(Base, "update-key.pub");
        if (!File.Exists(mine)) File.Copy(SignKey + ".pub", mine);
        else if (body(mine) != body(SignKey + ".pub")) throw new Stop("The key that signs updates is not the one the Eee PC trusts. Nothing was made.");
    }

    public static readonly string[] MakeSteps = { "Start the VM", "Copy the files into it", "Build the package", "Sign it on this PC", "Install it in the VM", "Restart the VM and check it" };
    public string Make(string name, string notes) {
        if (!GoodName(name) || new Version(name) <= new Version(Last())) throw new Stop("The number must be higher than " + Last() + ".");
        CheckSignKey();
        Step(0); StartVm(true);
        Step(1); SendBase();
        Step(2); Detail("Building all the programs.");
        string n64 = Convert.ToBase64String(Encoding.UTF8.GetBytes(notes ?? ""));
        var o = Root_("EEE_NAME=" + name + " bash /root/eee-base/pack.sh /root/eee-site \"$(echo " + n64 + " | base64 -d)\"", 2400, false);
        string v = o.Lines.Count > 0 ? o.Lines[o.Lines.Count - 1].Trim() : "";
        if (o.Code != 0 || !Regex.IsMatch(v, @"^\d{12}$")) throw new Stop("Building the package stopped. The log says why.");
        Step(3); Detail("");
        string dir = Path.Combine(Updates, v); Directory.CreateDirectory(dir);
        foreach (string f in new[] { "eeekids-" + name + ".tar.xz", "latest.json" }) Must(Copy(600, false, There + "/root/eee-site/" + f, Path.Combine(dir, f)), "The package could not be copied to this PC.");
        var p = Read(dir); if (p == null || p.Name != name) throw new Stop("The package has the wrong number. Make the update again.");
        Whole(p);
        string sig = Path.Combine(dir, "latest.json.sig"); if (File.Exists(sig)) File.Delete(sig);
        var k = Run(Exe("ssh-keygen"), 60, false, "-Y", "sign", "-f", SignKey, "-n", "eeekids-update", Path.Combine(dir, "latest.json"));
        if (k.Code != 0 || !File.Exists(sig)) throw new Stop("The package could not be signed. The log says why.");
        return Install(Read(dir), 4, false);
    }
    static string Safe(string s) { return Regex.Replace(s ?? "", @"[^\w. :/-]", " ").Trim(); }
    /// The VM takes the package the same way as the Eee PC, only from its own disk; then it must say itself that it works.
    string Install(Package p, int step, bool send) {
        Step(step);
        if (send) {
            Must(Root_("rm -rf /root/eee-site; mkdir -p /root/eee-site", 120, false), "The VM does not let this program in. Use More > Prepare the VM again.");
            foreach (string f in new[] { p.File, "latest.json" }) Must(Copy(600, false, Path.Combine(p.Dir, f), There + "/root/eee-site/"), "The package could not be copied into the VM.");
        }
        Must(Copy(120, false, Path.Combine(p.Dir, "latest.json.sig"), There + "/root/eee-site/"), "The signature could not be copied into the VM.");
        var o = Root_("echo file:///root/eee-site > /etc/eee/update-url; /usr/local/lib/eee/eee-update now", 900, false);
        if (!o.Text.StartsWith("ready")) throw new Stop("The VM did not accept the update: " + Safe(o.Text));
        Step(step + 1); Speed(Slow);
        Must(Root_("rm -f /var/lib/eee-update/result; systemd-run --quiet --on-active=2 systemctl reboot", 180, false), "The VM could not be restarted.");
        Detail("The VM restarts at the speed of the Eee PC. This takes about 2 minutes.");
        Pause(40);
        return Ask(p);
    }
    string Ask(Package p) {
        var start = DateTime.UtcNow; int silent = 0; string r = "";
        while (r == "") {
            if (DateTime.UtcNow - start > TimeSpan.FromMinutes(12)) throw new Stop("The VM did not say if the update works. Look at its window, then press \"Try it in the VM\" to ask again.");
            // an answer costs the slowed-down VM a lot: wait long, and give it full speed when it stays silent
            var o = Root_("cat /var/lib/eee-update/result 2>/dev/null; true", 90, true, 60);
            if (o.Code == 0) r = o.Text; else if (++silent == 2 && !fast && State() == "running") { Log("The slow VM has no time to answer: it gets full speed for this question."); Speed(100); }
            if (r == "") Pause(8);
        }
        if (r != "done " + p.V) {
            if (r == "failed " + p.V) Put(Path.Combine(p.Dir, "failed-in-vm.txt"), DateTime.Now.ToString("s") + "\n");
            Root_("tail -n 25 /var/lib/eee-update/log", 120, false);
            throw new Stop("Version " + p.Name + " did not work in the VM, and the VM went back to the one before. Do not publish it. Read the log.");
        }
        return Works(p);
    }
    string Works(Package p) {
        Put(Path.Combine(p.Dir, "works-in-vm.txt"), DateTime.Now.ToString("s") + "\n");
        if (GoodName(p.Name) && new Version(p.Name) > new Version(Last())) Put(Path.Combine(Base, "VERSION"), p.Name + "\n");
        return "Version " + p.Name + " works in the VM. Try it there, then publish it.";
    }

    public static readonly string[] TrySteps = { "Start the VM", "Ask what it says about the update", "Install it, if it is not there", "Restart the VM and check it" };
    public string Try(Package p) {
        Step(0);
        if (p == null) throw new Stop("There is no update yet. Make one first.");
        if (!p.Signed) throw new Stop("Making this update was not finished. Make it again.");
        Whole(p);
        if (p.Works) { StartVm(false); return "The VM is ready. Try version " + p.Name + " there as the kid would."; }
        StartVm(true);
        Step(1);
        var o = Root_("cat /var/lib/eee-update/result; readlink /usr/local/lib/eee", 120, true);
        if (o.Lines.Count == 2 && o.Lines[0].Trim() == "done " + p.V && o.Lines[1].Trim() == "eee-versions/" + p.V) return Works(p);
        return Install(p, 2, true);
    }

    // -- GitHub --
    byte[] Get(string f) {
        var q = (HttpWebRequest)WebRequest.Create(site + f + "?t=" + DateTime.UtcNow.Ticks); q.Timeout = q.ReadWriteTimeout = 60000; q.UserAgent = "EeeKids";
        using (var a = q.GetResponse()) using (var s = a.GetResponseStream()) using (var m = new MemoryStream()) { s.CopyTo(m); return m.ToArray(); }
    }
    /// What the Eee PC can see now: { number, name }, or null without an answer.
    public string[] Public() {
        try {
            var j = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(Encoding.UTF8.GetString(Get("latest.json"))); object n;
            return new[] { Convert.ToString(j["version"]), j.TryGetValue("name", out n) ? Convert.ToString(n) : "" };
        } catch (Exception) { return null; }
    }
    bool Same(string[] files) { using (var h = SHA256.Create()) return files.All(f => BitConverter.ToString(h.ComputeHash(Get(Path.GetFileName(f)))).Replace("-", "").ToLower() == Sha(f)); }
    public static readonly string[] PublishSteps = { "Check the package", "Upload it to GitHub", "Download it again, like the Eee PC does" };
    public string Publish(Package p) {
        Step(0);
        if (p == null || !p.Signed || !p.Works) throw new Stop("This update did not work in the VM yet. Try it there first.");
        Whole(p);
        var files = new[] { "latest.json", "latest.json.sig", p.File }.Select(f => Path.Combine(p.Dir, f)).ToArray();
        var now = Public(); long a, b;
        if (now != null && long.TryParse(now[0], out a) && long.TryParse(p.V, out b) && a > b) throw new Stop("GitHub already has a newer version (" + now[1] + "). Nothing was uploaded.");
        Step(1);
        if (now != null && now[0] == p.V) Log("It is on GitHub already. Nothing to upload.");
        else {
            string notes = string.IsNullOrEmpty(p.Notes) ? "Small changes." : p.Notes; bool gh = false;
            try { gh = Run(Exe("gh"), 30, true, "auth", "status").Code == 0; } catch (Stop) { }
            if (gh) {
                var o = Run(Exe("gh"), 1200, false, new[] { "release", "create", "v" + p.Name }.Concat(files).Concat(new[] { "--repo", Repo, "--title", "EeeKids " + p.Name, "--notes", notes, "--latest" }).ToArray());
                Must(o, "GitHub did not take it. The log says why.");
            } else {
                string up = Path.Combine(p.Dir, "upload"); Directory.CreateDirectory(up);
                foreach (string f in files) File.Copy(f, Path.Combine(up, Path.GetFileName(f)), true);
                Open(up); Open("https://github.com/" + Repo + "/releases/new?tag=v" + p.Name + "&title=EeeKids%20" + p.Name + "&body=" + Uri.EscapeDataString(notes));
                Log("GitHub's own program is not signed in, so the last step is in the browser:");
                Log("1. Drag the 3 files from the folder that opened onto \"Attach binaries\".");
                Log("2. When all 3 are listed, check that the tag is v" + p.Name + " and \"Set as the latest release\" is on.");
                Log("3. Press the green button \"Publish release\".");
                Detail("In the browser: drag the 3 files in, wait, then press \"Publish release\".");
            }
        }
        Step(2);
        var end = DateTime.UtcNow.AddMinutes(20); int good = 0;                         // 3 times: right after publishing GitHub can still mix two releases
        while (good < 3) {
            if (DateTime.UtcNow > end) throw new Stop("The Eee PC does not see all 3 files yet. Look at the release page on GitHub: all 3 files must be there and it must be marked \"Latest\". Then press Publish again.");
            bool same = false; try { same = Same(files); } catch (WebException) { } catch (IOException) { }
            good = same ? good + 1 : 0;
            if (good < 3) Pause(5);
        }
        Put(Path.Combine(p.Dir, "published.txt"), DateTime.Now.ToString("s") + "\n");
        return "Version " + p.Name + " is public. The Eee PC finds it within a day, or at once with \"Cerca adesso\".";
    }
    public void Open(string what) {
        if (Environment.GetEnvironmentVariable("EEEKIDS_PACE") != null) { Log("open " + what); return; }
        try { Process.Start(new ProcessStartInfo(what) { UseShellExecute = true }); } catch (Exception e) { Log("Could not open " + what + ": " + e.Message); }
    }

    // -- card image --
    public static readonly string[] ImageSteps = { "Start the VM", "Copy the files into it", "Make the image", "Compress it", "Copy it to this PC", "Check it" };
    public string Image() {
        Step(0); StartVm(true);
        Step(1); SendBase();
        Step(2); Must(Root_("bash /root/eee-base/image.sh /var/tmp/eee.img", 5400, false), "Making the image stopped. The log says why.");
        Step(3); Detail("");
        var o = Root_("gzip -1 -f /var/tmp/eee.img && sha256sum /var/tmp/eee.img.gz && stat -c %s /var/tmp/eee.img.gz", 1800, true); Must(o, "Compressing the image failed.");
        string want = o.Lines[0].Split(' ')[0]; long size; long.TryParse(o.Lines[1], out size);
        Step(4);
        string img = Path.Combine(Images, "eeekids-" + Last() + ".img.gz"), part = img + ".part";
        using (new System.Threading.Timer(x => { try { if (size > 0) Detail(new FileInfo(part).Length * 100 / size + "% of " + size / 1000000 + " MB"); } catch (IOException) { } }, null, 1000, 1000))
            Must(Copy(3600, false, There + "/var/tmp/eee.img.gz", part), "The image could not be copied to this PC.");
        Step(5); Detail("");
        if (Sha(part) != want) throw new Stop("The copied image is damaged. Try again.");
        if (File.Exists(img)) File.Delete(img);
        File.Move(part, img); Root_("rm -f /var/tmp/eee.img.gz", 120, false);
        return "The card image is card-image\\" + Path.GetFileName(img) + ". Write it with balenaEtcher; this erases the card.";
    }

    // -- the VM's own system --
    public static readonly string[] PrepareSteps = { "Start the VM", "Copy the files into it", "Install the system", "Restart the VM", "Wait for the planets" };
    public string Prepare() {
        Step(0); StartVm(true);
        if (Root_("true", 120, false).Code != 0) throw new Stop("The VM does not know this PC's key. Start system\\first-setup\\install-base.bat once: it asks for the Debian password.");
        Step(1); SendBase();
        Step(2); Must(Root_("bash /root/eee-base/install.sh", 3600, false), "The installation stopped. The log says why.");
        Step(3); string boot = Root_("cat /proc/sys/kernel/random/boot_id", 60, true).Text;
        Speed(Slow); Must(Root_("systemd-run --quiet --on-active=2 systemctl reboot", 180, false), "The VM could not be restarted.");
        Pause(40); Step(4); int silent = 0; var end = DateTime.UtcNow.AddMinutes(12);
        while (true) {
            if (DateTime.UtcNow > end) throw new Stop("The planets did not appear. Look at the VM's window and read the log.");
            var o = Root_("pgrep -x launcher >/dev/null && cat /proc/sys/kernel/random/boot_id", 90, true);
            if (o.Code == 0 && o.Text != "" && o.Text != boot) return "The VM is ready again.";
            if (o.Code != 0 && ++silent == 3 && !fast && State() == "running") Speed(100);
            Pause(8);
        }
    }
    public static readonly string[] ReportSteps = { "Look at the PC and the VM", "Read the VM's logs", "Take a picture of its screen" };
    public string Report() {
        Step(0); var r = new StringBuilder(); string t = DateTime.Now.ToString("yyyy-MM-dd-HHmm"), f = Path.Combine(Logs, "report-" + t + ".txt"); var p = Newest();
        r.AppendLine("time " + DateTime.Now.ToString("s") + ", version " + Last() + ", newest package " + (p == null ? "none" : p.V + " " + p.Name + " signed=" + p.Signed + " works=" + p.Works + " published=" + p.Published));
        foreach (var i in Info()) if (Regex.IsMatch(i.Key, "^(VMState|Forwarding|nic1|cpuexecutioncap|memory|graphicscontroller)")) r.AppendLine(i.Key + "=" + i.Value);
        var pub = Public(); r.AppendLine("public: " + (pub == null ? "no answer" : string.Join(" ", pub)));
        Step(1);
        if (State() == "running") {
            Speed(100);
            r.AppendLine(Root_("date; uptime; readlink /usr/local/lib/eee; cat /var/lib/eee-update/result; for f in /var/lib/eee-update/log /var/lib/eee/session.log /var/lib/eee/x.log /var/lib/eee-parents/log; do echo \"== $f\"; tail -n 60 $f; done; echo == system; systemd-analyze; free -m; df -h /; ps -eo rss,comm --sort=-rss | head -15; journalctl -b -p warning --no-pager | tail -n 40", 180, true).Text);
            Step(2); VB("controlvm", Vm, "screenshotpng", Path.Combine(Logs, "report-" + t + ".png"));
        } else r.AppendLine("The VM is off.");
        Put(f, r.ToString());
        return "The report is logs\\" + Path.GetFileName(f) + ".";
    }
    public string ToggleSpeed() {
        if (State() != "running") throw new Stop("The VM is off.");
        string c; bool isFull = Info().TryGetValue("cpuexecutioncap", out c) && c != Slow.ToString();
        Speed(isFull ? Slow : 100); bool full = fast; fast = false;               // stays like this on purpose
        return full ? "The VM is at full speed. The Eee PC is much slower." : "The VM has the speed of the Eee PC.";
    }
    /// The Debian disc of the first days still lies in the main folder: VirtualBox may hold it, so it moves only while the VM is off.
    public void TidyDisc() {
        string old = Path.Combine(Root, "iso"), to = Path.Combine(Sys, "iso");
        if (VBox == null || !Directory.Exists(old) || Directory.Exists(to)) return;
        var i = Info(); string s; if (!i.TryGetValue("VMState", out s) || (s != "poweroff" && s != "aborted")) return;
        foreach (var disc in i.Where(x => x.Value.EndsWith(".iso", StringComparison.OrdinalIgnoreCase))) {
            var m = Regex.Match(disc.Key, @"^(.+)-(\d+)-(\d+)$"); if (!m.Success) continue;
            if (VB("storageattach", Vm, "--storagectl", m.Groups[1].Value, "--port", m.Groups[2].Value, "--device", m.Groups[3].Value, "--type", "dvddrive", "--medium", "emptydrive").Code != 0) return;
        }
        try { Directory.Move(old, to); Log("The Debian disc moved to system\\iso."); } catch (IOException) { } catch (UnauthorizedAccessException) { }
    }
    public void Kill() { Cancel = true; }
}

// ---- how it looks ----
static class Look {
    public static float K = 1;
    public static int S(double x) { return (int)Math.Round(x * K); }
    public static readonly Color Night = Color.FromArgb(46, 16, 74), Deep = Color.FromArgb(35, 11, 58), Hill = Color.FromArgb(84, 33, 122), White = Color.White, Soft = Color.FromArgb(205, 190, 222),
        Yellow = Color.FromArgb(255, 209, 82), Ink = Color.FromArgb(46, 16, 74), Green = Color.FromArgb(120, 224, 143), Red = Color.FromArgb(255, 138, 138);
    public static Font F(double px, bool bold) { return new Font("Segoe UI", (float)(px * K), bold ? FontStyle.Bold : FontStyle.Regular, GraphicsUnit.Pixel); }
    public static GraphicsPath Round(Rectangle r, int d) {
        var p = new GraphicsPath(); d = Math.Min(d, Math.Min(r.Width, r.Height));
        p.AddArc(r.X, r.Y, d, d, 180, 90); p.AddArc(r.Right - d, r.Y, d, d, 270, 90); p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90); p.AddArc(r.X, r.Bottom - d, d, d, 90, 90); p.CloseFigure(); return p;
    }
    public static void Text(Graphics g, string s, Font f, Color c, Rectangle r, TextFormatFlags x) { TextRenderer.DrawText(g, s, f, r, c, x | TextFormatFlags.NoPrefix | TextFormatFlags.NoPadding); }
    /// Mark of a step: 0 to do, 1 now, 2 done, 3 wrong.
    public static void Mark(Graphics g, int kind, int x, int y, int d) {
        if (kind == 0) { using (var p = new Pen(Color.FromArgb(130, 100, 160), S(2))) g.DrawEllipse(p, x + 1, y + 1, d - 2, d - 2); return; }
        using (var b = new SolidBrush(kind == 1 ? Yellow : kind == 2 ? Green : Red)) g.FillEllipse(b, x, y, d, d);
        using (var p = new Pen(Ink, S(2.2))) {
            if (kind == 2) g.DrawLines(p, new[] { new PointF(x + d * .27f, y + d * .53f), new PointF(x + d * .44f, y + d * .70f), new PointF(x + d * .74f, y + d * .34f) });
            if (kind == 3) { g.DrawLine(p, x + d * .33f, y + d * .33f, x + d * .67f, y + d * .67f); g.DrawLine(p, x + d * .67f, y + d * .33f, x + d * .33f, y + d * .67f); }
        }
    }
}
/// A card or a small button; the same thing with or without a number.
class Card : Control {
    public string Title = "", Sub = ""; public int Number, Kind; public bool Main; bool over;
    public Card() { SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.UserPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw | ControlStyles.Selectable, true); Cursor = Cursors.Hand; BackColor = Look.Night; }
    protected override void OnMouseEnter(EventArgs e) { over = true; Invalidate(); base.OnMouseEnter(e); }
    protected override void OnMouseLeave(EventArgs e) { over = false; Invalidate(); base.OnMouseLeave(e); }
    protected override void OnGotFocus(EventArgs e) { Invalidate(); base.OnGotFocus(e); }
    protected override void OnLostFocus(EventArgs e) { Invalidate(); base.OnLostFocus(e); }
    protected override void OnEnabledChanged(EventArgs e) { Invalidate(); base.OnEnabledChanged(e); }
    protected override void OnKeyDown(KeyEventArgs e) { if (e.KeyCode == Keys.Enter || e.KeyCode == Keys.Space) { OnClick(EventArgs.Empty); e.Handled = true; } base.OnKeyDown(e); }
    protected override void OnPaint(PaintEventArgs e) {
        var g = e.Graphics; g.SmoothingMode = SmoothingMode.AntiAlias; g.Clear(Look.Night);
        var r = new Rectangle(1, 1, Width - 3, Height - 3); bool on = Enabled;
        Color back = Main && on ? Look.Yellow : on ? Look.White : Color.FromArgb(66, 32, 98); if (over && on) back = ControlPaint.Light(back, .5f);
        if (over && on && !Main) back = Color.FromArgb(236, 228, 246);
        Color ink = on ? Look.Ink : Color.FromArgb(160, 135, 185);
        using (var p = Look.Round(r, Look.S(Number > 0 ? 28 : 200))) { using (var b = new SolidBrush(back)) g.FillPath(b, p); if (Focused && on) using (var q = new Pen(Look.Soft, Look.S(3))) g.DrawPath(q, p); }
        if (Number == 0) { using (var f = Look.F(14, true)) Look.Text(g, Title, f, ink, r, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter); return; }
        int d = Look.S(30), x = Look.S(18), y = Look.S(18);
        if (Kind == 2) Look.Mark(g, 2, x, y, d);
        else {
            using (var b = new SolidBrush(on ? Look.Ink : Color.FromArgb(100, 65, 135))) g.FillEllipse(b, x, y, d, d);
            using (var f = Look.F(16, true)) Look.Text(g, Number.ToString(), f, on ? Look.White : Look.Soft, new Rectangle(x, y, d, d), TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
        }
        using (var f = Look.F(18, true)) Look.Text(g, Title, f, ink, new Rectangle(x + d + Look.S(10), y, Width - x - d - Look.S(20), d), TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
        using (var f = Look.F(13.5, false)) Look.Text(g, Sub, f, ink, new Rectangle(x, y + d + Look.S(10), Width - 2 * x, Height - y - d - Look.S(16)), TextFormatFlags.WordBreak);
    }
}
/// What is happening: one big line, a smaller one, the steps.
class Status : Control {
    public string Big = "", Small = "", Time = ""; public string[] Steps = new string[0]; public int Now = -1, Kind;       // Kind: 0 rest, 1 works, 2 good, 3 wrong
    float turn;
    public Status() { SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.UserPaint | ControlStyles.OptimizedDoubleBuffer, true); }
    public void Turn() { turn = (turn + 30) % 360; Invalidate(); }
    protected override void OnPaint(PaintEventArgs e) {
        var g = e.Graphics; g.SmoothingMode = SmoothingMode.AntiAlias; g.Clear(Look.Night);
        using (var p = Look.Round(new Rectangle(0, 0, Width - 1, Height - 1), Look.S(28))) using (var b = new SolidBrush(Look.Deep)) g.FillPath(b, p);
        int m = Look.S(20), d = Look.S(26), w = Width - 2 * m;
        if (Kind == 1) using (var p = new Pen(Look.Yellow, Look.S(4))) g.DrawArc(p, m + 2, m + 2, d - 4, d - 4, turn, 250); else if (Kind > 1) Look.Mark(g, Kind, m, m, d);
        int tx = Kind == 0 ? m : m + d + Look.S(12);
        using (var f = Look.F(19, true)) Look.Text(g, Big, f, Look.White, new Rectangle(tx, m, Width - tx - Look.S(80), d), TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
        using (var f = Look.F(14, false)) {
            Look.Text(g, Time, f, Look.Soft, new Rectangle(m, m, w, d), TextFormatFlags.VerticalCenter | TextFormatFlags.Right);
            Look.Text(g, Small, f, Kind == 3 ? Look.Red : Look.Soft, new Rectangle(m, m + d + Look.S(10), w, Look.S(62)), TextFormatFlags.WordBreak | TextFormatFlags.EndEllipsis);
            int y = m + d + Look.S(78), s = Look.S(18);
            for (int i = 0; i < Steps.Length; i++, y += Look.S(27)) {
                int k = i < Now || Kind == 2 ? 2 : i > Now ? 0 : Kind == 3 ? 3 : 1;
                Look.Mark(g, k, m, y, s);
                Look.Text(g, Steps[i], f, k == 0 ? Look.Soft : Look.White, new Rectangle(m + s + Look.S(10), y, w, s), TextFormatFlags.VerticalCenter);
            }
        }
    }
}
class Ask : Form {
    readonly TextBox number = new TextBox(), notes = new TextBox();
    public string Number { get { return number.Text.Trim(); } } public string Notes { get { return Regex.Replace(notes.Text, @"\s+", " ").Trim(); } }
    public Ask(string last, string[] next) {
        Text = "Make an update"; Font = Look.F(15, false); BackColor = Look.White; ForeColor = Look.Ink; FormBorderStyle = FormBorderStyle.FixedDialog; MaximizeBox = MinimizeBox = ShowInTaskbar = false; StartPosition = FormStartPosition.CenterParent;
        ClientSize = new Size(Look.S(470), Look.S(300)); var v = new Version(last); int m = Look.S(24);
        string small = v.Major + "." + v.Minor + "." + (v.Build + 1), big = v.Major + "." + (v.Minor + 1) + ".0";
        Put(new Label { Text = "Number of this update (the last one is " + last + ")" }, m, 20, 420, 24);
        number.Text = next != null ? next[0] : small; number.AccessibleName = "Number"; Put(number, m, 48, 110, 30);
        var a = new Button { Text = small + "  fixes" }; a.Click += delegate { number.Text = small; }; Put(a, m + Look.S(126), 46, 140, 32);
        var b = new Button { Text = big + "  new things" }; b.Click += delegate { number.Text = big; }; Put(b, m + Look.S(274), 46, 150, 32);
        Put(new Label { Text = "What is new? Everybody can read this on GitHub" }, m, 94, 430, 24);
        notes.Text = next != null ? next[1] : ""; notes.Multiline = true; notes.MaxLength = 400; Put(notes, m, 120, 422, 70);
        var err = new Label { ForeColor = Color.FromArgb(190, 30, 50) }; Put(err, m, 200, 422, 24);
        var no = new Button { Text = "Cancel", DialogResult = DialogResult.Cancel }; Put(no, m + Look.S(202), 244, 100, 36);
        var ok = new Button { Text = "Make it", BackColor = Look.Yellow, FlatStyle = FlatStyle.Flat }; Put(ok, m + Look.S(312), 244, 110, 36);
        ok.Click += delegate { if (Work.GoodName(Number) && new Version(Number) > v) DialogResult = DialogResult.OK; else err.Text = "Three numbers with dots, higher than " + last + "."; };
        CancelButton = no; AcceptButton = ok; ActiveControl = ok;
    }
    void Put(Control c, int x, int y, int w, int h) { c.SetBounds(x, Look.S(y), Look.S(w), Look.S(h)); Controls.Add(c); }
}

class Main_ : Form {
    readonly Work work; readonly Card make = new Card(), test = new Card(), pub = new Card(), image = new Card(), more = new Card(), stop = new Card(), copy = new Card(), openLog = new Card();
    readonly Status status = new Status(); readonly TextBox log = new TextBox(); readonly System.Windows.Forms.Timer tick = new System.Windows.Forms.Timer();
    readonly ContextMenuStrip menu = new ContextMenuStrip();
    Thread job; DateTime began; string vm = "", online; bool closing; int beat; volatile bool looking;

    public Main_(Work w) {
        work = w; Text = "EeeKids"; Icon = Program.OwnIcon() ?? Planet(); BackColor = Look.Night; ForeColor = Look.White; Font = Look.F(14, false); DoubleBuffered = true;
        FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; StartPosition = FormStartPosition.CenterScreen; ClientSize = new Size(Look.S(920), Look.S(660));
        Put(make, 24, 82, 280, 112); Put(test, 320, 82, 280, 112); Put(pub, 616, 82, 280, 112);
        Put(status, 24, 210, 430, 380); Put(log, 488, 254, 400, 326);
        Put(image, 24, 606, 200, 38); Put(more, 236, 606, 110, 38); Put(stop, 358, 606, 96, 38); Put(copy, 616, 606, 134, 38); Put(openLog, 762, 606, 134, 38);
        make.Number = 1; make.Title = "Make the update"; test.Number = 2; test.Title = "Try it in the VM"; pub.Number = 3; pub.Title = "Publish it";
        image.Title = "Make the card image"; more.Title = "More"; stop.Title = "Stop"; copy.Title = "Copy the log"; openLog.Title = "Open the logs";
        log.Multiline = log.ReadOnly = true; log.ScrollBars = ScrollBars.Vertical; log.BorderStyle = BorderStyle.None; log.BackColor = Look.Deep; log.ForeColor = Look.Soft; log.Font = new Font("Consolas", (float)(12.5 * Look.K), GraphicsUnit.Pixel); log.TabStop = false; log.AccessibleName = "Log";
        make.Click += delegate { Make(); };
        test.Click += delegate { var p = work.Newest(); Do("Trying the update in the VM", p != null && p.Works ? new[] { Work.TrySteps[0] } : Work.TrySteps, () => { string s = work.Try(p); Front(); return s; }); };
        pub.Click += delegate { Publish(); };
        image.Click += delegate { if (Yes("Make the image for the SD card with version " + work.Last() + "?\n\nIt takes a while. Nothing is written to a card.")) Do("Making the card image", Work.ImageSteps, work.Image); };
        more.Click += delegate { menu.Show(more, new Point(0, -menu.PreferredSize.Height)); };
        stop.Click += delegate { if (job != null && Yes("Stop what is running?")) work.Kill(); };
        copy.Click += delegate { try { Clipboard.SetText(log.Text == "" ? " " : log.Text); copy.Title = "Copied"; copy.Invalidate(); } catch (ExternalException) { } };
        openLog.Click += delegate { work.Open(work.Logs); };
        Item("Make a report", delegate { Do("Making a report", Work.ReportSteps, work.Report); }, true);
        Item("Change the VM's speed (Eee PC or full)", delegate { Do("Changing the speed", new string[0], work.ToggleSpeed); }, true);
        Item("Prepare the VM again", delegate { if (Yes("Install the base system in the VM again?\n\nOnly needed when something outside the programs changed.")) Do("Preparing the VM", Work.PrepareSteps, work.Prepare); }, true);
        menu.Items.Add(new ToolStripSeparator());
        Item("Put the EeeKids icon on the desktop", delegate { string s = Program.Shortcut(work.Root); MessageBox.Show(this, s ?? "The icon is on your desktop.", "EeeKids"); }, false);
        Item("Open the updates folder", delegate { work.Open(work.Updates); }, false); Item("Open the card image folder", delegate { work.Open(work.Images); }, false);
        Item("Open the releases on GitHub", delegate { work.Open("https://github.com/" + Work.Repo + "/releases"); }, false);
        work.Line += s => On(() => { log.AppendText((log.TextLength > 0 ? "\r\n" : "") + s.TrimStart()); if (log.TextLength > 200000) log.Text = log.Text.Substring(100000); });
        work.Step += i => { var l = status.Steps; if (i < l.Length) work.Log("- " + l[i]); On(() => { status.Now = i; status.Small = ""; status.Invalidate(); }); };
        work.Detail += s => On(() => { status.Small = s; status.Invalidate(); });
        tick.Interval = 120; tick.Tick += delegate { Tick(); }; tick.Start();
        try { log.Text = string.Join("\r\n", File.ReadAllLines(work.LogFile).Reverse().Take(200).Reverse().Select(x => x.Length > 10 ? x.Substring(10).TrimStart() : x).ToArray()); } catch (IOException) { log.Text = "Nothing happened today yet."; }
        Shown += delegate { log.Select(log.TextLength, 0); log.ScrollToCaret(); Refresh_(); Rest(); LookAround(); };
    }
    void Put(Control c, int x, int y, int w, int h) { c.SetBounds(Look.S(x), Look.S(y), Look.S(w), Look.S(h)); Controls.Add(c); }
    void Item(string s, EventHandler f, bool busy) { var i = new ToolStripMenuItem(s); i.Click += f; i.Tag = busy; menu.Items.Add(i); }
    void On(Action a) { if (IsDisposed || !IsHandleCreated) return; try { BeginInvoke(a); } catch (InvalidOperationException) { } }
    bool Yes(string s) { return MessageBox.Show(this, s, "EeeKids", MessageBoxButtons.YesNo, MessageBoxIcon.Question) == DialogResult.Yes; }
    protected override void OnPaint(PaintEventArgs e) {
        var g = e.Graphics; g.SmoothingMode = SmoothingMode.AntiAlias;
        using (var b = new SolidBrush(Look.White)) foreach (var s in new[] { new Point(230, 20), new Point(330, 56), new Point(470, 26), new Point(560, 60) }) g.FillEllipse(b, Look.S(s.X), Look.S(s.Y), Look.S(3), Look.S(3));
        using (var b = new SolidBrush(Look.Deep)) using (var p = Look.Round(new Rectangle(Look.S(470), Look.S(210), Look.S(426), Look.S(380)), Look.S(28))) g.FillPath(b, p);
        using (var f = Look.F(15, true)) Look.Text(g, "Log", f, Look.White, new Rectangle(Look.S(488), Look.S(222), Look.S(200), Look.S(26)), TextFormatFlags.VerticalCenter);
        using (var f = Look.F(28, true)) Look.Text(g, "EeeKids", f, Look.White, new Rectangle(Look.S(24), Look.S(18), Look.S(200), Look.S(44)), TextFormatFlags.VerticalCenter);
        string t = "Version " + work.Last() + (online == null ? "" : "   ·   on GitHub: " + online);
        using (var f = Look.F(14, true)) Look.Text(g, t, f, Look.White, new Rectangle(Look.S(480), Look.S(18), Look.S(416), Look.S(22)), TextFormatFlags.Right | TextFormatFlags.VerticalCenter);
        using (var f = Look.F(14, false)) Look.Text(g, vm, f, Look.Soft, new Rectangle(Look.S(480), Look.S(42), Look.S(416), Look.S(22)), TextFormatFlags.Right | TextFormatFlags.VerticalCenter);
    }
    /// Which button is next, from what lies in the folders.
    void Refresh_() {
        var p = work.Newest(); var next = work.Next(); bool busy = job != null; int main = 0;
        if (next != null) main = 1; else if (p != null && p.Signed && !p.Works && !p.Failed) main = 2; else if (p != null && p.Works && !p.Published) main = 3;
        make.Kind = next == null && p != null ? 2 : 0; test.Kind = next == null && p != null && p.Works ? 2 : 0; pub.Kind = next == null && p != null && p.Published ? 2 : 0;
        make.Sub = next != null ? "New files are ready: " + next[0] : p != null ? "The last one is " + p.Name + "." : "Nothing made yet.";
        test.Sub = p == null ? "Make an update first." : p.Works ? p.Name + " works. Press to open the VM." : p.Failed ? p.Name + " did not work. Read the log." : p.Name + " still has to be checked.";
        pub.Sub = p == null ? "" : p.Published ? p.Name + " is public." : p.Works ? p.Name + " can go to the Eee PC." : "First it must work in the VM.";
        make.Main = main == 1; test.Main = main == 2; pub.Main = main == 3;
        make.Enabled = image.Enabled = !busy; test.Enabled = !busy && p != null && p.Signed && !p.Failed; pub.Enabled = !busy && p != null && p.Works && !p.Published; stop.Enabled = busy;
        foreach (ToolStripItem i in menu.Items) if (i.Tag is bool && (bool)i.Tag) i.Enabled = !busy;
        foreach (Card c in new[] { make, test, pub, image, stop }) c.Invalidate(); Invalidate();
    }
    void Rest() {
        if (job != null) return;
        var p = work.Newest(); var n = work.Next(); status.Kind = 0; status.Steps = new string[0]; status.Time = "";
        status.Big = n != null ? "Next: make " + n[0] : p != null && p.Failed ? "Version " + p.Name + " did not work" : p != null && !p.Works && p.Signed ? "Next: try " + p.Name + " in the VM" : p != null && p.Works && !p.Published ? "Next: publish " + p.Name : "Everything is done";
        status.Small = n != null ? n[1] : p != null && p.Works && !p.Published ? "Play with it in the VM first. When you like it, publish it." : p != null && p.Published ? "The Eee PC gets " + p.Name + " by itself. When there are new files here, button 1 turns yellow." : "";
        status.Invalidate();
    }
    /// The slow questions (VirtualBox, GitHub) never hold the window.
    void LookAround() {
        if (looking || job != null) return; looking = true;
        new Thread(() => {
            try {
                work.TidyDisc();
                var i = work.Info(); string s, c; i.TryGetValue("VMState", out s); i.TryGetValue("cpuexecutioncap", out c);
                string t = work.VBox == null ? "VirtualBox was not found" : s == null ? "The VM was not found" : s != "running" ? "The VM is off" : c == Work.Slow.ToString() ? "The VM is on, as slow as the Eee PC" : "The VM is on, at full speed";
                if (online == null) {
                    var q = work.Public(); if (q != null) {
                        online = q[1] == "" ? q[0] : q[1]; var p = work.Newest();
                        if (p != null && p.V == q[0] && p.Works && !p.Published) File.WriteAllText(Path.Combine(p.Dir, "published.txt"), "seen on GitHub " + DateTime.Now.ToString("s") + "\n");
                    }
                }
                On(() => { vm = t; if (job == null) { Refresh_(); if (status.Kind == 0) Rest(); } });
            } catch (Exception e) { if (!(e is Cancelled)) work.Log("Looking around: " + e.Message); } finally { looking = false; }
        }) { IsBackground = true }.Start();
    }
    void Tick() {
        if (job != null) { var t = DateTime.Now - began; status.Time = (int)t.TotalMinutes + ":" + t.Seconds.ToString("00"); status.Turn(); }
        if (++beat % 130 == 0) LookAround();                 // every 15 seconds
    }
    void Make() {
        var n = work.Next();
        if (n == null && !Yes("There are no new files since " + work.Last() + ". Make an update anyway?")) return;
        using (var a = new Ask(work.Last(), n)) { if (a.ShowDialog(this) != DialogResult.OK) return; string v = a.Number, t = a.Notes; Do("Making version " + v, Work.MakeSteps, () => work.Make(v, t)); }
    }
    void Publish() {
        var p = work.Newest(); if (p == null) return;
        if (Yes("Publish version " + p.Name + "?\n\n" + (p.Notes == "" ? "" : "What is new: " + p.Notes + "\n\n") + "Everybody can see it on GitHub, and the Eee PC installs it by itself.")) { online = null; Do("Publishing " + p.Name, Work.PublishSteps, () => work.Publish(p)); }
    }
    void Do(string title, string[] steps, Func<string> f) {
        if (job != null) return;
        began = DateTime.Now; work.Cancel = false; status.Big = title; status.Small = ""; status.Steps = steps; status.Now = 0; status.Kind = 1; copy.Title = "Copy the log"; copy.Invalidate();
        job = new Thread(() => {
            int kind = 2; string end;
            work.Log("== " + title);
            try { end = f(); } catch (Cancelled) { kind = 3; end = "Stopped by you. Nothing was published."; if (title.StartsWith("Publishing")) end = "Stopped by you. Look on GitHub if the release is there already."; }
            catch (Stop e) { kind = 3; end = e.Message; } catch (Exception e) { kind = 3; end = "Something unexpected happened: " + e.Message; work.Log(e.ToString()); }
            work.SlowAgain(); work.Cancel = false;
            work.Log((kind == 2 ? "DONE: " : "STOPPED: ") + end);
            On(() => { job = null; status.Kind = kind; status.Big = kind == 2 ? "Done" : "It stopped"; status.Small = end; status.Invalidate(); Refresh_(); LookAround(); if (closing) Close(); else if (!ContainsFocus) Flash(); });
        }) { IsBackground = true };
        Refresh_(); job.Start();
    }
    protected override void OnFormClosing(FormClosingEventArgs e) {
        if (job != null) { e.Cancel = true; if (!closing && (e.CloseReason != CloseReason.UserClosing || Yes("Something is still running. Stop it and close?"))) { closing = true; work.Kill(); } }
        base.OnFormClosing(e);
    }
    static Icon Planet() {
        using (var b = new Bitmap(64, 64)) {
            using (var g = Graphics.FromImage(b)) {
                g.SmoothingMode = SmoothingMode.AntiAlias;
                using (var x = new SolidBrush(Look.Night)) using (var p = Look.Round(new Rectangle(0, 0, 63, 63), 28)) g.FillPath(x, p);
                using (var x = new SolidBrush(Color.FromArgb(255, 122, 89))) g.FillEllipse(x, 16, 16, 32, 32);
                using (var p = new Pen(Look.Yellow, 5)) { g.TranslateTransform(32, 32); g.RotateTransform(-22); g.DrawArc(p, -27, -9, 54, 18, -20, 220); }
            }
            return Icon.FromHandle(b.GetHicon());
        }
    }
    void Front() { if (Work.Win) try { foreach (var p in Process.GetProcessesByName("VirtualBoxVM")) if (p.MainWindowHandle != IntPtr.Zero) SetForegroundWindow(p.MainWindowHandle); } catch { } }
    void Flash() { if (Work.Win) try { FlashWindow(Handle, true); } catch { } }
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] static extern bool FlashWindow(IntPtr h, bool b);
}

public static class Program {
    [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
    static string Exe { get { string s = System.Reflection.Assembly.GetExecutingAssembly().Location; return s.EndsWith("EeeKids.exe", StringComparison.OrdinalIgnoreCase) ? s : null; } }     // null when started by start.ps1
    public static Icon OwnIcon() { try { return Exe == null ? null : Icon.ExtractAssociatedIcon(Exe); } catch { return null; } }
    /// Puts the icon on the desktop. Gives back what went wrong, or null.
    public static string Shortcut(string root) {
        if (Exe == null || !Work.Win) return "Start EeeKids.exe for this.";
        try {
            string f = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), "EeeKids.lnk");
            var get = System.Reflection.BindingFlags.InvokeMethod; var set = System.Reflection.BindingFlags.SetProperty;
            object shell = Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell")), link = shell.GetType().InvokeMember("CreateShortcut", get, null, shell, new object[] { f });
            Action<string, string> put = (k, v) => link.GetType().InvokeMember(k, set, null, link, new object[] { v });
            put("TargetPath", Exe); put("WorkingDirectory", root); put("IconLocation", Exe + ",0"); put("Description", "Updates for the Eee PC");
            link.GetType().InvokeMember("Save", get, null, link, null);
            return File.Exists(f) ? null : "The icon could not be made.";
        } catch (Exception e) { return "The icon could not be made: " + (e.InnerException ?? e).Message; }
    }
    public static void Start(string root) {
        if (Work.Win) { try { SetProcessDPIAware(); } catch { } }
        bool first; using (var one = new Mutex(true, "EeeKidsTool", out first)) {
            if (!first) { MessageBox.Show("EeeKids is open already.", "EeeKids"); return; }
            Application.EnableVisualStyles();
            using (var g = Graphics.FromHwnd(IntPtr.Zero)) Look.K = g.DpiX / 96f;
            string k = Environment.GetEnvironmentVariable("EEEKIDS_SCALE"); if (k != null) Look.K = float.Parse(k, System.Globalization.CultureInfo.InvariantCulture);
            float room = (Screen.PrimaryScreen.WorkingArea.Height - 40) / 660f; if (Look.K > room && room > .5f) Look.K = room;
            var w = new Work(root); string mark = Path.Combine(w.Sys, "icon-made.txt");
            if (Exe != null && Work.Win && !File.Exists(mark)) {                       // once: an icon that was deleted stays away
                string s = Shortcut(root); w.Log(s ?? "The EeeKids icon is on the desktop now.");
                if (s == null) File.WriteAllText(mark, DateTime.Now.ToString("s"));
            }
            Application.Run(new Main_(w));
        }
    }
    [STAThread] public static void Main(string[] a) {
        string root = a.Length > 0 ? a[0] : Path.GetDirectoryName(System.Reflection.Assembly.GetExecutingAssembly().Location);
        try {
            if (!Directory.Exists(Path.Combine(root, "system", "base"))) { MessageBox.Show("EeeKids.exe must stay in the EeeKids folder, next to the folder \"system\". Use the icon on the desktop to start it.", "EeeKids"); return; }
            Start(root);
        } catch (Exception e) {
            try { File.AppendAllText(Path.Combine(root, "logs", "start-error.txt"), DateTime.Now.ToString("s") + "\r\n" + e + "\r\n"); } catch { }
            MessageBox.Show("EeeKids had to stop. The reason is in logs\\start-error.txt.\n\n" + e.Message, "EeeKids");
        }
    }
}
}
