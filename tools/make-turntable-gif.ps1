param(
    [Parameter(Mandatory=$true)][string]$FrameDirectory,
    [Parameter(Mandatory=$true)][string]$OutputFile,
    [string]$Pattern = 'toros_turn_*.png'
)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;
using System.Drawing.Drawing2D;
using System.Runtime.InteropServices;
using System.Collections.Generic;
public static class TurntableGif {
    static void Word(BinaryWriter w,int n) { w.Write((byte)n); w.Write((byte)(n>>8)); }
    public static void Write(string[] frames,string output) {
        if(frames.Length==0) throw new ArgumentException("No frames");
        const int width=640,height=360;
        byte[] palette=new byte[768]; int p=0;
        for(int r=0;r<6;r++) for(int g=0;g<6;g++) for(int b=0;b<6;b++) {
            palette[p++]=(byte)(r*51); palette[p++]=(byte)(g*51); palette[p++]=(byte)(b*51);
        }
        for(int i=0;i<40;i++) { byte v=(byte)Math.Round(i*255.0/39); palette[p++]=v; palette[p++]=v; palette[p++]=v; }
        using(var w=new BinaryWriter(File.Create(output))) {
            w.Write(System.Text.Encoding.ASCII.GetBytes("GIF89a")); Word(w,width); Word(w,height);
            w.Write((byte)0xF7); w.Write((byte)0); w.Write((byte)0); w.Write(palette);
            w.Write(new byte[]{0x21,0xff,0x0b}); w.Write(System.Text.Encoding.ASCII.GetBytes("NETSCAPE2.0"));
            w.Write(new byte[]{3,1,0,0,0});
            foreach(string frame in frames) {
                byte[] indices=new byte[width*height];
                using(var original=new Bitmap(frame))
                using(var bmp=new Bitmap(width,height,PixelFormat.Format24bppRgb)) {
                    using(var gfx=Graphics.FromImage(bmp)) {
                        gfx.InterpolationMode=InterpolationMode.HighQualityBicubic;
                        gfx.DrawImage(original,0,0,width,height);
                    }
                    var data=bmp.LockBits(new Rectangle(0,0,width,height),ImageLockMode.ReadOnly,PixelFormat.Format24bppRgb);
                    try {
                        byte[] row=new byte[Math.Abs(data.Stride)];
                        for(int y=0;y<height;y++) {
                            Marshal.Copy(IntPtr.Add(data.Scan0,y*data.Stride),row,0,row.Length);
                            for(int x=0;x<width;x++) {
                                int b=row[x*3],g=row[x*3+1],r=row[x*3+2];
                                int rr=(r+25)/51,gg=(g+25)/51,bb=(b+25)/51;
                                int cube=rr*36+gg*6+bb;
                                int gray=Math.Max(0,Math.Min(39,(int)Math.Round((r+g+b)/3.0*39/255)));
                                int v=(int)Math.Round(gray*255.0/39);
                                int ce=(r-rr*51)*(r-rr*51)+(g-gg*51)*(g-gg*51)+(b-bb*51)*(b-bb*51);
                                int ge=(r-v)*(r-v)+(g-v)*(g-v)+(b-v)*(b-v);
                                indices[y*width+x]=(byte)(ge<ce?216+gray:cube);
                            }
                        }
                    } finally { bmp.UnlockBits(data); }
                }
                w.Write(new byte[]{0x21,0xf9,4,4,8,0,0,0});
                w.Write((byte)0x2c); Word(w,0); Word(w,0); Word(w,width); Word(w,height); w.Write((byte)0); w.Write((byte)8);
                // Reset the LZW dictionary frequently to keep codes nine bits wide.
                var packed=new List<byte>(); int bits=0,count=0;
                Action<int> emit=code=>{ bits|=code<<count; count+=9; while(count>=8){packed.Add((byte)bits); bits>>=8; count-=8;} };
                emit(256);
                for(int i=0;i<indices.Length;i++) { if(i>0 && i%200==0) emit(256); emit(indices[i]); }
                emit(257); if(count>0) packed.Add((byte)bits);
                byte[] bytes=packed.ToArray(); for(int i=0;i<bytes.Length;i+=255) { int n=Math.Min(255,bytes.Length-i); w.Write((byte)n); w.Write(bytes,i,n); }
                w.Write((byte)0);
            }
            w.Write((byte)0x3b);
        }
    }
}
"@
$frames=@(Get-ChildItem -LiteralPath $FrameDirectory -Filter $Pattern -File | Sort-Object Name | ForEach-Object FullName)
if($frames.Count -ne 48) { throw "Expected 48 rendered frames, found $($frames.Count)." }
[TurntableGif]::Write($frames,[IO.Path]::GetFullPath($OutputFile))
