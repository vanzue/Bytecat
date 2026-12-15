using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Net.NetworkInformation;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Collections.Generic;
using System.Globalization;
using System.IO;

sealed class Preview : Form {
    [DllImport("kernel32")] static extern bool GetSystemTimes(out long idle,out long kernel,out long user);
    [DllImport("kernel32")] static extern bool GlobalMemoryStatusEx(ref Memory m);
    [StructLayout(LayoutKind.Sequential)]
    struct Memory {public uint length,load; public ulong total,available,page,freePage,virtualSize,freeVirtual,extended;}
    [DllImport("user32")] static extern bool SetProcessDPIAware();
    [DllImport("dwmapi")] static extern int DwmSetWindowAttribute(IntPtr h,int a,ref int v,int n);
    long idle,total,stamp;
    readonly Dictionary<string,long[]> last=new Dictionary<string,long[]>();
    readonly float[][] values={new float[60],new float[60]};
    int count;
    double down,up;
    Point anchor;
    readonly Timer timer=new Timer();
    readonly float scale;
    static readonly Color mint=Color.FromArgb(113,232,199), lilac=Color.FromArgb(179,166,255),
        white=Color.FromArgb(240,244,251), muted=Color.FromArgb(157,170,188);
    public Preview(){
        Text="Bytecat - Layout Preview";
        FormBorderStyle=FormBorderStyle.None;
        using(Graphics g=CreateGraphics()) scale=g.DpiX/96;
        ClientSize=new Size((int)(320*scale),(int)(204*scale));
        StartPosition=FormStartPosition.Manual;
        Rectangle r=Screen.PrimaryScreen.WorkingArea;
        Location=new Point(r.Right-Width-24,r.Top+24);
        DoubleBuffered=true; TopMost=true; BackColor=Color.FromArgb(22,26,35);
        int corner=2; DwmSetWindowAttribute(Handle,33,ref corner,4);
        var menu=new ContextMenuStrip();
        var pin=new ToolStripMenuItem("Always on Top"){Checked=true,CheckOnClick=true};
        pin.CheckedChanged+=delegate{TopMost=pin.Checked;};
        menu.Items.Add(pin);
        menu.Items.Add("Exit Preview",null,delegate{Close();});
        ContextMenuStrip=menu;
        MouseDown+=(s,e)=>{anchor=e.Location;};
        MouseMove+=(s,e)=>{if(e.Button==MouseButtons.Left) Location=new Point(Left+e.X-anchor.X,Top+e.Y-anchor.Y);};
        KeyDown+=(s,e)=>{if(e.KeyCode==Keys.Escape) Close();};
        Sample();
        timer.Interval=1000;
        timer.Tick+=delegate{Sample();Invalidate();};
        Shown+=delegate{timer.Start();};
        FormClosed+=delegate{timer.Dispose();menu.Dispose();};
    }
    void Sample(){
        long i,k,u;
        Memory m=new Memory{length=(uint)Marshal.SizeOf(typeof(Memory))};
        if(!GetSystemTimes(out i,out k,out u)||!GlobalMemoryStatusEx(ref m)||m.total==0)return;
        long now=Stopwatch.GetTimestamp();
        double seconds=(now-stamp)/(double)Stopwatch.Frequency;
        long rx=0,tx=0;
        try {
            foreach(var net in NetworkInterface.GetAllNetworkInterfaces()){
                if(net.OperationalStatus!=OperationalStatus.Up ||
                    (net.NetworkInterfaceType!=NetworkInterfaceType.Ethernet && net.NetworkInterfaceType!=NetworkInterfaceType.Wireless80211)) continue;
                var stat=net.GetIPStatistics();
                long[] old;
                if(last.TryGetValue(net.Id,out old) && old[2]==stamp){
                    rx+=Math.Max(0,stat.BytesReceived-old[0]);tx+=Math.Max(0,stat.BytesSent-old[1]);
                }
                last[net.Id]=new long[]{stat.BytesReceived,stat.BytesSent,now};
            }
        }catch(NetworkInformationException){}
        if(stamp!=0 && k+u>total && seconds>0){
            down=rx/seconds; up=tx/seconds;
            foreach(var data in values)Array.Copy(data,1,data,0,59);
            values[0][59]=Math.Min(100,Math.Max(0,100f*(1-(i-idle)/(float)(k+u-total))));
            values[1][59]=100f*(1-m.available/(float)m.total);
            count=Math.Min(60,count+1);
        }
        idle=i; total=k+u; stamp=now;
    }
    static string Rate(double n){
        return n>=1000000?(n/1000000).ToString("0.0")+" MB/s":(n/1000).ToString("0")+" KB/s";
    }
    static void Label(Graphics g,string s,float x,float y,float size,Color color,bool bold){
        using(var font=new Font("Segoe UI",size,bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel))
        using(var brush=new SolidBrush(color))g.DrawString(s,font,brush,x,y,StringFormat.GenericTypographic);
    }
    protected override void OnPaint(PaintEventArgs e){
        Graphics g=e.Graphics;
        g.ScaleTransform(scale,scale);
        g.SmoothingMode=SmoothingMode.AntiAlias;
        g.TextRenderingHint=System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;
        using(var b=new SolidBrush(mint))g.FillEllipse(b,20,22,7,7);
        Label(g,"System",36,15,15,white,true);
        Label(g,"60 SEC",252,18,11,muted,true);
        for(int j=0;j<2;j++){
            Color c=j==0?mint:lilac;
            int x=20+j*148;
            Label(g,j==0?"CPU":"MEMORY",x,52,11,c,true);
            Label(g,count==0?"—":values[j][59].ToString("0")+"%",x-1,66,29,white,true);
            using(var p=new Pen(Color.FromArgb(49,56,69)))g.DrawLine(p,x,140,x+132,140);
            using(var p=new Pen(c,1.8f)){
                p.LineJoin=LineJoin.Round;
                if(count>1){
                    var points=new PointF[count];
                    for(int a=60-count;a<60;a++)points[a+count-60]=new PointF(x+a*132f/59,139-values[j][a]*.35f);
                    g.DrawLines(p,points);
                }
            }
        }
        using(var p=new Pen(Color.FromArgb(49,56,69)))g.DrawLine(p,20,157,300,157);
        Label(g,"↓",20,167,17,mint,true);Label(g,Rate(down),42,170,13,white,false);
        Label(g,"↑",168,167,17,lilac,true);Label(g,Rate(up),190,170,13,white,false);
    }
    [STAThread] static int Main(string[] args){
        SetProcessDPIAware();
        CultureInfo.CurrentCulture=CultureInfo.InvariantCulture;
        Application.EnableVisualStyles();
        using(var f=new Preview()){
            if(args.Length==1 && args[0]=="--test"){
                for(int i=0;i<60;i++){System.Threading.Thread.Sleep(1000);f.Sample();}
                if(f.count!=60||f.values[1][59]<=0)return 1;
                using(var b=new Bitmap(f.Width,f.Height)){
                    f.DrawToBitmap(b,f.ClientRectangle);b.Save("build/preview.png");
                }
                File.WriteAllText("build/test.txt",String.Format("Samples: {0}, CPU: {1:F1}%, RAM: {2:F1}%, RX: {3:F0}, TX: {4:F0}",f.count,f.values[0][59],f.values[1][59],f.down,f.up));
            }else Application.Run(f);
        }
        return 0;
    }
}

