/*
 * The Dreamcast music import (dc_import.h): finding dcaudio and the discs, running it in
 * the background and reading its progress, and putting its folder in place.
 *
 * dcaudio writes one line a step to its standard output (tools/dcaudio/dcaudio.c):
 * "renders N" once, "done K/N LABEL: ..." as each song or stem is written, "error MESSAGE"
 * if it fails, and "finished ..." at the end. A thread here reads them; the launcher's
 * frame asks for the state.
 *
 * The program is started with posix_spawn on macOS, Linux and Android (SDL's process API
 * has no Android backend) and CreateProcessW on Windows, its output and errors on one pipe.
 */

#include "dc_import.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <csignal>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif
#ifdef __ANDROID__
#include <dlfcn.h>
#endif

extern "C" {
#include "platform.h"
}

#define MODULE "skies::launcher"

namespace fs = std::filesystem;

namespace skies::launcher {

namespace {

fs::path to_path(const std::string &path) { return fs::path(std::u8string(path.begin(), path.end())); }

std::string from_path(const fs::path &path) {
  const std::u8string text = path.u8string();
  return std::string(text.begin(), text.end());
}

std::string lower(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return (char)std::tolower(c); });
  return text;
}

bool is_file(const fs::path &path) {
  std::error_code error;
  return fs::is_regular_file(path, error);
}

/* ---- Running dcaudio ------------------------------------------------------------------ */

/* A child process whose standard output and errors come back on one pipe. */
class Child {
public:
  bool start(const std::string &program, const std::vector<std::string> &args, std::string *error);
  /* The next chunk of output; false at its end. */
  bool read(std::string *chunk);
  int wait(); /* the exit status, or -1 when it was killed or failed */
  void kill();

private:
#ifdef _WIN32
  HANDLE process_ = nullptr;
  HANDLE output_ = nullptr;
#else
  pid_t pid_ = -1;
  int output_ = -1;
#endif
};

#ifdef _WIN32
std::wstring widen(const std::string &text) {
  int n = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
  std::wstring wide(n > 0 ? n - 1 : 0, L'\0');
  if (n > 1) {
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wide.data(), n);
  }
  return wide;
}

/* One argument quoted the way CommandLineToArgvW reads it back. */
std::wstring quoted(const std::wstring &arg) {
  std::wstring out = L"\"";
  size_t slashes = 0;
  for (wchar_t c : arg) {
    if (c == L'\\') {
      slashes++;
      continue;
    }
    out.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
    slashes = 0;
    out += c;
  }
  out.append(slashes * 2, L'\\');
  return out + L"\"";
}

bool Child::start(const std::string &program, const std::vector<std::string> &args, std::string *error) {
  SECURITY_ATTRIBUTES inherit{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
  HANDLE read_end = nullptr, write_end = nullptr;
  if (!CreatePipe(&read_end, &write_end, &inherit, 0)) {
    *error = "could not make a pipe";
    return false;
  }
  SetHandleInformation(read_end, HANDLE_FLAG_INHERIT, 0);
  std::wstring line = quoted(widen(program));
  for (const std::string &arg : args) {
    line += L" " + quoted(widen(arg));
  }
  STARTUPINFOW startup{};
  startup.cb = sizeof startup;
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  startup.hStdOutput = write_end;
  startup.hStdError = write_end;
  PROCESS_INFORMATION info{};
  BOOL made = CreateProcessW(widen(program).c_str(), line.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr, nullptr, &startup, &info);
  CloseHandle(write_end);
  if (!made) {
    CloseHandle(read_end);
    *error = "could not start " + program;
    return false;
  }
  CloseHandle(info.hThread);
  process_ = info.hProcess;
  output_ = read_end;
  return true;
}

bool Child::read(std::string *chunk) {
  char buffer[4096];
  DWORD got = 0;
  if (!ReadFile(output_, buffer, sizeof buffer, &got, nullptr) || got == 0) {
    return false;
  }
  chunk->assign(buffer, got);
  return true;
}

int Child::wait() {
  DWORD code = (DWORD)-1;
  WaitForSingleObject(process_, INFINITE);
  GetExitCodeProcess(process_, &code);
  CloseHandle(process_);
  CloseHandle(output_);
  process_ = output_ = nullptr;
  return (int)code;
}

void Child::kill() {
  if (process_ != nullptr) {
    TerminateProcess(process_, 1);
  }
}
#else
bool Child::start(const std::string &program, const std::vector<std::string> &args, std::string *error) {
  int pipe_ends[2];
  if (pipe(pipe_ends) != 0) {
    *error = "could not make a pipe";
    return false;
  }
  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_adddup2(&actions, pipe_ends[1], STDOUT_FILENO);
  posix_spawn_file_actions_adddup2(&actions, pipe_ends[1], STDERR_FILENO);
  posix_spawn_file_actions_addclose(&actions, pipe_ends[0]);
  posix_spawn_file_actions_addclose(&actions, pipe_ends[1]);
  std::vector<char *> argv;
  argv.push_back(const_cast<char *>(program.c_str()));
  for (const std::string &arg : args) {
    argv.push_back(const_cast<char *>(arg.c_str()));
  }
  argv.push_back(nullptr);
  int status = posix_spawn(&pid_, program.c_str(), &actions, nullptr, argv.data(), environ);
  posix_spawn_file_actions_destroy(&actions);
  close(pipe_ends[1]);
  if (status != 0) {
    close(pipe_ends[0]);
    pid_ = -1;
    *error = "could not start " + program + ": " + std::strerror(status);
    return false;
  }
  output_ = pipe_ends[0];
  return true;
}

bool Child::read(std::string *chunk) {
  char buffer[4096];
  for (;;) {
    ssize_t got = ::read(output_, buffer, sizeof buffer);
    if (got > 0) {
      chunk->assign(buffer, (size_t)got);
      return true;
    }
    if (got < 0 && errno == EINTR) {
      continue;
    }
    return false;
  }
}

int Child::wait() {
  int status = 0;
  while (waitpid(pid_, &status, 0) < 0 && errno == EINTR) {
  }
  close(output_);
  output_ = -1;
  pid_ = -1;
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

void Child::kill() {
  if (pid_ > 0) {
    ::kill(pid_, SIGTERM);
  }
}
#endif

} // namespace

/* ---- Finding things ------------------------------------------------------------------- */

std::string dcaudio_path() {
  std::vector<fs::path> candidates;
#ifdef __ANDROID__
  /* The app's native library folder, where libmain.so is. */
  Dl_info info{};
  if (dladdr(reinterpret_cast<void *>(&dcaudio_path), &info) != 0 && info.dli_fname != nullptr) {
    candidates.push_back(fs::path(info.dli_fname).parent_path() / "libdcaudio.so");
  }
#else
  if (const char *base = SDL_GetBasePath()) {
    fs::path here = to_path(base);
#ifdef _WIN32
    candidates.push_back(here / "dcaudio.exe");
#else
    candidates.push_back(here / "dcaudio");
    candidates.push_back(here / ".." / "MacOS" / "dcaudio"); /* SDL's base path is Resources in an app bundle */
#endif
  }
#endif
  for (const fs::path &path : candidates) {
    if (is_file(path)) {
      return from_path(path);
    }
  }
  return {};
}

std::vector<std::string> find_dreamcast_discs(const std::vector<std::pair<std::string, bool>> &folders) {
  std::vector<std::string> found;
  for (const auto &[folder, any] : folders) {
    std::error_code error;
    const fs::path root = to_path(folder);
    if (folder.empty() || !fs::is_directory(root, error)) {
      continue;
    }
    std::vector<std::string> here;
    /* The folder and its subfolders: a .gdi comes in a folder of its own, with its tracks. */
    for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, error);
         it != fs::recursive_directory_iterator(); it.increment(error)) {
      if (error) {
        break;
      }
      if (it.depth() >= 1) {
        it.disable_recursion_pending();
      }
      const std::string extension = lower(from_path(it->path().extension()));
      if ((extension != ".chd" && extension != ".gdi") || !it->is_regular_file(error)) {
        continue;
      }
      const std::string relative = lower(from_path(it->path().lexically_relative(root)));
      if (any || relative.find("arcadia") != std::string::npos) {
        here.push_back(from_path(it->path()));
      }
    }
    std::sort(here.begin(), here.end());
    for (const std::string &path : here) {
      if (std::find(found.begin(), found.end(), path) == found.end()) {
        found.push_back(path);
      }
    }
  }
  return found;
}

std::vector<std::string> with_other_disc(const std::vector<std::string> &picked) {
  std::vector<std::string> discs = picked;
  if (picked.size() != 1) {
    return discs;
  }
  /* "... (Disc 1).chd", or a .gdi in "... (Disc 1)/": the same with a 2. */
  const std::string path = picked[0];
  const std::string low = lower(path);
  for (const char *mark : {"disc 1", "disc1", "disc_1", "disk 1", "disk1", "cd1", "cd 1"}) {
    size_t at = low.rfind(mark);
    if (at == std::string::npos) {
      continue;
    }
    std::string other = path;
    other[at + std::strlen(mark) - 1] = '2';
    if (is_file(to_path(other))) {
      discs.push_back(other);
    } else {
      /* A .gdi in its own folder may be named for nothing: the other folder's .gdi. */
      fs::path folder = to_path(other).parent_path();
      std::error_code error;
      for (const auto &entry : fs::directory_iterator(folder, error)) {
        if (lower(from_path(entry.path().extension())) == lower(from_path(to_path(path).extension()))) {
          discs.push_back(from_path(entry.path()));
          break;
        }
      }
    }
    break;
  }
  return discs;
}

/* ---- The import ------------------------------------------------------------------------ */

struct DreamcastImport::Run {
  mutable std::mutex lock;
  MusicImport state;
  std::string folder;
  bool finished_unread = false;
  bool cancelled = false;
  int songs = 0; /* from dcaudio's "finished" line */
  double started = 0.0;
  Child child;
  std::thread thread;

  /* One line of dcaudio's output. */
  void line(const std::string &text, std::string *last_error, std::string *last_line) {
    std::lock_guard<std::mutex> guard(lock);
    int done = 0, total = 0, songs = 0;
    char label[64] = {0};
    if (std::sscanf(text.c_str(), "finished %d songs", &songs) == 1) {
      this->songs = songs;
    } else if (std::sscanf(text.c_str(), "renders %d", &total) == 1) {
      state.total = total;
    } else if (std::sscanf(text.c_str(), "done %d/%d %63[^ :]", &done, &total, label) >= 2) {
      state.done = done;
      state.total = total;
      state.song = label;
    } else if (text.compare(0, 6, "error ") == 0) {
      if (last_error->empty()) {
        *last_error = text.substr(6);
      }
    }
    if (!text.empty()) {
      *last_line = text;
    }
  }

  void work(std::string program, std::vector<std::string> args, fs::path out, fs::path staging) {
    std::string error, last_error, last_line, pending;
    bool started_ok;
    {
      std::lock_guard<std::mutex> guard(lock);
      started_ok = !cancelled && child.start(program, args, &error);
    }
    int status = -1;
    if (started_ok) {
      std::string chunk;
      while (child.read(&chunk)) {
        pending += chunk;
        size_t newline;
        while ((newline = pending.find('\n')) != std::string::npos) {
          std::string text = pending.substr(0, newline);
          if (!text.empty() && text.back() == '\r') {
            text.pop_back();
          }
          pending.erase(0, newline + 1);
          skies_log(SKIES_LOG_INFO, MODULE, "dcaudio: %s", text.c_str());
          line(text, &last_error, &last_line);
        }
      }
    }
    std::error_code fs_error;
    std::lock_guard<std::mutex> guard(lock);
    if (started_ok) {
      /* Under the lock, so cancel() never signals a process already reaped. Its output has
       * ended, so it is exiting. */
      status = child.wait();
    }
    if (cancelled) {
      fs::remove_all(staging, fs_error);
      state.phase = MusicImport::Phase::Idle;
      state.message = "Import cancelled.";
      return;
    }
    if (!started_ok || status != 0) {
      fs::remove_all(staging, fs_error);
      state.phase = MusicImport::Phase::Failed;
      state.message = !error.empty()        ? error
                      : !last_error.empty() ? last_error
                      : !last_line.empty()  ? "The importer stopped (" + last_line + ")."
                                            : "The importer stopped without a word (exit status " +
                                                  std::to_string(status) + ").";
      skies_log(SKIES_LOG_WARNING, MODULE, "the Dreamcast music import failed: %s", state.message.c_str());
      return;
    }
    /* In place of the old folder: the old one aside, the new one in, the old one gone. */
    fs::path old = out;
    old += ".old";
    fs::remove_all(old, fs_error);
    if (fs::exists(out, fs_error)) {
      fs::rename(out, old, fs_error);
    }
    fs::rename(staging, out, fs_error);
    if (fs_error) {
      state.phase = MusicImport::Phase::Failed;
      state.message = "The music was made, but couldn't be moved into " + from_path(out) + ": " + fs_error.message();
      return;
    }
    fs::remove_all(old, fs_error);
    state.phase = MusicImport::Phase::Done;
    state.message = "The Dreamcast soundtrack is aboard: " + std::to_string(songs > 0 ? songs : state.total) +
                    " songs from your discs.";
    finished_unread = true;
    skies_log(SKIES_LOG_INFO, MODULE, "the Dreamcast music is in %s", from_path(out).c_str());
  }
};

DreamcastImport::DreamcastImport() : run_(std::make_unique<Run>()) {}

DreamcastImport::~DreamcastImport() {
  cancel();
  if (run_->thread.joinable()) {
    run_->thread.join();
  }
}

void DreamcastImport::start(const std::vector<std::string> &discs, const std::string &folder) {
  {
    std::lock_guard<std::mutex> guard(run_->lock);
    if (run_->state.phase == MusicImport::Phase::Running) {
      return;
    }
  }
  if (run_->thread.joinable()) {
    run_->thread.join();
  }
  const std::string program = dcaudio_path();
  std::lock_guard<std::mutex> guard(run_->lock);
  run_->state = MusicImport{};
  run_->cancelled = false;
  run_->finished_unread = false;
  run_->songs = 0;
  if (program.empty()) {
    run_->state.phase = MusicImport::Phase::Failed;
    run_->state.message = "The importer (dcaudio) isn't beside the game.";
    return;
  }
  if (discs.empty()) {
    run_->state.phase = MusicImport::Phase::Failed;
    run_->state.message = "No Dreamcast discs to import from.";
    return;
  }
  const fs::path out = to_path(folder);
  fs::path staging = out;
  staging += ".importing";
  std::error_code error;
  fs::remove_all(staging, error);
  fs::create_directories(staging, error);
  std::vector<std::string> args;
  for (const std::string &disc : discs) {
    args.push_back("--disc");
    args.push_back(disc);
  }
  args.push_back("--out");
  args.push_back(from_path(staging));
  run_->folder = folder;
  run_->state.phase = MusicImport::Phase::Running;
  run_->started = (double)SDL_GetTicksNS() / 1e9;
  skies_log(SKIES_LOG_INFO, MODULE, "importing the Dreamcast music from %zu disc(s) with %s", discs.size(),
            program.c_str());
  Run *run = run_.get();
  run_->thread = std::thread([run, program, args, out, staging] { run->work(program, args, out, staging); });
}

void DreamcastImport::cancel() {
  std::lock_guard<std::mutex> guard(run_->lock);
  if (run_->state.phase == MusicImport::Phase::Running) {
    run_->cancelled = true;
    run_->child.kill();
  }
}

MusicImport DreamcastImport::state() const {
  std::lock_guard<std::mutex> guard(run_->lock);
  MusicImport state = run_->state;
  if (state.phase == MusicImport::Phase::Running) {
    state.seconds = (double)SDL_GetTicksNS() / 1e9 - run_->started;
  }
  return state;
}

bool DreamcastImport::take_finished(std::string *folder) {
  std::lock_guard<std::mutex> guard(run_->lock);
  if (!run_->finished_unread) {
    return false;
  }
  run_->finished_unread = false;
  *folder = run_->folder;
  return true;
}

} // namespace skies::launcher
