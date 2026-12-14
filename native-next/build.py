"""Cross build for Linux x86-64: GCC 14, LLVM 19 and GNU binutils with PE support."""
import pathlib,subprocess as sp
def run(*args):sp.run(args,check=True)
run('gcc',*pathlib.Path('flags').read_text().split(),'main.c')
run('python3','asm.py')
libs=[]
for dll,funcs in {
 'kernel32':'GetModuleHandleW ExitProcess LoadLibraryExW GetProcAddress lstrlenW lstrcpynW',
 'ole32':'CoInitializeEx CoUninitialize',
 'comdlg32':'GetOpenFileNameW',
 'shell32':'DragAcceptFiles DragQueryFileW DragFinish',
 'gdi32':'CreateCompatibleDC CreateCompatibleBitmap SelectObject GetStockObject DeleteObject DeleteDC BitBlt GetDeviceCaps SetViewportOrgEx CreateSolidBrush SetTextColor SetBkMode CreateFontW RoundRect Ellipse Polygon',
 'user32':'SetProcessDPIAware RegisterClassW LoadCursorW LoadIconW CreateWindowExW ShowWindow GetMessageW DispatchMessageW TranslateMessage DefWindowProcW PostQuitMessage PostMessageW InvalidateRect BeginPaint EndPaint GetClientRect AdjustWindowRect MessageBoxW GetDC ReleaseDC SetTimer DrawTextW FillRect wsprintfW SetCapture ReleaseCapture'
}.items():
 lib=dll+'.a'
 pathlib.Path('imports.def').write_text('LIBRARY '+dll+'.dll\nEXPORTS\n'+'\n'.join(funcs.split())+'\n')
 # Build the import archive with ld; discard the linker's temporary export image.
 run('ld','-mi386pep','-shared','imports.def','-o','exports.tmp','--out-implib',lib,*['--defsym='+f+'=0x1000' for f in funcs.split()])
 libs.append(lib)
run('ld','-mi386pep','-s','--no-insert-timestamp','--nxcompat','--dynamicbase','--high-entropy-va','--subsystem','windows:6.2','-e','start','-o','YesPlayMusic-Next-x64.exe','main.obj',*libs)
