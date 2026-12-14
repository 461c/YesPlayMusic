#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <objbase.h>
#include <webview/api.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static std::wstring moduleDirectory() {
  std::vector<wchar_t> path(32768);
  DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
  if (!n || n >= path.size()) return {};
  return fs::path(std::wstring(path.data(), n)).parent_path().wstring();
}

static std::wstring environment(const wchar_t *name) {
  DWORD n = GetEnvironmentVariableW(name, nullptr, 0);
  if (!n) return {};
  std::wstring value(n, L'\0');
  DWORD written = GetEnvironmentVariableW(name, value.data(), n);
  if (!written || written >= n) return {};
  value.resize(written);
  return value;
}

static int availablePort(int requested = 0) {
  SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (s == INVALID_SOCKET) return 0;
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = htons(static_cast<u_short>(requested));
  int port = 0;
  if (bind(s, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == 0) {
    int size = sizeof(address);
    if (getsockname(s, reinterpret_cast<sockaddr *>(&address), &size) == 0)
      port = ntohs(address.sin_port);
  }
  closesocket(s);
  return port;
}

static std::wstring oldEnvironment(const wchar_t *name) {
  DWORD n = GetEnvironmentVariableW(name, nullptr, 0);
  if (!n) return {};
  std::wstring value(n, L'\0');
  DWORD written = GetEnvironmentVariableW(name, value.data(), n);
  if (!written || written >= n) return {};
  value.resize(written);
  return value;
}

static void setNumber(const wchar_t *name, int value) {
  wchar_t buffer[24]{};
  _itow_s(value, buffer, 10);
  SetEnvironmentVariableW(name, buffer);
}

static bool startService(const fs::path &folder, const fs::path &ready,
                         int apiPort, int webPort, HANDLE &job, HANDLE &process) {
  const fs::path node = folder / L"node.exe";
  const fs::path script = folder / L"webview-server.cjs";
  if (!fs::exists(node) || !fs::exists(script)) return false;
  job = CreateJobObjectW(nullptr, nullptr);
  if (!job) return false;
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
  limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation,
                               &limits, sizeof(limits))) return false;

  const auto previousApi = oldEnvironment(L"YPM_API_PORT");
  const auto previousWeb = oldEnvironment(L"YPM_STATIC_PORT");
  const auto previousReady = oldEnvironment(L"YPM_READY_FILE");
  setNumber(L"YPM_API_PORT", apiPort);
  setNumber(L"YPM_STATIC_PORT", webPort);
  SetEnvironmentVariableW(L"YPM_READY_FILE", ready.c_str());

  std::wstring command = L"\"" + node.wstring() + L"\" \"" + script.wstring() + L"\"";
  std::vector<wchar_t> mutableCommand(command.begin(), command.end());
  mutableCommand.push_back(L'\0');
  STARTUPINFOW startup{};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION info{};
  BOOL created = CreateProcessW(node.c_str(), mutableCommand.data(), nullptr, nullptr,
      FALSE, CREATE_NO_WINDOW, nullptr, folder.c_str(), &startup, &info);

  SetEnvironmentVariableW(L"YPM_API_PORT", previousApi.empty() ? nullptr : previousApi.c_str());
  SetEnvironmentVariableW(L"YPM_STATIC_PORT", previousWeb.empty() ? nullptr : previousWeb.c_str());
  SetEnvironmentVariableW(L"YPM_READY_FILE", previousReady.empty() ? nullptr : previousReady.c_str());
  if (!created) return false;

  CloseHandle(info.hThread);
  process = info.hProcess;
  if (!AssignProcessToJobObject(job, process)) {
    TerminateProcess(process, 1);
    CloseHandle(process);
    process = nullptr;
    return false;
  }
  return true;
}

static bool waitReady(const fs::path &ready, HANDLE process) {
  for (int i = 0; i < 600; ++i) {
    if (WaitForSingleObject(process, 0) != WAIT_TIMEOUT) return false;
    std::error_code ec;
    if (fs::exists(ready, ec)) {
      std::ifstream input(ready);
      std::string value;
      std::getline(input, value);
      if (value == "ready") return true;
    }
    Sleep(50);
  }
  return false;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
  WSADATA winsock{};
  if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
    MessageBoxW(nullptr, L"无法初始化本机网络。", L"YesPlayMusic", MB_ICONERROR);
    return 1;
  }

  fs::path folder(moduleDirectory());
  fs::path localAppData(environment(L"LOCALAPPDATA"));
  if (folder.empty() || localAppData.empty()) {
    MessageBoxW(nullptr, L"无法找到应用数据目录。", L"YesPlayMusic", MB_ICONERROR);
    WSACleanup();
    return 1;
  }
  fs::path data = localAppData / L"YesPlayMusicNext";
  fs::create_directories(data / L"WebView2");
  fs::create_directories(data / L"tmp");
  fs::path ready = data / L"webview-ready.txt";
  std::error_code ec;
  fs::remove(ready, ec);

  int webPort = availablePort(27232);
  int apiPort = availablePort();
  if (apiPort == webPort) apiPort = availablePort();
  if (!apiPort || !webPort || apiPort == webPort) {
    MessageBoxW(nullptr, L"本机端口 27232 正在使用。请先关闭另一个 YesPlayMusic 实例后重试。", L"YesPlayMusic", MB_ICONERROR);
    WSACleanup();
    return 1;
  }
  fs::path nodeData = data / L"tmp";
  const auto previousTemp = oldEnvironment(L"TEMP");
  const auto previousTmp = oldEnvironment(L"TMP");
  SetEnvironmentVariableW(L"TEMP", nodeData.c_str());
  SetEnvironmentVariableW(L"TMP", nodeData.c_str());

  HANDLE job = nullptr, process = nullptr;
  bool started = startService(folder, ready, apiPort, webPort, job, process);
  SetEnvironmentVariableW(L"TEMP", previousTemp.empty() ? nullptr : previousTemp.c_str());
  SetEnvironmentVariableW(L"TMP", previousTmp.empty() ? nullptr : previousTmp.c_str());
  if (!started || !waitReady(ready, process)) {
    if (process) { TerminateProcess(process, 1); CloseHandle(process); }
    if (job) CloseHandle(job);
    MessageBoxW(nullptr,
      (!started ? L"无法创建内置 Node 进程，请检查安装目录内的 node.exe 和 webview-server.cjs。" :
       (L"内置 API 启动失败。启动日志位于\n" + (data / L"api-startup.log").wstring()).c_str()),
      L"YesPlayMusic", MB_ICONERROR);
    WSACleanup();
    return 1;
  }

  SetEnvironmentVariableW(L"WEBVIEW2_USER_DATA_FOLDER", (data / L"WebView2").c_str());
  HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  webview_t view = webview_create(0, nullptr);
  if (!view) {
    MessageBoxW(nullptr,
      L"WebView2 无法启动。请安装 Microsoft Edge WebView2 Runtime 后重试。",
      L"YesPlayMusic", MB_ICONERROR);
  } else {
    webview_set_title(view, "YesPlayMusic");
    webview_set_size(view, 1280, 820, WEBVIEW_HINT_NONE);
    std::string url = "http://127.0.0.1:" + std::to_string(webPort) + "/";
    webview_navigate(view, url.c_str());
    webview_run(view);
    webview_destroy(view);
  }
  if (SUCCEEDED(com)) CoUninitialize();
  CloseHandle(process);
  CloseHandle(job);
  WSACleanup();
  return view ? 0 : 1;
}
