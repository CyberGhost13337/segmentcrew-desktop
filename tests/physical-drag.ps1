param([switch]$Secondary)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    if (Get-Process SegmentCrew -ErrorAction SilentlyContinue) { throw 'Exit other clock instances before the desktop input test.' }
    Add-Type -TypeDefinition @'
using System; using System.Text; using System.Runtime.InteropServices;
public static class ClockInputTest {
 public delegate bool Callback(IntPtr h,IntPtr p);
 [StructLayout(LayoutKind.Sequential)] public struct Point { public int X,Y; }
 [StructLayout(LayoutKind.Sequential)] public struct Rect { public int L,T,R,B; }
 [StructLayout(LayoutKind.Sequential)] struct Mouse { public int x,y; public uint data,flags,time; public IntPtr extra; }
 [StructLayout(LayoutKind.Explicit)] struct Union { [FieldOffset(0)] public Mouse mouse; }
 [StructLayout(LayoutKind.Sequential)] struct Input { public uint type; public Union u; }
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string c,string t);
 [DllImport("user32.dll")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
 [DllImport("user32.dll")] static extern bool EnumWindows(Callback c,IntPtr p);
 [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr h,Callback c,IntPtr p);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h,out uint p);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h,StringBuilder b,int n);
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")] public static extern bool GetCursorPos(out Point p);
 [DllImport("user32.dll")] public static extern IntPtr WindowFromPoint(Point p);
 [DllImport("user32.dll")] public static extern int GetSystemMetrics(int index);
 [DllImport("user32.dll")] public static extern bool SetCursorPos(int x,int y);
 [DllImport("user32.dll")] public static extern IntPtr SendMessage(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll")] static extern uint SendInput(uint n,Input[] input,int size);
 [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h);
 [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h,IntPtr dc);
 [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr dc);
 [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleBitmap(IntPtr dc,int w,int h);
 [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr dc,IntPtr o);
 [DllImport("gdi32.dll")] static extern bool BitBlt(IntPtr d,int x,int y,int w,int h,IntPtr s,int sx,int sy,uint rop);
 [DllImport("gdi32.dll")] static extern uint GetPixel(IntPtr dc,int x,int y);
 [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr h);
 [DllImport("gdi32.dll")] static extern bool DeleteDC(IntPtr h);
 public static IntPtr Clock(uint process) { IntPtr found=IntPtr.Zero; Callback c=(h,p)=>{uint owner;GetWindowThreadProcessId(h,out owner);var b=new StringBuilder(80);GetWindowText(h,b,80);if(owner==process&&b.ToString()=="SegmentCrew")found=h;return true;};EnumWindows((h,p)=>{c(h,p);EnumChildWindows(h,c,p);return true;},IntPtr.Zero);return found; }
 public static void Button(bool down) { var a=new Input[1];a[0].u.mouse.flags=down?2u:4u;if(SendInput(1,a,Marshal.SizeOf(typeof(Input)))!=1)throw new Exception("Mouse input failed"); }
 public static void Wheel() { var a=new Input[1];a[0].u.mouse.flags=0x800;a[0].u.mouse.data=120;if(SendInput(1,a,Marshal.SizeOf(typeof(Input)))!=1)throw new Exception("Wheel input failed"); }
 public static uint ScreenPixel(int x,int y) { IntPtr screen=GetDC(IntPtr.Zero),dc=CreateCompatibleDC(screen),bitmap=CreateCompatibleBitmap(screen,1,1),old=SelectObject(dc,bitmap);BitBlt(dc,0,0,1,1,screen,x,y,0x40CC0020);uint pixel=GetPixel(dc,0,0);SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);ReleaseDC(IntPtr.Zero,screen);return pixel; }
}
'@
    $previousDpi = [ClockInputTest]::SetThreadDpiAwarenessContext([IntPtr](-4))
    if ($Secondary -and [ClockInputTest]::GetSystemMetrics(80) -lt 2) { throw 'The secondary-monitor input test requires two connected displays.' }
    $cursor = [ClockInputTest+Point]::new()
    [void][ClockInputTest]::GetCursorPos([ref]$cursor)
    $shell = New-Object -ComObject Shell.Application
    $process = $null
    try {
        $shell.MinimizeAll()
        $process = Start-Process -FilePath (Join-Path $PWD 'dist\SegmentCrew.exe') -ArgumentList '--diagnostic' -WindowStyle Hidden -PassThru
        Start-Sleep -Milliseconds 800
        $controller = [ClockInputTest]::FindWindow('SegmentCrew.Native.Widget','SegmentCrew controller')
        if ($Secondary) {
            [void][ClockInputTest]::SendMessage($controller,0x111,[IntPtr]401,[IntPtr]::Zero)
            [void][ClockInputTest]::SendMessage($controller,0x111,[IntPtr]400,[IntPtr]::Zero)
        }
        $clock = [ClockInputTest]::Clock($process.Id)
        if ($clock -eq [IntPtr]::Zero) { throw 'Diagnostic clock was not created.' }
        [void][ClockInputTest]::SendMessage($controller,0x111,[IntPtr]4,[IntPtr]::Zero)
        [void][ClockInputTest]::SendMessage($controller,0x111,[IntPtr]1,[IntPtr]::Zero)
        Start-Sleep -Milliseconds 250
        $before = [ClockInputTest+Rect]::new()
        [void][ClockInputTest]::GetWindowRect($clock,[ref]$before)
        $pixel = [ClockInputTest]::ScreenPixel($before.L+5,$before.T+5)
        if ($pixel -ne 0x241c14 -and $pixel -ne 0xf1eeeb) { throw 'The Move clock panel is not visible in the composed desktop.' }
        $hitPoint = [ClockInputTest+Point]::new()
        $hitPoint.X = $before.L+50; $hitPoint.Y = $before.T+50
        if ([ClockInputTest]::WindowFromPoint($hitPoint) -ne $clock) { throw 'Explorer or another window intercepts input above the Move panel.' }
        [void][ClockInputTest]::SetCursorPos($before.L+50,$before.T+50)
        [ClockInputTest]::Button($true)
        Start-Sleep -Milliseconds 60
        for ($step=1;$step -le 6;$step++) { [void][ClockInputTest]::SetCursorPos($before.L+50+$step*5,$before.T+50+$step*3); Start-Sleep -Milliseconds 30 }
        [ClockInputTest]::Button($false)
        Start-Sleep -Milliseconds 180
        $after = [ClockInputTest+Rect]::new()
        [void][ClockInputTest]::GetWindowRect($clock,[ref]$after)
        if ($after.L -eq $before.L -and $after.T -eq $before.T) { throw 'Physical mouse input did not move the desktop clock.' }
        [ClockInputTest]::Wheel()
        Start-Sleep -Milliseconds 180
        $resized = [ClockInputTest+Rect]::new()
        [void][ClockInputTest]::GetWindowRect($clock,[ref]$resized)
        if ($resized.R-$resized.L -le $after.R-$after.L) { throw 'Physical wheel input did not resize the desktop clock.' }
        Write-Output ('PASS: composed Move panel remains visible; real mouse drag moved the clock by '+($after.L-$before.L)+','+($after.T-$before.T)+' pixels; physical wheel resized it.')
    } finally {
        [ClockInputTest]::Button($false)
        if ($process -and -not $process.HasExited) {
            $controller = [ClockInputTest]::FindWindow('SegmentCrew.Native.Widget','SegmentCrew controller')
            [void][ClockInputTest]::SendMessage($controller,0x10,[IntPtr]::Zero,[IntPtr]::Zero)
            $process.WaitForExit(5000) | Out-Null
        }
        [void][ClockInputTest]::SetCursorPos($cursor.X,$cursor.Y)
        $shell.UndoMinimizeALL()
        [void][ClockInputTest]::SetThreadDpiAwarenessContext($previousDpi)
    }
} finally {
    Pop-Location
}
