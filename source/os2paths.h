/* os2paths.h - where a game keeps the player's files (public domain).
 *
 *   settings          %HOME%/.config/<game>        (XDG_CONFIG_HOME replaces %HOME%/.config)
 *   scores and saves  %HOME%/.local/share/<game>   (XDG_DATA_HOME replaces %HOME%/.local/share)
 *
 * A file an older version left somewhere else is copied over the first time; the old file stays.
 * Without HOME the program folder is used, so the game still runs. */
#ifndef OS2PATHS_H
#define OS2PATHS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>

#define OS2PATH_MAX 1024

static inline char *os2_path_buffer(void)
{
    static char buffer[6][OS2PATH_MAX];
    static int next;
    next = (next + 1) % 6;
    return buffer[next];
}

/* create every folder of the path; existing ones are left alone */
static inline void os2_make_dirs(const char *path)
{
    char part[OS2PATH_MAX];
    size_t i;
    snprintf(part, sizeof part, "%s", path);
    for (i = 1; part[i]; i++) {
        if (part[i] == '/' && part[i - 1] != ':') {
            part[i] = 0;
            mkdir(part, 0755);
            part[i] = '/';
        }
    }
    mkdir(part, 0755);
}

static inline const char *os2_user_dir(const char *xdg_name, const char *under_home, const char *game)
{
    char *dir = os2_path_buffer();
    const char *xdg = getenv(xdg_name);
    const char *home = getenv("HOME");
    char *p;

    if (xdg && xdg[0])
        snprintf(dir, OS2PATH_MAX, "%s/%s", xdg, game);
    else if (home && home[0])
        snprintf(dir, OS2PATH_MAX, "%s/%s/%s", home, under_home, game);
    else
        snprintf(dir, OS2PATH_MAX, ".");
    for (p = dir; *p; p++)
        if (*p == '\\')
            *p = '/';
    if (strcmp(dir, "."))
        os2_make_dirs(dir);
    return dir;
}

static inline const char *os2_config_dir(const char *game)
{
    return os2_user_dir("XDG_CONFIG_HOME", ".config", game);
}

static inline const char *os2_data_dir(const char *game)
{
    return os2_user_dir("XDG_DATA_HOME", ".local/share", game);
}

/* copy old to target, only when the target does not exist yet */
static inline void os2_copy_once(const char *old, const char *target)
{
    char block[4096];
    size_t n;
    FILE *in, *out;

    if (!old || !strcmp(old, target))
        return;
    out = fopen(target, "rb");
    if (out) {
        fclose(out);
        return;
    }
    in = fopen(old, "rb");
    if (!in)
        return;
    out = fopen(target, "wb");
    if (out) {
        while ((n = fread(block, 1, sizeof block, in)) > 0)
            fwrite(block, 1, n, out);
        fclose(out);
    }
    fclose(in);
}

static inline const char *os2_user_file(const char *dir, const char *name, const char *old)
{
    char *path = os2_path_buffer();
    snprintf(path, OS2PATH_MAX, "%s/%s", dir, name);
    if (strcmp(dir, "."))
        os2_copy_once(old, path);
    return path;
}

/* a settings file; "old" is where earlier versions kept it, or NULL */
static inline const char *os2_config_file(const char *game, const char *name, const char *old)
{
    return os2_user_file(os2_config_dir(game), name, old);
}

/* a score or saved game file */
static inline const char *os2_data_file(const char *game, const char *name, const char *old)
{
    return os2_user_file(os2_data_dir(game), name, old);
}

/* copy the files of an old folder that the new one does not have yet */
static inline void os2_copy_folder(const char *old, const char *dir)
{
    char from[OS2PATH_MAX], to[OS2PATH_MAX];
    struct dirent *entry;
    DIR *d;

    if (!strcmp(dir, ".") || !(d = opendir(old)))
        return;
    while ((entry = readdir(d)) != NULL) {
        if (entry->d_name[0] == '.')
            continue;
        snprintf(from, sizeof from, "%s/%s", old, entry->d_name);
        snprintf(to, sizeof to, "%s/%s", dir, entry->d_name);
        os2_copy_once(from, to);
    }
    closedir(d);
}
#endif
