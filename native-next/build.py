"""Cross build for Linux x86-64: GCC 14, LLVM 19 and GNU binutils with PE support."""
import os, pathlib,subprocess as sp
def run(*args):sp.run(args,check=True)
run('gcc',*(['-DWITH_RUNTIME'] if os.getenv('WITH_RUNTIME')=='1' else []),*pathlib.Path('flags').read_text().split(),'main.c')
run('python3','asm.py')
libs=[]
for dll,funcs in {
 'advapi32':'CryptAcquireContextW CryptReleaseContext CryptGenRandom CryptCreateHash CryptHashData CryptGetHashParam CryptDestroyHash CredWriteW CredReadW CredFree CredDeleteW',
 'crypt32':'CryptStringToBinaryW',
 'winhttp':'WinHttpAddRequestHeaders WinHttpOpen WinHttpConnect WinHttpOpenRequest WinHttpSetTimeouts WinHttpSendRequest WinHttpReceiveResponse WinHttpReadData WinHttpCloseHandle WinHttpQueryHeaders WinHttpSetOption',
 'dwmapi':'DwmSetWindowAttribute',
 'shlwapi':'SHCreateMemStream',
 'gdiplus':'GdipSetSmoothingMode GdipCreatePen1 GdipDeletePen GdipSetPenStartCap GdipSetPenEndCap GdipDrawLineI GdipDrawEllipseI GdiplusStartup GdiplusShutdown GdipLoadImageFromStream GdipDisposeImage GdipGetImageWidth GdipGetImageHeight GdipCreateFromHDC GdipDeleteGraphics GdipDrawImageRectI GdipSetInterpolationMode',
 'kernel32':'CreateJobObjectW SetInformationJobObject AssignProcessToJobObject ResumeThread TerminateProcess CreateProcessW WaitForSingleObject GetExitCodeProcess Sleep GetModuleFileNameW GetSystemDirectoryW SetFilePointerEx SetEnvironmentVariableW GetCommandLineW LocalFree CreateMutexW DeleteFileW WritePrivateProfileStringW GetPrivateProfileStringW GetLastError CreateFileW CloseHandle ReadFile WriteFile GetFileAttributesW CreateDirectoryW MoveFileExW GetTickCount FindFirstFileW FindNextFileW FindClose CreateThread GetProcessHeap HeapAlloc HeapFree MultiByteToWideChar WideCharToMultiByte CompareStringOrdinal FindStringOrdinal GetCurrentProcess K32GetProcessMemoryInfo GetModuleHandleW ExitProcess LoadLibraryExW GetProcAddress lstrlenW lstrcpynW',
 'ole32':'CoTaskMemFree CoInitializeEx CoUninitialize',
 'comdlg32':'GetSaveFileNameW GetOpenFileNameW',
 'shell32':'CommandLineToArgvW ShellExecuteW SHGetFolderPathW SHBrowseForFolderW SHGetPathFromIDListW Shell_NotifyIconW DragAcceptFiles DragQueryFileW DragFinish',
 'gdi32':'SetBkColor StretchDIBits SetStretchBltMode CreateRoundRectRgn SelectClipRgn CreateCompatibleDC CreateCompatibleBitmap SelectObject GetStockObject DeleteObject DeleteDC BitBlt GetDeviceCaps SetViewportOrgEx CreateSolidBrush SetTextColor SetBkMode CreateFontW RoundRect Ellipse Polygon',
 'user32':'RegisterHotKey UnregisterHotKey SetLayeredWindowAttributes GetFocus SetFocus GetKeyState SetWindowTextW GetWindowTextW SendMessageW GetSystemMetrics MoveWindow IsIconic DestroyWindow GetCursorPos ScreenToClient SetCursor CreatePopupMenu AppendMenuW TrackPopupMenu DestroyMenu SetForegroundWindow SetWindowPos GetWindowRect CreateIcon DestroyIcon SetProcessDPIAware RegisterClassW LoadCursorW LoadIconW CreateWindowExW ShowWindow GetMessageW DispatchMessageW TranslateMessage DefWindowProcW PostQuitMessage PostMessageW InvalidateRect BeginPaint EndPaint GetClientRect AdjustWindowRect MessageBoxW GetDC ReleaseDC SetTimer DrawTextW FillRect wsprintfW SetCapture ReleaseCapture'
}.items():
 lib=dll+'.a'
 pathlib.Path('imports.def').write_text('LIBRARY '+dll+'.dll\nEXPORTS\n'+'\n'.join(funcs.split())+'\n')
 # Build the import archive with ld; discard the linker's temporary export image.
 run('ld','-mi386pep','-shared','imports.def','-o','exports.tmp','--out-implib',lib,*['--defsym='+f+'=0x1000' for f in funcs.split()])
 libs.append(lib)
run('ld','-mi386pep','-s','--no-insert-timestamp','--nxcompat','--dynamicbase','--high-entropy-va','--subsystem','windows:6.2','-e','start','-o','YesPlayMusic-Next-x64.exe','main.obj',*libs)
