/*
 * The launcher's model (docs/launcher.md): the options it offers, each tied to the
 * command-line flags it stands for, the choices saved between runs, and the command line
 * they make. Nothing here draws or touches SDL, so the preview tool
 * (tools/launcher/preview.cpp) builds it as is.
 */
#pragma once

#include <map>
#include <string>
#include <vector>

namespace skies::launcher {

/* The launcher's sections (decks), each under a Moon's colour. */
enum Deck { kSetup, kGraphics, kGameplay, kSound, kPrototypes, kMods, kDeckCount };

enum class Kind {
  Toggle, /* "on" or "off" */
  Choice, /* one of `choices` */
  File,   /* a path, empty when unset */
  Folder, /* a path, empty when unset */
};

struct Choice {
  const char *value; /* what the settings file keeps */
  const char *label; /* what the button says */
  const char *args;  /* the flags it stands for, space-separated (none for the default) */
};

struct Option {
  const char *id;    /* the settings file's key */
  Deck deck;
  Kind kind;
  const char *label;
  const char *help;   /* what it does, plainly, with a little salt */
  const char *flag;   /* Toggle: its flag when on; File and Folder: the flag before the path */
  std::vector<Choice> choices;
  const char *initial; /* the value before anything is saved (the console's way) */
  /* Flags that, given on the command line, decide this option instead (shown locked). */
  std::vector<const char *> owners;
  bool prototype;      /* shows a "prototype" tag */
  const char *needs;   /* an option that must be on (or set) for this one to count, or null */
};

/* Whether the game runs on a handheld (Android, a Steam Deck: skies_handheld in
 * src/host/handheld.c), whose screen is wide, is the whole window and is held close:
 * widescreen starts on, and the launcher is laid out bigger with a scrollbar a finger can
 * hold. Set before options() is first read. */
void set_handheld(bool on);
bool handheld();

/* Every option, in the order the decks list them. Adding a flag to the launcher is a row
 * here (and its line in docs/launcher.md). */
const std::vector<Option> &options();

const Option *find(const std::string &id);

/* The launcher's own settings, which make no flag. */
inline constexpr const char *kShowEveryTime = "launcher.every_time";

struct Settings {
  std::map<std::string, std::string> values;

  std::string get(const Option &option) const;
  std::string get(const std::string &id) const;
  void set(const std::string &id, const std::string &value) { values[id] = value; }
  bool on(const std::string &id) const;

  /* key = value lines; # starts a comment. Unknown keys are kept, so an older build
   * never drops a newer one's choices. */
  bool load(const std::string &path);
  bool save(const std::string &path) const;
};

/* The command line given to the game, split into tokens. */
struct BaseArgs {
  std::vector<std::string> args;
  bool has(const char *flag) const;          /* --flag or --flag=... */
  std::string value(const char *flag) const; /* --flag v or --flag=v */
};

/* Whether the command line decides this option (it names one of its owners). */
bool locked(const Option &option, const BaseArgs &base);

/* Whether the option this one `needs` is on (always, for one that needs nothing). */
bool needs_met(const Option &option, const Settings &settings, const BaseArgs &base);

/* The flags the settings add to the command line (none for an option the command line
 * decides, nor for one whose `needs` is off). */
std::vector<std::string> settings_args(const Settings &settings, const BaseArgs &base);

/* A mod in the scripts folder's mods/ (docs/modding/enemy-scripts.md, "Load order"). */
struct Mod {
  std::string name;
  bool enabled;
};

/* The mods in <scripts>/mods, in load order: load_order.txt's list first (enabled), then
 * the other folders (off when the file exists; otherwise on unless named . or _ first). */
std::vector<Mod> read_mods(const std::string &scripts_folder, bool *has_order_file);

/* Writes <scripts>/mods/load_order.txt listing the enabled mods in order. */
bool write_mods(const std::string &scripts_folder, const std::vector<Mod> &mods);

/* Lines the lookout calls down while the launcher is open. */
const std::vector<const char *> &lookout_lines();

} // namespace skies::launcher
